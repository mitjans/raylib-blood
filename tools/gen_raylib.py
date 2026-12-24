#!/usr/bin/env python3
"""Reproducible Raylib 6.2 -> Blood v0.0.19 binding generator.

Reads official Raylib 6.2 API metadata (`tools/raylib_api_6_2.json`) and emits:
  1. `raylib/src/sys.blood`            - `@repr(C)` structs, constants, enums, and
                                         `pub shareable extern service Raw`
  2. `raylib/native/abi_check.c`       - C11 `_Static_assert` verification of
                                         sizeof / _Alignof / offsetof vs raylib.h
  3. `raylib/tests/sys_layout_test.blood` - Blood layout assertions, lowering
                                            call-coverage smoke tests, and live
                                            headless Raylib 6.2 runtime checks

Design decisions (Blood v0.0.19):
  - Option 1 (`CPtrSafe`): all raw pointer fields inside `@repr(C)` structs use
    `u64` on 64-bit desktop targets so every struct classifies as `BitExact`,
    allowing direct `mut s: Image` / `mut w: Wave` / `mut m: Mesh` parameters
    without a C mutator shim.
  - Plain `type` aliases are forbidden in Blood (`unsupported_type`): Raylib's
    C aliases (`Texture2D`, `TextureCubemap`, `RenderTexture2D`, `Quaternion`,
    `Camera`) normalize to canonical struct names (`Texture`, `RenderTexture`,
    `Vector4`, `Camera3D`) with doc comments noting the C alias.
  - Custom enum discriminants are forbidden (`syntax_error`): all 21 enums are
    emitted as typed `pub const` values (`u32` for `ConfigFlags` and `Gesture`,
    `i32` for the remaining 19 enums).
  - External packages cannot use `std.Unsafe` (Decision D4): read-only caller
    buffers use `@ptr [T]` / `@ptr Option<[T]>`; C-owned pointers return
    `Option<std.ffi.MutPtr<T>>` whose `.raw()` (`u64`, safe without `Unsafe`)
    feeds directly into `raylib/native/shim.c` copy/free helpers.
"""

from __future__ import annotations

import argparse
import json
import math
import pathlib
import re
import sys
from typing import Dict, List, Optional, Tuple


# ---------------------------------------------------------------------------
# Constants & Naming Helpers
# ---------------------------------------------------------------------------

BLOOD_KEYWORDS = {
    "fn", "let", "mut", "move", "pub", "priv", "struct", "enum", "trait", "impl",
    "service", "layer", "bundle", "needs", "provide", "fails", "fail", "try", "catch",
    "if", "else", "match", "for", "in", "while", "loop", "break", "continue", "return",
    "defer", "errdefer", "const", "type", "where", "true", "false", "is", "as", "view",
    "dyn", "from", "requires", "ensures", "linear", "shareable", "extern", "default",
    "namespace", "test", "assert", "self", "Self", "region", "recur", "scope", "fork",
    "all", "race", "race_ok", "ref",
}

FIELD_NAME_OVERRIDES = {
    ("AutomationEvent", "type"): "event_type",
}

PARAM_NAME_OVERRIDES = {
    ("LoadFontData", "type"): "font_type",
}

# Struct aliases that resolve to canonical struct names in Blood
STRUCT_ALIASES = {
    "Quaternion": "Vector4",
    "Texture2D": "Texture",
    "TextureCubemap": "Texture",
    "RenderTexture2D": "RenderTexture",
    "Camera": "Camera3D",
}

# Reverse map for struct doc comments
CANONICAL_TO_ALIASES: Dict[str, List[str]] = {}
for _alias, _canon in STRUCT_ALIASES.items():
    CANONICAL_TO_ALIASES.setdefault(_canon, []).append(_alias)

# C pointer aliases (64-bit pointer -> u64 inside structs)
POINTER_ALIASES = {
    "ModelAnimPose": "Transform *",
}

# Bitflag enums whose Raylib C functions accept `unsigned int` (u32)
U32_ENUMS = {"ConfigFlags", "Gesture"}

# Explicitly nullable `const char *` parameters in Raylib 6.2
NULLABLE_CSTR_PARAMS = {
    ("LoadShader", "vsFileName"),
    ("LoadShader", "fsFileName"),
    ("LoadShaderFromMemory", "vsCode"),
    ("LoadShaderFromMemory", "fsCode"),
    ("LoadAutomationEventList", "fileName"),
    ("LoadDirectoryFilesEx", "filter"),
    ("GetDirectoryFileCountEx", "filter"),
    ("SetClipboardText", "text"),
}

# Explicitly nullable `@ptr` slice parameters in Raylib 6.2
NULLABLE_SLICE_PARAMS = {
    ("LoadFontEx", "codepoints"),
    ("LoadFontFromMemory", "codepoints"),
    ("LoadFontData", "codepoints"),
    ("DrawLineStrip", "points"),
    ("DrawTriangleFan", "points"),
    ("DrawTriangleStrip", "points"),
    ("DrawSplineLinear", "points"),
    ("DrawSplineBasis", "points"),
    ("DrawSplineCatmullRom", "points"),
    ("DrawSplineBezierQuadratic", "points"),
    ("DrawSplineBezierCubic", "points"),
    ("CheckCollisionPointPoly", "points"),
    ("ImageDrawLineStrip", "points"),
    ("ImageDrawTriangleFan", "points"),
    ("ImageDrawTriangleStrip", "points"),
    ("DrawTriangleStrip3D", "points"),
    ("SetShaderValue", "value"),
    ("SetShaderValueV", "value"),
    ("UpdateTexture", "pixels"),
    ("UpdateTextureRec", "pixels"),
    ("UpdateMeshBuffer", "data"),
    ("UpdateSound", "data"),
    ("UpdateAudioStream", "data"),
    ("SaveFileData", "data"),
}

# `Unload*` / `Mem*` / pointer-ownership parameters that accept C-allocated `MutPtr`
# (rather than single-value `mut T` or Blood `@ptr [T]` slices)
MUTPTR_PARAMS = {
    ("UnloadRandomSequence", "sequence"): "Option<std.ffi.MutPtr<i32>>",
    ("UnloadFileData", "data"): "Option<std.ffi.MutPtr<u8>>",
    ("UnloadFileText", "text"): "Option<std.ffi.MutPtr<u8>>",
    ("UnloadImageColors", "colors"): "Option<std.ffi.MutPtr<Color>>",
    ("UnloadImagePalette", "colors"): "Option<std.ffi.MutPtr<Color>>",
    ("UnloadFontData", "glyphs"): "Option<std.ffi.MutPtr<GlyphInfo>>",
    ("UnloadUTF8", "text"): "Option<std.ffi.MutPtr<u8>>",
    ("UnloadCodepoints", "codepoints"): "Option<std.ffi.MutPtr<i32>>",
    ("UnloadTextLines", "text"): "Option<std.ffi.MutPtr<u64>>",
    ("UnloadModelAnimations", "animations"): "Option<std.ffi.MutPtr<ModelAnimation>>",
    ("UnloadWaveSamples", "samples"): "Option<std.ffi.MutPtr<f32>>",
    ("MemRealloc", "ptr"): "Option<std.ffi.MutPtr<()>>",
    ("MemFree", "ptr"): "Option<std.ffi.MutPtr<()>>",
    ("GenImageFontAtlas", "glyphs"): "Option<std.ffi.Ptr<GlyphInfo>>",
    ("TextJoin", "textList"): "Option<std.ffi.MutPtr<u64>>",
}

# Specific overrides for `Image *` array vs single-image `mut Image`, etc.
SLICE_PARAM_OVERRIDES = {
    ("SetWindowIcons", "images"): "@ptr [Image]",
    ("TextCopy", "dst"): "@ptr mut [u8]",
    ("TextAppend", "text"): "@ptr mut [u8]",
    ("SetPixelColor", "dstPtr"): "@ptr mut [u8]",
    ("GenImageFontAtlas", "glyphRecs"): "mut glyph_recs: u64",
}

# Layer 0 C shim bindings (`raylib/native/shim.c`) — kept in sync with blood-env's shim.c
SHIM_FUNCTIONS: List[Tuple[str, str, List[Tuple[str, str]], Optional[str], str]] = [
    # (blood_name, c_symbol, [(param_decl, dummy_expr)], ret_type_or_None, doc)
    (
        "rl_blood_trace_log",
        "rl_blood_trace_log",
        [("log_level: i32", "0i32"), ("msg: std.ffi.CStr", 'c""')],
        None,
        "Format-string-safe wrapper calling TraceLog(level, \"%s\", msg).",
    ),
    (
        "rl_blood_set_trace_log_cb",
        "rl_blood_set_trace_log_cb",
        [("cb: Option<std.ffi.CFn<fn(i32, std.ffi.CStr)>>", ".None")],
        None,
        "Install (or clear with .None) a formatted TraceLog callback via shim vsnprintf trampoline.",
    ),
    (
        "rl_blood_copy_from_addr",
        "rl_blood_copy_from_addr",
        [("src_addr: u64", "0u64"), ("@ptr mut dst: [u8]", "mut dummy_u8_arr"), ("byte_len: u64", "0u64")],
        None,
        "Copy byte_len bytes from C address src_addr into Blood buffer dst (no-op if src_addr == 0 or byte_len == 0).",
    ),
    (
        "rl_blood_copy_to_addr",
        "rl_blood_copy_to_addr",
        [("dst_addr: u64", "0u64"), ("@ptr src: [u8]", "dummy_u8_arr"), ("byte_len: u64", "0u64")],
        None,
        "Copy byte_len bytes from Blood buffer src into C address dst_addr (no-op if dst_addr == 0 or byte_len == 0).",
    ),
    (
        "rl_blood_cstr_len",
        "rl_blood_cstr_len",
        [("cstr_addr: u64", "0u64")],
        "u64",
        "Return strlen of C string at cstr_addr, or 0 if cstr_addr == 0.",
    ),
    (
        "rl_blood_read_u64_at",
        "rl_blood_read_u64_at",
        [("array_addr: u64", "0u64"), ("index: u64", "0u64")],
        "u64",
        "Read ((const uint64_t *)array_addr)[index] (returns 0 if array_addr == 0).",
    ),
    (
        "rl_blood_free_raylib_mem",
        "rl_blood_free_raylib_mem",
        [("ptr: u64", "0u64")],
        None,
        "Call Raylib MemFree on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_file_data",
        "rl_blood_unload_file_data",
        [("ptr: u64", "0u64")],
        None,
        "Call Raylib UnloadFileData on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_file_text",
        "rl_blood_unload_file_text",
        [("ptr: u64", "0u64")],
        None,
        "Call Raylib UnloadFileText on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_image_colors",
        "rl_blood_unload_image_colors",
        [("ptr: u64", "0u64")],
        None,
        "Call Raylib UnloadImageColors on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_image_palette",
        "rl_blood_unload_image_palette",
        [("ptr: u64", "0u64")],
        None,
        "Call Raylib UnloadImagePalette on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_wave_samples",
        "rl_blood_unload_wave_samples",
        [("ptr: u64", "0u64")],
        None,
        "Call Raylib UnloadWaveSamples on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_codepoints",
        "rl_blood_unload_codepoints",
        [("ptr: u64", "0u64")],
        None,
        "Call Raylib UnloadCodepoints on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_utf8",
        "rl_blood_unload_utf8",
        [("ptr: u64", "0u64")],
        None,
        "Call Raylib UnloadUTF8 on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_font_data",
        "rl_blood_unload_font_data",
        [("ptr: u64", "0u64"), ("glyph_count: i32", "0i32")],
        None,
        "Call Raylib UnloadFontData on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_unload_text_lines",
        "rl_blood_unload_text_lines",
        [("ptr: u64", "0u64"), ("line_count: i32", "0i32")],
        None,
        "Call Raylib UnloadTextLines on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_mem_alloc_copy",
        "rl_blood_mem_alloc_copy",
        [("@ptr src: [u8]", "dummy_u8_arr"), ("len: u64", "0u64")],
        "u64",
        "Allocate len bytes with Raylib MemAlloc and copy src into it (returns 0 on empty/overflow/OOM).",
    ),
    (
        "rl_blood_mem_alloc_cstr",
        "rl_blood_mem_alloc_cstr",
        [("@ptr src: [u8]", "dummy_u8_arr"), ("len: u64", "0u64")],
        "u64",
        "Allocate len+1 bytes with Raylib MemAlloc, copy src, and NUL-terminate (for LoadFileTextCallback).",
    ),
    (
        "rl_blood_shader_get_loc",
        "rl_blood_shader_get_loc",
        [("shader: Shader", "dummy_shader"), ("loc_index: i32", "0i32")],
        "i32",
        "Bounds-checked read of shader.locs[loc_index] (returns -1 if invalid/out-of-range).",
    ),
    (
        "rl_blood_shader_set_loc",
        "rl_blood_shader_set_loc",
        [("mut shader: Shader", "mut dummy_shader"), ("loc_index: i32", "0i32"), ("value: i32", "0i32")],
        "bool",
        "Bounds-checked write of shader.locs[loc_index] = value.",
    ),
    (
        "rl_blood_set_shader_f32",
        "rl_blood_set_shader_f32",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("value: f32", "0.0f32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_FLOAT.",
    ),
    (
        "rl_blood_set_shader_vec2",
        "rl_blood_set_shader_vec2",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("move value: Vector2", "zero_vector2()")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_VEC2.",
    ),
    (
        "rl_blood_set_shader_vec3",
        "rl_blood_set_shader_vec3",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("move value: Vector3", "zero_vector3()")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_VEC3.",
    ),
    (
        "rl_blood_set_shader_vec4",
        "rl_blood_set_shader_vec4",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("move value: Vector4", "zero_vector4()")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_VEC4.",
    ),
    (
        "rl_blood_set_shader_i32",
        "rl_blood_set_shader_i32",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("value: i32", "0i32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_INT.",
    ),
    (
        "rl_blood_set_shader_u32",
        "rl_blood_set_shader_u32",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("value: u32", "0u32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_UINT.",
    ),
    (
        "rl_blood_set_shader_ivec2",
        "rl_blood_set_shader_ivec2",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("x: i32", "0i32"), ("y: i32", "0i32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_IVEC2.",
    ),
    (
        "rl_blood_set_shader_ivec3",
        "rl_blood_set_shader_ivec3",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("x: i32", "0i32"), ("y: i32", "0i32"), ("z: i32", "0i32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_IVEC3.",
    ),
    (
        "rl_blood_set_shader_ivec4",
        "rl_blood_set_shader_ivec4",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("x: i32", "0i32"), ("y: i32", "0i32"), ("z: i32", "0i32"), ("w: i32", "0i32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_IVEC4.",
    ),
    (
        "rl_blood_set_shader_uivec2",
        "rl_blood_set_shader_uivec2",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("x: u32", "0u32"), ("y: u32", "0u32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_UIVEC2.",
    ),
    (
        "rl_blood_set_shader_uivec3",
        "rl_blood_set_shader_uivec3",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("x: u32", "0u32"), ("y: u32", "0u32"), ("z: u32", "0u32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_UIVEC3.",
    ),
    (
        "rl_blood_set_shader_uivec4",
        "rl_blood_set_shader_uivec4",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("x: u32", "0u32"), ("y: u32", "0u32"), ("z: u32", "0u32"), ("w: u32", "0u32")],
        None,
        "Typed SetShaderValue wrapper for SHADER_UNIFORM_UIVEC4.",
    ),
    (
        "rl_blood_set_shader_f32_v",
        "rl_blood_set_shader_f32_v",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("@ptr values: [f32]", "dummy_f32_arr"), ("count: i32", "0i32")],
        None,
        "Typed SetShaderValueV wrapper for SHADER_UNIFORM_FLOAT arrays.",
    ),
    (
        "rl_blood_set_shader_vec2_v",
        "rl_blood_set_shader_vec2_v",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("@ptr values: [Vector2]", "dummy_vector2_arr"), ("count: i32", "0i32")],
        None,
        "Typed SetShaderValueV wrapper for SHADER_UNIFORM_VEC2 arrays.",
    ),
    (
        "rl_blood_set_shader_vec3_v",
        "rl_blood_set_shader_vec3_v",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("@ptr values: [Vector3]", "dummy_vector3_arr"), ("count: i32", "0i32")],
        None,
        "Typed SetShaderValueV wrapper for SHADER_UNIFORM_VEC3 arrays.",
    ),
    (
        "rl_blood_set_shader_vec4_v",
        "rl_blood_set_shader_vec4_v",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("@ptr values: [Vector4]", "dummy_vector4_arr"), ("count: i32", "0i32")],
        None,
        "Typed SetShaderValueV wrapper for SHADER_UNIFORM_VEC4 arrays.",
    ),
    (
        "rl_blood_set_shader_i32_v",
        "rl_blood_set_shader_i32_v",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("@ptr values: [i32]", "dummy_i32_arr"), ("count: i32", "0i32")],
        None,
        "Typed SetShaderValueV wrapper for SHADER_UNIFORM_INT arrays.",
    ),
    (
        "rl_blood_set_shader_u32_v",
        "rl_blood_set_shader_u32_v",
        [("move shader: Shader", "zero_shader()"), ("loc_index: i32", "0i32"), ("@ptr values: [u32]", "dummy_u32_arr"), ("count: i32", "0i32")],
        None,
        "Typed SetShaderValueV wrapper for SHADER_UNIFORM_UINT arrays.",
    ),
    (
        "rl_blood_material_set_shader",
        "rl_blood_material_set_shader",
        [("mut material: Material", "mut dummy_material"), ("move shader: Shader", "zero_shader()")],
        "bool",
        "Set material.shader with NULL guard.",
    ),
    (
        "rl_blood_material_set_texture",
        "rl_blood_material_set_texture",
        [("mut material: Material", "mut dummy_material"), ("map_type: i32", "0i32"), ("move texture: Texture", "zero_texture()")],
        "bool",
        "Bounds-checked SetMaterialTexture wrapper (map_type in 0..12).",
    ),
    (
        "rl_blood_material_set_color",
        "rl_blood_material_set_color",
        [("mut material: Material", "mut dummy_material"), ("map_type: i32", "0i32"), ("move color: Color", "zero_color()")],
        "bool",
        "Bounds-checked write of material.maps[map_type].color.",
    ),
    (
        "rl_blood_material_set_value",
        "rl_blood_material_set_value",
        [("mut material: Material", "mut dummy_material"), ("map_type: i32", "0i32"), ("value: f32", "0.0f32")],
        "bool",
        "Bounds-checked write of material.maps[map_type].value.",
    ),
    (
        "rl_blood_model_set_material_texture",
        "rl_blood_model_set_material_texture",
        [("mut model: Model", "mut dummy_model"), ("material_index: i32", "0i32"), ("map_type: i32", "0i32"), ("move texture: Texture", "zero_texture()")],
        "bool",
        "Bounds-checked SetMaterialTexture on model.materials[material_index].",
    ),
    (
        "rl_blood_model_set_material_color",
        "rl_blood_model_set_material_color",
        [("mut model: Model", "mut dummy_model"), ("material_index: i32", "0i32"), ("map_type: i32", "0i32"), ("move color: Color", "zero_color()")],
        "bool",
        "Bounds-checked color write on model.materials[material_index].maps[map_type].",
    ),
    (
        "rl_blood_model_set_material_value",
        "rl_blood_model_set_material_value",
        [("mut model: Model", "mut dummy_model"), ("material_index: i32", "0i32"), ("map_type: i32", "0i32"), ("value: f32", "0.0f32")],
        "bool",
        "Bounds-checked float value write on model.materials[material_index].maps[map_type].",
    ),
    (
        "rl_blood_model_set_material_shader",
        "rl_blood_model_set_material_shader",
        [("mut model: Model", "mut dummy_model"), ("material_index: i32", "0i32"), ("move shader: Shader", "zero_shader()")],
        "bool",
        "Bounds-checked shader assignment on model.materials[material_index].",
    ),
    (
        "rl_blood_model_get_mesh",
        "rl_blood_model_get_mesh",
        [("model: Model", "dummy_model"), ("mesh_index: i32", "0i32"), ("mut out_mesh: Mesh", "mut dummy_mesh")],
        "bool",
        "Bounds-checked non-owning read of model.meshes[mesh_index] into out_mesh.",
    ),
    (
        "rl_blood_material_list_get",
        "rl_blood_material_list_get",
        [("mats_ptr: u64", "0u64"), ("index: i32", "0i32"), ("count: i32", "0i32"), ("mut out_mat: Material", "mut dummy_material")],
        "bool",
        "Bounds-checked non-owning read of Material[index] from a LoadMaterials buffer.",
    ),
    (
        "rl_blood_unload_material_list",
        "rl_blood_unload_material_list",
        [("mats_ptr: u64", "0u64"), ("count: i32", "0i32")],
        None,
        "Call UnloadMaterial on each entry of mats_ptr[0..count] and MemFree(mats_ptr).",
    ),
    (
        "rl_blood_model_anim_get",
        "rl_blood_model_anim_get",
        [("anims_ptr: u64", "0u64"), ("index: i32", "0i32"), ("count: i32", "0i32"), ("mut out_anim: ModelAnimation", "mut dummy_model_animation")],
        "bool",
        "Bounds-checked non-owning read of ModelAnimation[index] from LoadModelAnimations buffer.",
    ),
    (
        "rl_blood_unload_model_animations",
        "rl_blood_unload_model_animations",
        [("anims_ptr: u64", "0u64"), ("count: i32", "0i32")],
        None,
        "Call Raylib UnloadModelAnimations on raw u64 address (no-op if 0).",
    ),
    (
        "rl_blood_is_model_animation_valid_at",
        "rl_blood_is_model_animation_valid_at",
        [("model: Model", "dummy_model"), ("anims_ptr: u64", "0u64"), ("anim_index: i32", "0i32"), ("anim_count: i32", "0i32")],
        "bool",
        "Bounds-checked IsModelAnimationValid for anims_ptr[anim_index] against borrowed model.",
    ),
    (
        "rl_blood_update_model_animation_at",
        "rl_blood_update_model_animation_at",
        [("model: Model", "dummy_model"), ("anims_ptr: u64", "0u64"), ("anim_index: i32", "0i32"), ("anim_count: i32", "0i32"), ("frame: f32", "0.0f32")],
        "bool",
        "Bounds- and frame-checked UpdateModelAnimation (Raylib 6.2 float frame) for anims_ptr[anim_index].",
    ),
    (
        "rl_blood_update_model_animation_bones_at",
        "rl_blood_update_model_animation_bones_at",
        [("model: Model", "dummy_model"), ("anims_ptr: u64", "0u64"), ("anim_index: i32", "0i32"), ("anim_count: i32", "0i32"), ("frame: f32", "0.0f32")],
        "bool",
        "Bounds- and frame-checked UpdateModelAnimationBones (Raylib 6.2 float frame) for anims_ptr[anim_index].",
    ),
    (
        "rl_blood_update_model_animation_ex_at",
        "rl_blood_update_model_animation_ex_at",
        [("model: Model", "dummy_model"), ("anims_ptr: u64", "0u64"), ("anim_a_index: i32", "0i32"), ("frame_a: f32", "0.0f32"), ("anim_b_index: i32", "0i32"), ("frame_b: f32", "0.0f32"), ("anim_count: i32", "0i32"), ("blend: f32", "0.0f32")],
        "bool",
        "Bounds- and blend-checked UpdateModelAnimationEx (Raylib 6.2 2-anim float-frame blender).",
    ),
]


def to_snake(name: str) -> str:
    """Convert Raylib PascalCase / camelCase identifiers to clean Blood snake_case."""
    s = name
    # Preserve 2D / 3D / NPatch as cohesive units
    s = s.replace("NPatch", "Npatch")
    s = re.sub(r"([a-z])([23]D)", r"\1_\2", s)
    s = re.sub(r"([A-Z]+)([A-Z][a-z])", r"\1_\2", s)
    s = re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", s)
    s = s.lower()
    s = re.sub(r"_([23])_d\b", r"_\1d", s)
    s = re.sub(r"([a-z])([23]d)\b", r"\1_\2", s)
    s = re.sub(r"_+", "_", s).strip("_")
    return s


def sanitize_ident(name: str) -> str:
    if name in BLOOD_KEYWORDS:
        return f"r#{name}"
    return name


def sanitize_doc(text: str) -> str:
    """Sanitize C comment text for Blood `///` doc lines."""
    return " ".join(text.replace("\r", " ").replace("\n", " ").split())


def canon_struct(c_type: str) -> str:
    t = c_type.strip()
    if t.startswith("const "):
        t = t[6:].strip()
    return STRUCT_ALIASES.get(t, t)


# ---------------------------------------------------------------------------
# Exact 64-bit C ABI Struct Layout Calculator (LP64 / LLP64 identical for Raylib)
# ---------------------------------------------------------------------------

PRIMITIVE_LAYOUT: Dict[str, Tuple[int, int]] = {
    "bool": (1, 1),
    "char": (1, 1),
    "unsigned char": (1, 1),
    "short": (2, 2),
    "unsigned short": (2, 2),
    "int": (4, 4),
    "unsigned int": (4, 4),
    "float": (4, 4),
    "double": (8, 8),
}


def compute_struct_layouts(
    structs: List[dict],
) -> Dict[str, Tuple[int, int, List[Tuple[str, str, int]]]]:
    """Return {struct_name: (sizeof, alignof, [(c_field_name, blood_field_name, offset), ...])}."""
    layouts: Dict[str, Tuple[int, int, List[Tuple[str, str, int]]]] = {}

    def type_size_align(c_type: str) -> Tuple[int, int]:
        t = c_type.strip()
        m = re.match(r"^(.+?)\[(\d+)\]$", t)
        if m:
            base, count = m.group(1).strip(), int(m.group(2))
            bsz, bal = type_size_align(base)
            return (bsz * count, bal)
        if "*" in t or t in POINTER_ALIASES:
            return (8, 8)
        if t in PRIMITIVE_LAYOUT:
            return PRIMITIVE_LAYOUT[t]
        cn = canon_struct(t)
        if cn in layouts:
            sz, al, _ = layouts[cn]
            return (sz, al)
        raise ValueError(f"Unknown field type during layout computation: {c_type!r}")

    for s in structs:
        sname = s["name"]
        off = 0
        max_al = 1
        field_offs: List[Tuple[str, str, int]] = []
        for fld in s["fields"]:
            fsz, fal = type_size_align(fld["type"])
            max_al = max(max_al, fal)
            if off % fal != 0:
                off += fal - (off % fal)
            bname = FIELD_NAME_OVERRIDES.get((sname, fld["name"]), to_snake(fld["name"]))
            field_offs.append((fld["name"], bname, off))
            off += fsz
        if off % max_al != 0:
            off += max_al - (off % max_al)
        layouts[sname] = (off, max_al, field_offs)

    return layouts


# ---------------------------------------------------------------------------
# C Type -> Blood Type Mapping
# ---------------------------------------------------------------------------

PRIMITIVE_BLOOD = {
    "bool": "bool",
    "char": "u8",
    "unsigned char": "u8",
    "short": "i16",
    "unsigned short": "u16",
    "int": "i32",
    "unsigned int": "u32",
    "long": "std.ffi.CLong",
    "unsigned long": "std.ffi.CULong",
    "float": "f32",
    "double": "f64",
}


def field_c_to_blood(c_type: str, struct_names: set) -> Tuple[str, Optional[str]]:
    """Map C struct field type -> (Blood type, optional raw-pointer note)."""
    t = c_type.strip()
    m = re.match(r"^(.+?)\[(\d+)\]$", t)
    if m:
        base, count = m.group(1).strip(), m.group(2)
        bbase, note = field_c_to_blood(base, struct_names)
        return (f"[{bbase}; {count}]", note)
    if "*" in t or t in POINTER_ALIASES:
        orig = POINTER_ALIASES.get(t, t)
        return ("u64", f"C `{t}` ({orig})" if t in POINTER_ALIASES else f"C `{t}`")
    if t in PRIMITIVE_BLOOD:
        return (PRIMITIVE_BLOOD[t], None)
    cn = canon_struct(t)
    if cn in struct_names:
        note = f"C `{t}`" if t != cn else None
        return (cn, note)
    raise ValueError(f"Unhandled struct field C type: {c_type!r}")


def ret_c_to_blood(c_type: str, struct_names: set) -> Optional[str]:
    """Map C function return type -> Blood return type (None for void)."""
    t = c_type.strip()
    if t == "void":
        return None
    if t in PRIMITIVE_BLOOD:
        return PRIMITIVE_BLOOD[t]
    cn = canon_struct(t)
    if cn in struct_names:
        return cn
    if t == "const char *":
        return "Option<std.ffi.CStr>"
    if t == "char *":
        return "Option<std.ffi.MutPtr<u8>>"
    if t == "char **":
        return "Option<std.ffi.MutPtr<u64>>"
    if t == "void *":
        return "Option<std.ffi.MutPtr<()>>"
    if t.endswith(" *"):
        base = t[:-2].strip()
        is_const = False
        if base.startswith("const "):
            is_const = True
            base = base[6:].strip()
        ptr_kind = "Ptr" if is_const else "MutPtr"
        if base in PRIMITIVE_BLOOD:
            return f"Option<std.ffi.{ptr_kind}<{PRIMITIVE_BLOOD[base]}>>"
        bcn = canon_struct(base)
        if bcn in struct_names:
            return f"Option<std.ffi.{ptr_kind}<{bcn}>>"
    raise ValueError(f"Unhandled return C type: {c_type!r}")


CALLBACK_BLOOD_SIGS = {
    "LoadFileDataCallback": "Option<std.ffi.CFn<fn(std.ffi.CStr, std.ffi.MutPtr<i32>) -> u64>>",
    "SaveFileDataCallback": "Option<std.ffi.CFn<fn(std.ffi.CStr, std.ffi.Ptr<()>, i32) -> bool>>",
    "LoadFileTextCallback": "Option<std.ffi.CFn<fn(std.ffi.CStr) -> u64>>",
    "SaveFileTextCallback": "Option<std.ffi.CFn<fn(std.ffi.CStr, std.ffi.CStr) -> bool>>",
    "AudioCallback": "Option<std.ffi.CFn<fn(std.ffi.MutPtr<()>, u32)>>",
}


def param_c_to_blood(
    fn_name: str, p_name: str, c_type: str, struct_names: set
) -> Tuple[str, str]:
    """Map C parameter -> (Blood parameter declaration, dummy call arg expression)."""
    t = c_type.strip()
    bname = PARAM_NAME_OVERRIDES.get((fn_name, p_name), sanitize_ident(to_snake(p_name)))

    # Specific overrides first
    if (fn_name, p_name) in SLICE_PARAM_OVERRIDES:
        ov = SLICE_PARAM_OVERRIDES[(fn_name, p_name)]
        if ov.startswith("mut "):
            return (ov, "mut dummy_u64")
        if ov == "@ptr [Image]":
            return (f"@ptr {bname}: [Image]", "dummy_image_arr")
        if ov == "@ptr mut [u8]":
            return (f"@ptr mut {bname}: [u8]", "mut dummy_u8_arr")
        raise ValueError(f"Unhandled slice override: {ov}")

    if (fn_name, p_name) in MUTPTR_PARAMS:
        bty = MUTPTR_PARAMS[(fn_name, p_name)]
        return (f"{bname}: {bty}", ".None")

    # Callbacks
    if t in CALLBACK_BLOOD_SIGS:
        return (f"{bname}: {CALLBACK_BLOOD_SIGS[t]}", ".None")

    # Primitives by value
    if t in PRIMITIVE_BLOOD:
        bty = PRIMITIVE_BLOOD[t]
        dummy = {
            "bool": "false",
            "u8": "0u8",
            "i16": "0i16",
            "u16": "0u16",
            "i32": "0i32",
            "u32": "0u32",
            "f32": "0.0f32",
            "f64": "0.0f64",
            "std.ffi.CLong": "std.ffi.CLong.from_i64(0)",
            "std.ffi.CULong": "std.ffi.CULong.from_u64(0)",
        }[bty]
        return (f"{bname}: {bty}", dummy)

    # Struct by value -> MUST be `move` in Blood `extern service`
    cn = canon_struct(t)
    if cn in struct_names:
        # Use fresh `zero_<struct>()` in coverage calls so non-Copy >64B structs can be moved repeatedly
        return (f"move {bname}: {cn}", f"zero_{to_snake(cn)}()")

    # C strings
    if t == "const char *":
        if (fn_name, p_name) in NULLABLE_CSTR_PARAMS:
            return (f"{bname}: Option<std.ffi.CStr>", ".None")
        return (f"{bname}: std.ffi.CStr", 'c""')

    # Read-only slices (`const T *` / `const void *`)
    if t == "const void *":
        if (fn_name, p_name) in NULLABLE_SLICE_PARAMS:
            return (f"@ptr {bname}: Option<[u8]>", ".None")
        return (f"@ptr {bname}: [u8]", "dummy_u8_arr")

    if t.startswith("const ") and t.endswith(" *"):
        base = t[6:-2].strip()
        is_nullable = (fn_name, p_name) in NULLABLE_SLICE_PARAMS
        if base in PRIMITIVE_BLOOD:
            bty = PRIMITIVE_BLOOD[base]
            if is_nullable:
                return (f"@ptr {bname}: Option<[{bty}]>", ".None")
            return (f"@ptr {bname}: [{bty}]", f"dummy_{bty}_arr")
        bcn = canon_struct(base)
        if bcn in struct_names:
            if is_nullable:
                return (f"@ptr {bname}: Option<[{bcn}]>", ".None")
            return (f"@ptr {bname}: [{bcn}]", f"dummy_{to_snake(bcn)}_arr")

    # Mutable single-value pointers (`T *`)
    if t.endswith(" *") and not t.startswith("const "):
        base = t[:-2].strip()
        if base in PRIMITIVE_BLOOD:
            bty = PRIMITIVE_BLOOD[base]
            return (f"mut {bname}: {bty}", f"mut dummy_{bty}")
        bcn = canon_struct(base)
        if bcn in struct_names:
            return (f"mut {bname}: {bcn}", f"mut dummy_{to_snake(bcn)}")

    raise ValueError(f"Unhandled parameter in {fn_name}: {c_type!r} {p_name!r}")


# ---------------------------------------------------------------------------
# Emitters
# ---------------------------------------------------------------------------

def parse_color_value(val: str) -> Tuple[int, int, int, int]:
    m = re.search(r"\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}", val)
    if not m:
        raise ValueError(f"Cannot parse Color define value: {val!r}")
    return tuple(int(m.group(i)) for i in range(1, 5))  # type: ignore[return-value]


def generate_sys_blood(api: dict) -> Tuple[str, List[Tuple[str, List[str], Optional[str]]]]:
    """Generate `raylib/src/sys.blood` and return (source, op_call_specs)."""
    structs = api["structs"]
    struct_names = {s["name"] for s in structs}
    enums = api["enums"]
    defines = api["defines"]
    functions = api["functions"]

    lines: List[str] = []
    w = lines.append

    w("// AUTO-GENERATED from tools/raylib_api_6_2.json by tools/gen_raylib.py.")
    w("// Do not hand-edit; re-run `python3 tools/gen_raylib.py` to regenerate.")
    w("// Target: Official Raylib 6.2.0 (Option 1: u64 raw pointer fields in @repr(C) structs).")
    w("")
    w("namespace raylib.sys")
    w("")

    # --- Version & Math Constants ---
    w("// ---------------------------------------------------------------------------")
    w("// Version & Math Constants")
    w("// ---------------------------------------------------------------------------")
    w("")
    for d in defines:
        dt = d["type"]
        dn = d["name"]
        dv = d["value"]
        if dt == "INT" and dn.startswith("RAYLIB_VERSION_"):
            w(f"pub const {dn}: i32 = {dv}")
        elif dt == "STRING" and dn == "RAYLIB_VERSION":
            w(f'pub const {dn}: str = "{dv}"')
    w(f"pub const PI: f32 = {math.pi:.20f}")
    w(f"pub const DEG2RAD: f32 = {math.pi / 180.0:.20f}")
    w(f"pub const RAD2DEG: f32 = {180.0 / math.pi:.20f}")
    w("")

    # --- Structs ---
    w("// ---------------------------------------------------------------------------")
    w("// Raylib 6.2 @repr(C) Structs (35 structs; raw C pointer fields use u64)")
    w("// ---------------------------------------------------------------------------")
    w("")

    # Derive Copy only on structs <= 64 bytes (matching Blood's `large_copy_struct` lint);
    # omit Eq on structs containing fixed-size arrays (array Eq is not auto-derived).
    layouts = compute_struct_layouts(structs)
    struct_has_array: Dict[str, bool] = {}
    for s in structs:
        sname = s["name"]
        has_arr = any("[" in fld["type"] for fld in s["fields"])
        for fld in s["fields"]:
            base = canon_struct(fld["type"].split("[")[0])
            if struct_has_array.get(base, False):
                has_arr = True
        struct_has_array[sname] = has_arr

        sz, _al, _ = layouts[sname]
        is_copy = sz <= 64
        derives: List[str] = []
        if is_copy:
            derives.append("Copy")
        if not has_arr:
            derives.append("Eq")

        desc = sanitize_doc(s.get("description", ""))
        aliases = CANONICAL_TO_ALIASES.get(sname, [])
        if desc:
            w(f"/// {desc}")
        if aliases:
            w(f"/// C typedef alias(es): {', '.join(aliases)}.")
        w("@repr(C)")
        if derives:
            w(f"@derive({', '.join(derives)})")
        w(f"pub struct {sname} {{")
        for fld in s["fields"]:
            bty, ptr_note = field_c_to_blood(fld["type"], struct_names)
            bname = FIELD_NAME_OVERRIDES.get((sname, fld["name"]), to_snake(fld["name"]))
            fdesc = sanitize_doc(fld.get("description", ""))
            doc_parts = []
            if ptr_note:
                doc_parts.append(ptr_note)
            if fdesc:
                doc_parts.append(fdesc)
            if doc_parts:
                w(f"    /// {' — '.join(doc_parts)}")
            w(f"    pub {bname}: {bty}")
        w("}")
        w("")

    # --- Colors ---
    w("// ---------------------------------------------------------------------------")
    w("// Standard Raylib Color Constants (26 compound literals)")
    w("// ---------------------------------------------------------------------------")
    w("")
    for d in defines:
        if d["type"] == "COLOR":
            r, g, b, a = parse_color_value(d["value"])
            desc = sanitize_doc(d.get("description", ""))
            if desc:
                w(f"/// {desc}")
            w(f"pub const {d['name']}: Color = Color {{ r: {r}, g: {g}, b: {b}, a: {a} }}")
    w("")

    # --- Enums ---
    w("// ---------------------------------------------------------------------------")
    w("// Raylib 6.2 Enum Constants (21 enums; ConfigFlags & Gesture are u32)")
    w("// ---------------------------------------------------------------------------")
    w("")
    enum_val_types: Dict[str, str] = {}
    for e in enums:
        ename = e["name"]
        edesc = sanitize_doc(e.get("description", ""))
        ety = "u32" if ename in U32_ENUMS else "i32"
        w(f"// {ename}" + (f": {edesc}" if edesc else ""))
        for v in e["values"]:
            vdesc = sanitize_doc(v.get("description", ""))
            val = v["value"]
            lit = f"0x{val:08x}" if ename == "ConfigFlags" else str(val)
            enum_val_types[v["name"]] = ety
            if vdesc:
                w(f"/// {vdesc}")
            w(f"pub const {v['name']}: {ety} = {lit}")
        w("")

    # Backwards-compat enum alias defines (MOUSE_LEFT_BUTTON, MATERIAL_MAP_DIFFUSE, etc.)
    w("// Backwards-compatibility enum constant aliases")
    for d in defines:
        if d["type"] == "UNKNOWN" and d["value"] in enum_val_types:
            ety = enum_val_types[d["value"]]
            w(f"pub const {d['name']}: {ety} = {d['value']}")
    w("")

    # --- Extern Service Raw ---
    w("// ---------------------------------------------------------------------------")
    w("// Raw C FFI Service (`raylib.sys.Raw`)")
    w("// ---------------------------------------------------------------------------")
    w("")
    w("/// Raw 1:1 C FFI bindings for Raylib 6.2.0 and Layer 0 `shim.c` helpers.")
    w("pub shareable extern service Raw {")

    op_call_specs: List[Tuple[str, List[str], Optional[str]]] = []

    for fn in functions:
        cname = fn["name"]
        bname = to_snake(cname)
        desc = sanitize_doc(fn.get("description", ""))
        params = fn.get("params", [])
        rt = fn["returnType"]

        # Special-case 3 C variadic / va_list functions
        if cname == "SetTraceLogCallback":
            w("    // Note: C SetTraceLogCallback takes va_list (unportable across C ABIs);")
            w("    // use `rl_blood_set_trace_log_cb` below instead.")
            continue

        if cname == "TraceLog":
            w("    /// Show trace log message (safe non-variadic shim wrapper over TraceLog).")
            w('    fn trace_log(log_level: i32, msg: std.ffi.CStr) = "rl_blood_trace_log"')
            op_call_specs.append(("trace_log", ["0i32", 'c""'], None))
            continue

        if cname == "TextFormat":
            w("    /// Format text with one i32 argument via Raylib TextFormat (prefer Blood string interpolation).")
            w('    fn text_format_i32(text: std.ffi.CStr, ... value: i32) -> Option<std.ffi.CStr> = "TextFormat"')
            op_call_specs.append(("text_format_i32", ['c"%d"', "0i32"], "Option<std.ffi.CStr>"))
            continue

        p_decls: List[str] = []
        p_dummies: List[str] = []
        for p in params:
            decl, dummy = param_c_to_blood(cname, p["name"], p["type"], struct_names)
            p_decls.append(decl)
            p_dummies.append(dummy)

        bret = ret_c_to_blood(rt, struct_names)
        ret_str = f" -> {bret}" if bret is not None else ""
        if desc:
            w(f"    /// {desc}")
        w(f'    fn {bname}({", ".join(p_decls)}){ret_str} = "{cname}"')
        op_call_specs.append((bname, p_dummies, bret))

    w("")
    w("    // -----------------------------------------------------------------------")
    w("    // Layer 0 C Shim Helpers (`raylib/native/shim.c`)")
    w("    // -----------------------------------------------------------------------")
    for bname, csym, sparam_specs, sret, sdoc in SHIM_FUNCTIONS:
        # Avoid duplicate `rl_blood_trace_log` symbol with distinct op name (trace_log aliases it)
        pdecls = [p[0] for p in sparam_specs]
        pdummies = [p[1] for p in sparam_specs]
        ret_str = f" -> {sret}" if sret is not None else ""
        w(f"    /// {sdoc}")
        w(f'    fn {bname}({", ".join(pdecls)}){ret_str} = "{csym}"')
        op_call_specs.append((bname, pdummies, sret))

    w("}")
    w("")

    return "\n".join(lines), op_call_specs


def generate_abi_check_c(
    api: dict, layouts: Dict[str, Tuple[int, int, List[Tuple[str, str, int]]]]
) -> str:
    """Generate `raylib/native/abi_check.c` with C11 `_Static_assert`s."""
    lines: List[str] = []
    w = lines.append

    w("/* AUTO-GENERATED from tools/raylib_api_6_2.json by tools/gen_raylib.py.")
    w(" * Compile-time C99/C11 ABI layout guard verifying all 35 Raylib 6.2 structs")
    w(" * against vendored raylib/raylib.h (sizeof, alignof, and every offsetof).")
    w(" */")
    w("")
    w("#include <stddef.h>")
    w("#include <stdint.h>")
    w('#include "raylib/raylib.h"')
    w("")
    w("#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L")
    w("#define RL_STATIC_ASSERT(cond, tag, msg) _Static_assert((cond), msg)")
    w("#define RL_ALIGNOF(T) _Alignof(T)")
    w("#else")
    w("#define RL_STATIC_ASSERT(cond, tag, msg) typedef char rl_sa_##tag[(cond) ? 1 : -1]")
    w("#define RL_ALIGNOF(T) offsetof(struct { char _c; T _t; }, _t)")
    w("#endif")
    w("")
    w('RL_STATIC_ASSERT(RAYLIB_VERSION_MAJOR == 6 && RAYLIB_VERSION_MINOR == 2, raylib_ver_6_2, "Expected vendored Raylib 6.2.x");')
    w('RL_STATIC_ASSERT(sizeof(void *) == 8, ptr_is_64bit, "Option 1 u64 raw pointer struct fields require a 64-bit target");')
    w('RL_STATIC_ASSERT(sizeof(bool) == 1, bool_is_1byte, "Expected 1-byte C _Bool");')
    w("")

    for s in api["structs"]:
        sname = s["name"]
        sz, al, foffs = layouts[sname]
        w(f"/* {sname}: sizeof={sz}, alignof={al} */")
        w(f'RL_STATIC_ASSERT(sizeof({sname}) == {sz}, sizeof_{sname}, "sizeof({sname}) mismatch");')
        w(f'RL_STATIC_ASSERT(RL_ALIGNOF({sname}) == {al}, alignof_{sname}, "alignof({sname}) mismatch");')
        for cname, _bname, off in foffs:
            w(f'RL_STATIC_ASSERT(offsetof({sname}, {cname}) == {off}, offsetof_{sname}_{cname}, "offsetof({sname}, {cname}) mismatch");')
        w("")

    w("int rl_blood_abi_check_ok(void) { return 1; }")
    w("")
    w("static int g_rl_blood_test_log_hits = 0;")
    w("void rl_blood_test_reset_log_hits(void) { g_rl_blood_test_log_hits = 0; }")
    w("void rl_blood_test_inc_log_hits(void) { g_rl_blood_test_log_hits += 1; }")
    w("int rl_blood_test_get_log_hits(void) { return g_rl_blood_test_log_hits; }")
    w("")
    return "\n".join(lines)


def struct_zero_expr(sname: str, structs_by_name: Dict[str, dict]) -> str:
    """Return a valid zero-initialized Blood literal expression for any Raylib struct."""
    s = structs_by_name[sname]
    struct_names = set(structs_by_name.keys())
    parts: List[str] = []
    for fld in s["fields"]:
        bty, _ = field_c_to_blood(fld["type"], struct_names)
        bname = FIELD_NAME_OVERRIDES.get((sname, fld["name"]), to_snake(fld["name"]))
        val = type_zero_expr(bty, structs_by_name)
        parts.append(f"{bname}: {val}")
    return f"{sname} {{ {', '.join(parts)} }}"


def type_zero_expr(bty: str, structs_by_name: Dict[str, dict]) -> str:
    m = re.match(r"^\[(.+); (\d+)\]$", bty)
    if m:
        elem_ty, cnt = m.group(1), m.group(2)
        return f"[{type_zero_expr(elem_ty, structs_by_name)}; {cnt}]"
    prim_zeros = {
        "bool": "false",
        "u8": "0u8",
        "i16": "0i16",
        "u16": "0u16",
        "i32": "0i32",
        "u32": "0u32",
        "u64": "0u64",
        "i64": "0i64",
        "f32": "0.0f32",
        "f64": "0.0f64",
    }
    if bty in prim_zeros:
        return prim_zeros[bty]
    if bty in structs_by_name:
        return f"zero_{to_snake(bty)}()"
    raise ValueError(f"Cannot produce zero expr for {bty!r}")


def generate_layout_and_smoke_tests(
    api: dict,
    layouts: Dict[str, Tuple[int, int, List[Tuple[str, str, int]]]],
    op_call_specs: List[Tuple[str, List[str], Optional[str]]],
) -> str:
    """Generate `raylib/tests/sys_layout_test.blood`."""
    structs = api["structs"]
    structs_by_name = {s["name"]: s for s in structs}

    lines: List[str] = []
    w = lines.append

    w("// AUTO-GENERATED from tools/raylib_api_6_2.json by tools/gen_raylib.py.")
    w("// Verifies:")
    w("//   1. Blood size_of<T>() / align_of<T>() parity with C11 abi_check.c for all 35 structs.")
    w("//   2. Key constants, color literals, and enum discriminants.")
    w("//   3. Live headless Raylib 6.2 FFI + shim.c runtime calls.")
    w("//   4. Lowering call-coverage for EVERY extern service Raw op (chunked across tests).")
    w("")
    w("namespace raylib.sys")
    w("")

    # Zero-initializer helpers for dummy lowering-coverage calls
    w("// Private zero-initialized constructors for lowering call-coverage tests")
    for s in structs:
        sname = s["name"]
        w(f"priv fn zero_{to_snake(sname)}() -> {sname} {{")
        w(f"    {struct_zero_expr(sname, structs_by_name)}")
        w("}")
    w("")

    # Callback helper for live TraceLog callback test (counter stored in abi_check.c)
    w("priv extern service TestCbSyms {")
    w('    @c_symbol("rl_blood_test_trace_cb")')
    w("    fn trace_cb() -> std.ffi.CFn<fn(i32, std.ffi.CStr)>")
    w('    fn reset_log_hits() = "rl_blood_test_reset_log_hits"')
    w('    fn inc_log_hits() = "rl_blood_test_inc_log_hits"')
    w('    fn get_log_hits() -> i32 = "rl_blood_test_get_log_hits"')
    w('    fn abi_check_ok() -> i32 = "rl_blood_abi_check_ok"')
    w("}")
    w("")
    w('@c_fn("rl_blood_test_trace_cb")')
    w("pub fn test_trace_cb(level: i32, msg: std.ffi.CStr) {")
    w("    if level >= 0 && msg.len() > 0 {")
    w("        provide { TestCbSyms } {")
    w("            TestCbSyms.inc_log_hits()")
    w("        }")
    w("    }")
    w("}")
    w("")

    # Test 1: struct sizes and alignments
    w('test "sys struct sizes and alignments match C ABI" {')
    for s in structs:
        sname = s["name"]
        sz, al, _ = layouts[sname]
        w(f"    assert std.mem.size_of<{sname}>() == {sz}u64")
        w(f"    assert std.mem.align_of<{sname}>() == {al}u64")
    w("}")
    w("")

    # Test 2: constants & colors
    w('test "sys version, color, and enum constants" {')
    w("    assert RAYLIB_VERSION_MAJOR == 6")
    w("    assert RAYLIB_VERSION_MINOR == 2")
    w("    assert RAYLIB_VERSION_PATCH == 0")
    w('    assert RAYLIB_VERSION == "6.2"')
    w("    assert RED.r == 230u8 && RED.g == 41u8 && RED.b == 55u8 && RED.a == 255u8")
    w("    assert RAYWHITE.r == 245u8 && RAYWHITE.g == 245u8 && RAYWHITE.b == 245u8 && RAYWHITE.a == 255u8")
    w("    assert BLANK.a == 0u8")
    w("    assert KEY_SPACE == 32")
    w("    assert KEY_ESCAPE == 256")
    w("    assert FLAG_VSYNC_HINT == 0x00000040u32")
    w("    assert FLAG_WINDOW_RESIZABLE == 0x00000004u32")
    w("    assert MOUSE_LEFT_BUTTON == MOUSE_BUTTON_LEFT")
    w("    assert MATERIAL_MAP_DIFFUSE == MATERIAL_MAP_ALBEDO")
    w("}")
    w("")

    # Test 3: live headless Raylib 6.2 & shim.c calls
    w('test "sys headless live Raylib 6.2 and shim calls" {')
    w("    provide { Raw, TestCbSyms } {")
    w("        // Color (4B integer ABI)")
    w("        let red_int = Raw.color_to_int(RED)")
    w("        let red_back = Raw.get_color(red_int.cast_unsigned())")
    w("        assert red_back == RED")
    w("        let faded = Raw.fade(RED, 0.5f32)")
    w("        assert faded.r == RED.r && faded.a == 127u8")
    w("        let norm = Raw.color_normalize(WHITE)")
    w("        assert norm.x == 1.0f32 && norm.y == 1.0f32 && norm.z == 1.0f32 && norm.w == 1.0f32")
    w("        assert Raw.color_from_normalized(norm) == WHITE")
    w("")
    w("        // HFA structs (Vector2 8B, Rectangle 16B)")
    w("        let r1 = Rectangle { x: 0.0f32, y: 0.0f32, width: 10.0f32, height: 10.0f32 }")
    w("        let r2 = Rectangle { x: 5.0f32, y: 5.0f32, width: 10.0f32, height: 10.0f32 }")
    w("        assert Raw.check_collision_recs(r1, r2)")
    w("        let ov = Raw.get_collision_rec(r1, r2)")
    w("        assert ov.x == 5.0f32 && ov.y == 5.0f32 && ov.width == 5.0f32 && ov.height == 5.0f32")
    w("        assert Raw.check_collision_point_rec(Vector2 { x: 2.0f32, y: 3.0f32 }, r1)")
    w("")
    w("        // >16B structs by value & mut Image (Option 1 u64 data ptr -> BitExact)")
    w("        let img = Raw.gen_image_color(4, 4, RED)")
    w("        assert Raw.is_image_valid(img)")
    w("        assert img.width == 4 && img.height == 4 && img.data != 0u64")
    w("        assert Raw.get_image_color(img, 0, 0) == RED")
    w("        Raw.image_color_invert(mut img)")
    w("        let inv = Raw.get_image_color(img, 0, 0)")
    w("        assert inv.r == 25u8 && inv.g == 214u8 && inv.b == 200u8 && inv.a == 255u8")
    w("        // Verify Decision D4 shim copy & unload helpers on LoadImageColors + copy_to_addr")
    w("        let px: [u8; 4] = [0u8; 4]")
    w("        Raw.rl_blood_copy_from_addr(img.data, mut px, 4u64)")
    w("        assert px[0] == 25u8 && px[1] == 214u8 && px[2] == 200u8 && px[3] == 255u8")
    w("        let colors_opt = Raw.load_image_colors(img)")
    w("        let .Some(colors_ptr) = colors_opt else {")
    w("            assert false")
    w("            return")
    w("        }")
    w("        let c_addr = colors_ptr.raw()")
    w("        assert c_addr != 0u64")
    w("        let c_px: [u8; 4] = [0u8; 4]")
    w("        Raw.rl_blood_copy_from_addr(c_addr, mut c_px, 4u64)")
    w("        assert c_px[0] == 25u8 && c_px[1] == 214u8 && c_px[2] == 200u8 && c_px[3] == 255u8")
    w("        let patch: [u8; 4] = [1u8, 2u8, 3u8, 4u8]")
    w("        Raw.rl_blood_copy_to_addr(c_addr, patch, 4u64)")
    w("        let c_px2: [u8; 4] = [0u8; 4]")
    w("        Raw.rl_blood_copy_from_addr(c_addr, mut c_px2, 4u64)")
    w("        assert c_px2[0] == 1u8 && c_px2[1] == 2u8 && c_px2[2] == 3u8 && c_px2[3] == 4u8")
    w("        Raw.rl_blood_unload_image_colors(c_addr)")
    w("        Raw.unload_image(img)")
    w("")
    w("        // Verify LoadUTF8 + rl_blood_cstr_len + rl_blood_unload_utf8 + GetFileModTime (CLong)")
    w("        let cps: [i32; 3] = [65i32, 66i32, 67i32]")
    w("        let utf8_opt = Raw.load_utf8(cps, 3)")
    w("        let .Some(utf8_ptr) = utf8_opt else {")
    w("            assert false")
    w("            return")
    w("        }")
    w("        let u_addr = utf8_ptr.raw()")
    w("        assert Raw.rl_blood_cstr_len(u_addr) == 3u64")
    w("        let u_bytes: [u8; 3] = [0u8; 3]")
    w("        Raw.rl_blood_copy_from_addr(u_addr, mut u_bytes, 3u64)")
    w("        assert u_bytes[0] == 65u8 && u_bytes[1] == 66u8 && u_bytes[2] == 67u8")
    w("        Raw.rl_blood_unload_utf8(u_addr)")
    w('        let _ = Raw.get_file_mod_time(c"nonexistent_raylib_probe_path").to_i64()')
    w("")
    w("        // Camera2D (24B) -> Matrix (64B sret) & Vector2 (8B HFA)")
    w("        let cam = Camera2D {")
    w("            offset: Vector2 { x: 100.0f32, y: 50.0f32 },")
    w("            target: Vector2 { x: 10.0f32, y: 20.0f32 },")
    w("            rotation: 0.0f32,")
    w("            zoom: 2.0f32,")
    w("        }")
    w("        let mat = Raw.get_camera_matrix_2d(cam)")
    w("        assert mat.m0 == 2.0f32 && mat.m5 == 2.0f32")
    w("        let scr = Raw.get_world_to_screen_2d(Vector2 { x: 15.0f32, y: 25.0f32 }, cam)")
    w("        assert scr.x == 110.0f32 && scr.y == 60.0f32")
    w("")
    w("        // Pixel size & CRC32 over Blood slice (@ptr [u8])")
    w("        assert Raw.get_pixel_data_size(4, 4, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) == 64")
    w("        let sample: [u8; 4] = [1u8, 2u8, 3u8, 4u8]")
    w("        assert Raw.compute_crc32(sample, 4) != 0u32")
    w("")
    w("        // TextFormat variadic check")
    w('        let fmt_res = Raw.text_format_i32(c"val=%d", 42)')
    w("        assert fmt_res is .Some(_)")
    w("")
    w("        // Verify C11 abi_check.c compiled & linked cleanly")
    w("        assert TestCbSyms.abi_check_ok() == 1")
    w("")
    w("        // TraceLog + TraceLogCallback via shim.c trampoline")
    w("        TestCbSyms.reset_log_hits()")
    w("        Raw.set_trace_log_level(LOG_INFO)")
    w("        Raw.rl_blood_set_trace_log_cb(.Some(TestCbSyms.trace_cb()))")
    w('        Raw.trace_log(LOG_INFO, c"raylib.sys smoke test")')
    w("        Raw.rl_blood_set_trace_log_cb(.None)")
    w("        assert TestCbSyms.get_log_hits() >= 1")
    w("")
    w("        // Phase 4A shim helpers: MemAlloc copy/cstr + null/bounds guards")
    w("        let payload: [u8; 4] = [65u8, 66u8, 67u8, 68u8]")
    w("        let cp_addr = Raw.rl_blood_mem_alloc_copy(payload, 4u64)")
    w("        assert cp_addr != 0u64")
    w("        let cp_back: [u8; 4] = [0u8; 4]")
    w("        Raw.rl_blood_copy_from_addr(cp_addr, mut cp_back, 4u64)")
    w("        assert cp_back[0] == 65u8 && cp_back[3] == 68u8")
    w("        Raw.rl_blood_free_raylib_mem(cp_addr)")
    w("        let cs_addr = Raw.rl_blood_mem_alloc_cstr(payload, 4u64)")
    w("        assert cs_addr != 0u64 && Raw.rl_blood_cstr_len(cs_addr) == 4u64")
    w("        Raw.rl_blood_free_raylib_mem(cs_addr)")
    w("        let empty_shader = zero_shader()")
    w("        assert Raw.rl_blood_shader_get_loc(empty_shader, 0) == -1")
    w("        assert !Raw.rl_blood_shader_set_loc(mut empty_shader, 0, 1)")
    w("        let empty_model = zero_model()")
    w("        let out_mesh = zero_mesh()")
    w("        assert !Raw.rl_blood_model_get_mesh(empty_model, 0, mut out_mesh)")
    w("        assert !Raw.rl_blood_is_model_animation_valid_at(empty_model, 0u64, 0, 0)")
    w("        assert !Raw.rl_blood_update_model_animation_at(empty_model, 0u64, 0, 0, 0.0f32)")
    w("        assert !Raw.rl_blood_update_model_animation_bones_at(empty_model, 0u64, 0, 0, 0.0f32)")
    w("        assert !Raw.rl_blood_update_model_animation_ex_at(empty_model, 0u64, 0, 0.0f32, 0, 0.0f32, 0, 0.5f32)")
    w("    }")
    w("}")
    w("")

    # Test 4+: Chunked lowering call-coverage tests (~80 ops per test so functions stay small)
    chunk_size = 80
    total_chunks = (len(op_call_specs) + chunk_size - 1) // chunk_size
    for ci in range(total_chunks):
        chunk = op_call_specs[ci * chunk_size : (ci + 1) * chunk_size]
        w(f'test "sys lowering coverage batch {ci + 1} of {total_chunks}" {{')
        w("    provide { Raw } {")
        w("        let run_flag: bool = false")
        w("        if run_flag {")
        # Declare only the dummy locals referenced in this chunk
        used_tokens = set()
        for _op, args, _ret in chunk:
            for a in args:
                tok = a.removeprefix("mut ").strip()
                if tok.startswith("dummy_"):
                    used_tokens.add(tok)

        # Scalar / array dummies
        scalar_arr_decls = {
            "dummy_u8_arr": "let dummy_u8_arr: [u8; 4] = [0u8; 4]",
            "dummy_i32_arr": "let dummy_i32_arr: [i32; 4] = [0i32; 4]",
            "dummy_u32_arr": "let dummy_u32_arr: [u32; 4] = [0u32; 4]",
            "dummy_f32_arr": "let dummy_f32_arr: [f32; 4] = [0.0f32; 4]",
            "dummy_i32": "let dummy_i32: i32 = 0i32",
            "dummy_u32": "let dummy_u32: u32 = 0u32",
            "dummy_u64": "let dummy_u64: u64 = 0u64",
            "dummy_f32": "let dummy_f32: f32 = 0.0f32",
        }
        for tok, decl in scalar_arr_decls.items():
            if tok in used_tokens:
                w(f"            {decl}")

        for s in structs:
            sn = to_snake(s["name"])
            if f"dummy_{sn}" in used_tokens:
                w(f"            let dummy_{sn}: {s['name']} = zero_{sn}()")
            if f"dummy_{sn}_arr" in used_tokens:
                w(f"            let dummy_{sn}_arr: [{s['name']}; 1] = [zero_{sn}()]")

        for op, args, ret in chunk:
            call_str = f"Raw.{op}({', '.join(args)})"
            if ret is not None:
                w(f"            let _ = {call_str}")
            else:
                w(f"            {call_str}")
        w("        }")
        w(f"        assert !run_flag")
        w("    }")
        w("}")
        w("")

    return "\n".join(lines)


def main() -> int:
    repo_root = pathlib.Path(__file__).resolve().parent.parent
    ap = argparse.ArgumentParser(description="Generate Raylib 6.2 Blood FFI bindings.")
    ap.add_argument("--api", type=pathlib.Path, default=repo_root / "tools/raylib_api_6_2.json")
    ap.add_argument("--out-sys", type=pathlib.Path, default=repo_root / "raylib/src/sys.blood")
    ap.add_argument("--out-abi-c", type=pathlib.Path, default=repo_root / "raylib/native/abi_check.c")
    ap.add_argument("--out-test", type=pathlib.Path, default=repo_root / "raylib/tests/sys_layout_test.blood")
    ap.add_argument("--dry-run", action="store_true", help="Run generation in memory without writing files")
    args = ap.parse_args()

    api = json.loads(args.api.read_text(encoding="utf-8"))
    layouts = compute_struct_layouts(api["structs"])
    sys_src, op_specs = generate_sys_blood(api)
    abi_c_src = generate_abi_check_c(api, layouts)
    test_src = generate_layout_and_smoke_tests(api, layouts, op_specs)

    print(
        f"Generated Raylib {api['defines'][4]['value']} bindings: "
        f"{len(api['structs'])} structs, {len(api['enums'])} enums, "
        f"{len([d for d in api['defines'] if d['type'] == 'COLOR'])} colors, "
        f"{len(op_specs)} Raw extern ops "
        f"({len(api['functions']) - 1} Raylib + {len(SHIM_FUNCTIONS)} shim)."
    )

    if args.dry_run:
        return 0

    for path, content in [
        (args.out_sys, sys_src),
        (args.out_abi_c, abi_c_src),
        (args.out_test, test_src),
    ]:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")
        print(f"  wrote {path} ({len(content.splitlines())} lines)")

    return 0


if __name__ == "__main__":
    sys.exit(main())
