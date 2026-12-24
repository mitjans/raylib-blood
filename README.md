# raylib-blood

Idiomatic, memory-safe **Raylib 6.2.0** bindings for the [Blood](https://blood-lang.org/) programming language (`v0.0.19`).

- **Zero setup / vendored Raylib 6.2.0:** Official `raysan5/raylib` v6.2.0 C/Objective-C sources are vendored directly inside `raylib/native/raylib/` (zero symlinks) and compiled automatically by `blood` via `raylib/package.blood`. Downstream packages require **no** `libraylib` install, **no** `pkg-config`, and **no** `ffi` block of their own.
- **100% raw API + 240 C ABI compile-time guards:** `raylib.sys` auto-generates bindings for all **619 / 619** Raylib 6.2 functions, **35 / 35** `@repr(C)` structs, **21 / 21** enums, and **26 / 26** color constants from official `tools/raylib_api_6_2.json`, verified by **240** compile-time C99/C11 `sizeof` / `alignof` / `offsetof` static assertions (`abi_check.c`) plus Blood `size_of` / `align_of` tests.
- **Zero `std.Unsafe` (Decision D4 compliant):** External packages cannot use `std.Unsafe` in Blood `v0.0.19`; all C buffer copies, string length checks, and Raylib-allocator frees route through a minimal 115-LOC `raylib/native/shim.c`.
- **Compile-time leak & double-free prevention:** GPU, CPU, and audio resources (`Image`, `AnimatedImage`, `Texture2D`, `RenderTexture2D`, `Font`, `Wave`, `Sound`, `SoundAlias`, `Music`, `AudioStream`) are sealed `pub linear struct` handles — forgetting to unload a handle fails `blood check` with `linear_not_consumed`.
- **Capability layers & scoped drawing:** Window and audio lifetimes use stateful capability layers (`Window.Live`, `Audio.Live`) with automatic `defer` teardown, and `Begin*` / `End*` pairs use zero-allocation scoped brace closures (`raylib.draw`, `mode_2d`, `mode_3d`, `texture_mode`, `scissor_mode`, `blend_mode`).
- **Pure-Blood math, camera & procedural audio:** `raylib.math` (`146 / 146` `raymath.h`), `raylib.camera` (`12 / 12` `rcamera.h`), and `raylib.build_sine_wav` require zero FFI and run under `blood test --engine vm`.

---

## Quick Start

### Requirements

- **Blood `v0.0.19`+** (`blood` on `$PATH`, e.g. `export PATH="$HOME/.blood/bin:$PATH"`)
- **Clang 16+** (`$BLOOD_CC` or system `clang`)
- **Platform native dependencies** (linked automatically by `raylib/package.blood`):
  - **macOS 15+ (arm64):** Xcode Command Line Tools (`OpenGL`, `Cocoa`, `IOKit`, `CoreAudio`, `CoreVideo`, `QuartzCore` frameworks — zero third-party installs).
  - **Linux (x86-64 / arm64, X11):** OpenGL + X11 development libraries (`libgl-dev`, `libx11-dev`, `libpthread`, `libdl`, `libm`, `librt`).
  - **Windows (x64, experimental in Blood 0.x):** Clang 16+, `lld-link`, MSVC Build Tools, Windows SDK (`opengl32`, `gdi32`, `winmm`, `shell32`).

### Use as a Dependency

Add `raylib` to your `package.blood` (note: your consumer package needs **no `ffi` block** — only `allow_ffi: true` on the dependency):

```blood
Package {
    name: "my_game"
    version: "0.1.0"
    deps: [
        Dep {
            name: "raylib"
            source: .Git { url: "https://github.com/mitjans/raylib-blood.git", tag: "v0.1.0" }
            allow_ffi: true
        }
    ]
}
```

### Minimal 2D Example

```blood
namespace my_game

priv fn run() needs { raylib.Raylib, raylib.Window } {
    let center = raylib.math.vec2(400.0f32, 225.0f32)
    while !raylib.Window.should_close() {
        raylib.draw { mut d =>
            d.clear(raylib.RAYWHITE)
            d.circle_v(center, 48.0f32, raylib.SKYBLUE)
            d.text_cstr(c"Hello from Blood + Raylib 6.2!", 220, 40, 22, raylib.DARKGRAY)
            d.fps(16, 16)
        }
    }
}

pub fn main() {
    let cfg = raylib.WindowConfig {
        width: 800
        height: 450
        title: "Hello Raylib + Blood"
        target_fps: 60
        flags: std.Flags32.of(raylib.ConfigFlag.VsyncHint)
        log_level: .Some(.Warning)
    }
    provide { raylib.Live, raylib.Window.Live(cfg) } {
        run()
    }
}
```

### Build & Run This Repository

```sh
# 1. Load, typecheck, and lint the workspace
blood load .
blood check
blood lint

# 2. Run pure Blood tests on the VM (zero FFI — 11 tests: raymath 146/146, rcamera 12/12, enums, bitflags, WAV)
blood test raylib/tests/math_test.blood --engine vm

# 3. Run the full native test suite (34 tests: 11 VM/pure, 11 ABI/634-op FFI, 12 headless safe API & 3D/camera parity)
blood test
blood test --release

# 4. Build and run the interactive 2D + Procedural Audio demo
blood run examples.main
# Or build an optimized standalone executable:
blood build examples.main -o raylib_demo && ./raylib_demo

# 5. Build and run the interactive 3D + Ray-Picking + Procedural Audio demo
blood run examples_3d.main
# Or build an optimized standalone executable:
blood build examples_3d.main -o raylib_demo3d && ./raylib_demo3d
```

- **2D Demo (`examples/src/main.blood`):** WASD/Arrow movement, bouncing gradient orbs with vector reflection, a tiled procedural `Texture2D`, smooth `Camera2D` tracking + zoom (`Wheel` / `Q` / `E` / `R`), and procedural bounce/chime audio synthesized in pure Blood (`build_sine_wav` -> `Wave` -> `Sound`) with zero external asset files and zero `ffi` block in `examples/package.blood`.
- **3D Demo (`examples_3d/src/main.blood`):** Orbital/Free camera toggle (`Tab` / `C`), Perspective/Orthographic projection toggle (`P`), WASD + Q/E + RMB `raylib.camera` controls + wheel zoom, ground plane/grid/axes, 5 pickable 3D primitives, a procedural checked `Texture2D` billboard, live mouse ray picking (`get_screen_to_world_ray` + `get_ray_collision_sphere`/`box`) with per-object pitched `build_sine_wav` chimes, and zero `ffi` block in `examples_3d/package.blood`.

---

## Porting Status Tracker (Raylib 6.2.0)

Every count below is programmatically verified against the vendored official Raylib 6.2.0 headers (`raylib/native/raylib/{raylib,raymath,rlgl,rcamera}.h`), `tools/raylib_api_6_2.json`, `raylib/src/sys.blood`, `raylib/src/math.blood`, `raylib/src/camera.blood`, and `raylib/src/{enums,resources,files,images,core,draw2d,draw3d,audio}.blood`.

### High-Level Module Coverage

| Module / Header | Raw FFI (`raylib.sys`) | Safe Idiomatic API (`raylib` / `raylib.math` / `raylib.camera`) | Summary: Done vs. Missing |
|---|---:|---:|---|
| **Core** *(Window / Input / Timing / Files / Misc)* | **180 / 180** (100%) | **157 / 180** (87.2%) | **Done:** Window lifecycle & `Window.Live`, monitors/DPI/clipboard (`Image` + text), event-wait/custom frame, cursor, timing, RNG, logging, keyboard/mouse/gamepad (incl. vibration & mappings)/touch input, 2D camera transforms, file & directory ops (`FilePathList -> Vec<str>`), dropped files, DEFLATE compression, Base64, CRC32. **Missing (23):** 5 custom callbacks, 3 `Mem*`, MD5/SHA hashes *(covered by `std.crypto`)*, 5 C path string slicers *(covered by `std.path`)*, `FileTextReplace`/`FindIndex`, `SetWindowIcons`, `GetWindowHandle`, `Load`/`UnloadRandomSequence`, `ExportDataAsCode`. |
| **Shapes (2D)** | **75 / 75** (100%) | **75 / 75** (100%) ✅ | **Complete:** All 2D primitives (pixels, lines/dashed/bezier/strip, circles/sectors/rings/ellipses/gradients, rectangles/pro/rounded, triangles/fans/strips, polygons), all 15 2D splines, all 2D collisions (`Recs`, `Circles`, `CircleRec`, `CircleLine`, `Point*`, `Lines`, `GetCollisionRec`), and `Set`/`GetShapesTexture`. |
| **Textures & Images** | **125 / 125** (100%) | **125 / 125** (100%) ✅ | **Complete:** `Image`/`AnimatedImage`/`Texture2D`/`RenderTexture2D` linear handles, all load/gen/export (`export_image_to_memory` via D4 shim)/noise/blur/convolution/dither/alpha/palette ops, all CPU `ImageDraw*` (incl. 6.2 `image_draw_circle_gradient`), cubemaps, `load_render_texture_ex`, GPU upload/mipmaps/filter/wrap, all 6 `DrawTexture*`, and all 17 color/pixel utilities. |
| **Text & Fonts** | **59 / 59** (100%) | **27 / 59** (45.8%) | **Done:** `Font` linear handle + borrowed `DefaultFont`, `load_font`/`ex`/`from_image`/`from_memory`, `export_font_as_code`, `set_text_line_spacing`, `draw_fps`/`text`/`ex`/`pro`/`codepoint`/`codepoints` (+ `*_cstr` fast paths), `measure_text`/`ex`/`codepoints`, `get_glyph_{index,info,atlas_rec}`, `load_codepoints`, `load_utf8`, `get_codepoint_count`, `codepoint_to_utf8`. **Missing (32):** low-level `Load`/`UnloadFontData` + `GenImageFontAtlas` (3), raw C codepoint cursor fns (3), `Load`/`UnloadTextLines` (2), and 24 legacy C `Text*` string helpers *(intentionally superseded by Blood `std.text` + `"$x"` interpolation)*. |
| **Audio** *(Wave / Sound / Music / Stream)* | **66 / 66** (100%) | **61 / 66** (92.4%) | **Done (100% of non-callback APIs):** `Audio.Live` device layer, `Wave`/`Sound`/`SoundAlias`/`Music`/`AudioStream` linear handles, load/from-memory, wave edit/export + `load_wave_samples`, `update_sound`, full playback/volume/pitch/pan/seek/stream update, plus pure-Blood `build_sine_wav`. **Missing (5):** safe wrappers for the 5 `AudioCallback` stream/mixed processor hooks. |
| **Models & 3D** *(incl. 3D camera, rays, primitives & collisions)* | **82 / 82** (100%) | **41 / 82** (50.0%) | **Done (100% of non-Model/Mesh 3D APIs):** Scoped `mode_3d` / `Draw2D.mode_3d` + fluent `Draw3D` (25 methods), `UpdateCamera`/`Pro`, `CameraMode`/`CameraProjection` enums, all 5 screen-to-world ray & projection ops (`GetCameraMatrix` parity-verified vs `raylib.camera`), all 25 3D primitives, bounding box & billboards, and all 7 non-Mesh 3D collisions (`Spheres`, `Boxes`, `BoxSphere`, `Ray*`). **Missing (41):** `Model` (9), `Mesh` & `GenMesh*` (20), `Material` (6), `ModelAnimation` (5), `GetRayCollisionMesh` (1). |
| **Shaders** | **12 / 12** (100%) | **0 / 12** (0.0%) | **Done:** Raw FFI ops & `Shader` struct ABI-verified. **Missing (12):** `Shader` linear handle, `shader_mode` guard, `load_shader`/`from_memory`, typed uniform setters (`set_shader_f32`/`vec2`/`vec3`/`vec4`/`i32`/`mat4`/`texture`) replacing raw `const void *`. |
| **VR / Automation / Gestures** | **20 / 20** (100%) | **8 / 20** (40.0%) | **Done:** **100% of Gestures (`8 / 8`)** + `std.Flags32<Gesture>` (`set_gestures_enabled`, `is`/`get_gesture_detected`, hold/drag/pinch vectors & angles). **Missing (12):** `AutomationEventList` recording/playback (8), `VrStereoConfig` + `vr_stereo_mode` (4). |
| **Subtotal: `raylib.h` (6.2.0)** | **619 / 619** (100%)¹ | **494 / 619** (79.8%) | Full raw coverage + 100% Shapes 2D, 100% Textures & Images, 100% Gestures, 100% non-callback Audio, 100% non-Model/Mesh 3D. |
| **`raymath.h` (v2.0)** *(pure Blood)* | *N/A* ² | **146 / 146** (100%) ✅³ | **Complete:** `6/6` scalar, `31/31` `Vector2`, `39/39` `Vector3`, `22/22` `Vector4`, `24/24` `Quaternion` (over `Vector4`, double-cover `±q`), `24/24` `Matrix` (incl. 6.2 `matrix_multiply_value`, `matrix_compose`, `matrix_decompose -> MatrixDecomposed`) + `21` extra pure-Blood helpers = **167** public fns (zero FFI, VM-tested). |
| **`rcamera.h`** *(pure Blood)* | *N/A* ² | **12 / 12** (100%) ✅ | **Complete:** Pure-Blood `raylib.camera` over `Camera3D` + `raylib.math` (`get_camera_{forward,up,right,view_matrix,projection_matrix}`, `camera_move_{forward,up,right,to_target}`, `camera_{yaw,pitch,roll}` + `CameraPitchOptions`, 6.2 `0.05`/`4000.0` cull constants; C-vs-Blood matrix parity verified). |
| **`rlgl.h` (v6.0)** *(low-level GL)* | **0 / 163** (0.0%) | **0 / 163** (0.0%) | Symbols already compiled into vendored `rcore.c`; bindings pending (requires `rlVertexBuffer` `#if` parser override). |

> ¹ `raylib.sys.Raw` exposes **634** ops total: `617` direct Raylib 6.2 C symbols + `2` safe `shim.c` wrappers (`rl_blood_trace_log` for variadic `TraceLog`, `rl_blood_set_trace_log_cb` for `va_list` `SetTraceLogCallback`) + `14` Decision D4 memory/unload helpers (`rl_blood_copy_*`, `rl_blood_cstr_len`, `rl_blood_read_u64_at`, `rl_blood_free_raylib_mem`, `rl_blood_unload_*`) + `1` fixed-arity `text_format_i32`.
> ² `raymath.h` and `rcamera.h` are intentionally ported to pure Blood rather than bound over FFI for zero call overhead, full LLVM inlining, and VM testability (`--engine vm`).
> ³ `146 / 146` direct `raymath.h` counterparts plus `21` idiomatic Blood helpers (`167` total functions plus `MatrixDecomposed` in `raylib.math`).

### Types, Resources, Enums, Callbacks & Scoped Guards

| Category | Raw (`raylib.sys`) | Safe (`raylib`) | Implemented | Remaining |
|---|---:|---:|---|---|
| **`@repr(C)` Structs** | **35 / 35** | *reused / wrapped* | All 35 structs (`167` fields, Option 1 `u64` ptrs, `240` C static asserts) | — |
| **Color Constants** | **26 / 26** | **26 / 26** | `LIGHTGRAY` .. `RAYWHITE` | — |
| **Enums** | **21 / 21** (`305` consts) | **17 / 21** | `Key`, `MouseButton`, `MouseCursor`, `GamepadButton`, `GamepadAxis`, `PixelFormat`, `TextureFilter`, `TextureWrap`, `CubemapLayout`, `FontType`, `BlendMode`, `LogLevel`, `NPatchLayout`, `ConfigFlag`, `Gesture`, `CameraMode`, `CameraProjection` | `MaterialMapIndex`, `ShaderLocationIndex`, `ShaderUniformDataType`, `ShaderAttributeDataType` (4) |
| **Bitflags (`std.Flags32`)** | **2 / 2** (`u32` consts) | **2 / 2** | `ConfigFlag`, `Gesture` (manual `impl std.BitFlags` for sparse masks) | — |
| **Linear Handles (`linear struct`)** | — | **10 / 16** | `Image`, `AnimatedImage`, `Texture2D`, `RenderTexture2D`, `Font`, `Wave`, `Sound`, `SoundAlias`, `Music`, `AudioStream` *(+ non-owning `DefaultFont`, `TextureRef`)* | `Shader`, `Mesh`, `Model`, `Material`, `ModelAnimations`, `VrStereoConfig` (6) |
| **Scoped `Begin*`/`End*` Guards** | **8 / 8** | **6 / 8** | `draw`, `mode_2d`, `mode_3d`, `texture_mode`, `scissor_mode`, `blend_mode` | `shader_mode`, `vr_stereo_mode` (2) |
| **Callbacks** | **6 / 6** | **0 / 6** | All 6 reachable on `Raw` (`TraceLogCallback` via `shim.c` `vsnprintf` trampoline) | Safe ergonomics for `TraceLogCallback`, `AudioCallback`, and `Load`/`SaveFile*Callback` (6) |

<details>
<summary><strong>Detailed Checklist of Remaining Safe API Items by Module (125 of 619 remaining — click to expand)</strong></summary>

- **Shapes 2D:** ✅ **75 / 75 (100% complete)**
- **Textures & Images:** ✅ **125 / 125 (100% complete)**
- **Gestures:** ✅ **8 / 8 (100% complete)**
- **`raymath.h` (pure Blood `raylib.math`):** ✅ **146 / 146 (100% complete)**
- **`rcamera.h` (pure Blood `raylib.camera`):** ✅ **12 / 12 (100% complete)**
- **Core (23 remaining in safe `raylib`):**
  - [ ] Window / Random / Export (5): `SetWindowIcons`, `GetWindowHandle`, `LoadRandomSequence`/`UnloadRandomSequence`, `ExportDataAsCode`
  - [ ] Custom Callbacks (5): `SetTraceLogCallback`, `SetLoadFileDataCallback`, `SetSaveFileDataCallback`, `SetLoadFileTextCallback`, `SetSaveFileTextCallback`
  - [ ] Low-level Allocators (3, unnecessary in safe Blood): `MemAlloc`, `MemRealloc`, `MemFree`
  - [ ] Path String & File Text Helpers (7, low priority — use Blood `std.path` / `std.text`): `FileTextReplace`, `FileTextFindIndex`, `GetFileExtension`, `GetFileName`, `GetFileNameWithoutExt`, `GetDirectoryPath`, `GetPrevDirectoryPath`
  - [ ] Hashes (3, low priority — use Blood `std.crypto`): `ComputeMD5`, `ComputeSHA1`, `ComputeSHA256`
- **Text & Fonts (32 remaining — 8 font/codepoint/lines + 24 legacy C string helpers):**
  - [ ] Low-level Font Atlas (3): `LoadFontData`, `GenImageFontAtlas`, `UnloadFontData`
  - [ ] Raw C Codepoint Cursors & Lines (5): `GetCodepoint`, `GetCodepointNext`, `GetCodepointPrevious`, `LoadTextLines`, `UnloadTextLines`
  - [ ] Legacy C String Helpers (24, intentionally superseded by Blood `std.text` + `"$x"` interpolation): `TextCopy`, `TextIsEqual`, `TextLength`, `TextFormat`, `TextSubtext`, `TextRemoveSpaces`, `GetTextBetween`, `TextReplace*`, `TextInsert*`, `TextJoin`, `TextSplit`, `TextAppend`, `TextFindIndex`, `TextTo{Upper,Lower,Pascal,Snake,Camel,Integer,Float}`
- **Audio (5 remaining — all non-callback APIs complete):**
  - [ ] Audio Callbacks / Processors (5): `SetAudioStreamCallback`, `{Attach,Detach}Audio{Stream,Mixed}Processor`
- **Models & 3D (41 remaining — `mode_3d`, camera/rays, 25 primitives & billboards, and 7 non-Mesh collisions complete):**
  - [ ] `Model` (9): `LoadModel`, `LoadModelFromMesh`, `IsModelValid`, `UnloadModel`, `GetModelBoundingBox`, `DrawModel`, `DrawModelEx`, `DrawModelWires`, `DrawModelWiresEx`
  - [ ] `Mesh` & `GenMesh*` (20): `UploadMesh`, `UpdateMeshBuffer`, `UnloadMesh`, `DrawMesh`, `DrawMeshInstanced`, `GetMeshBoundingBox`, `GenMeshTangents`, `ExportMesh`, `ExportMeshAsCode`, `GenMeshPoly`, `GenMeshPlane`, `GenMeshCube`, `GenMeshSphere`, `GenMeshHemiSphere`, `GenMeshCylinder`, `GenMeshCone`, `GenMeshTorus`, `GenMeshKnot`, `GenMeshHeightmap`, `GenMeshCubicmap`
  - [ ] `Material` (6): `LoadMaterials`, `LoadMaterialDefault`, `IsMaterialValid`, `UnloadMaterial`, `SetMaterialTexture`, `SetModelMeshMaterial`
  - [ ] `ModelAnimation` (5): `LoadModelAnimations`, `UpdateModelAnimation`, `UpdateModelAnimationEx`, `UnloadModelAnimations`, `IsModelAnimationValid`
  - [ ] Mesh Raycast (1): `GetRayCollisionMesh`
- **Shaders (12 remaining):** `BeginShaderMode`/`EndShaderMode`, `LoadShader`/`FromMemory`, `IsShaderValid`, `GetShaderLocation`/`Attrib`, `SetShaderValue`/`V`/`Matrix`/`Texture`, `UnloadShader`.
- **VR & Automation (12 remaining):** `VrStereoConfig` + `BeginVrStereoMode`/`EndVrStereoMode` (4), `AutomationEventList` recording/playback (8).
- **Companion headers:** `rlgl.h` (163).

</details>

---

## Roadmap: What to Port Next

1. **✅ Phase 1 — Foundation & 2D + Audio MVP (Complete)**
   - Vendored Raylib 6.2.0, reproducible codegen (`619/619` raw ops + `240` C static asserts), Decision D4 `shim.c`, pure-Blood `raylib.math` 2D, core 2D + Audio safe wrapper, interactive 2D demo.
2. **✅ Phase 2 — Complete 2D, Image, Text, File & Audio Polish (Complete)**
   - `100%` Shapes 2D (`75/75`, incl. all 15 splines & polygon/line collisions), `100%` Textures & Images (`125/125`, incl. `AnimatedImage`, `export_image_to_memory`, noise/filters/convolution/dither/palette, cubemaps, `load_render_texture_ex`), `100%` Gestures (`8/8`), `Font`/glyph/Unicode APIs, `FilePathList -> Vec<str>` directory/dropped files, DEFLATE/Base64/CRC32, touch/gamepad vibration, `SoundAlias`/`UpdateSound`/`ExportWave`.
3. **✅ Phase 3 — 3D Core, `Camera3D`, `rcamera` & Full Pure-Blood `raymath` (Complete)**
   - `100%` pure-Blood `raylib.math` (`146/146` `raymath.h`: `Vector3`, `Vector4`, `Quaternion`, full `Matrix` incl. `matrix_multiply_value`/`matrix_compose`/`matrix_decompose`) and `100%` pure-Blood `raylib.camera` (`12/12` `rcamera.h` + `CameraPitchOptions`), verified under `--engine vm` and C-vs-Blood parity tests.
   - Safe `CameraMode` & `CameraProjection` enums, scoped `mode_3d` / `Draw2D.mode_3d` + fluent `Draw3D`, `UpdateCamera`/`Pro`, screen-to-world rays & projections, all 25 3D primitives & billboards, all 7 non-Mesh 3D collisions, and standalone zero-`ffi` `examples_3d` interactive 3D + ray-picking + procedural audio demo.
4. **🔜 Phase 4 — Shaders, Models, Meshes, Materials, Animations & Safe Callbacks (Up Next)**
   - `Shader` linear handle + `shader_mode` scoped guard + typed uniform setters (`set_shader_f32`, `vec2`, `vec3`, `vec4`, `i32`, `mat4`, `texture`) and `ShaderLocationIndex` / `ShaderUniformDataType` / `ShaderAttributeDataType` enums.
   - `Mesh`, `Model`, `Material`, and `ModelAnimations` linear handles (`MaterialMapIndex`), `GenMesh*`, glTF/OBJ model loading, instanced rendering, skeletal animation updates, and `GetRayCollisionMesh`.
   - Safe ergonomics for `TraceLogCallback`, `Load`/`SaveFile*Callback`, and real-time-safe `AudioCallback` guidance.
5. **Phase 5 — `rlgl`, VR / Automation & Cross-Platform CI**
   - Generate `raylib.rlgl` bindings from `rlgl.h` (with an explicit generator override for `rlVertexBuffer`, whose `#if defined(GRAPHICS_API_OPENGL_*)` fields are mangled by upstream `raylib_parser`).
   - Add `VrStereoConfig` (`vr_stereo_mode`) and `AutomationEventList` wrappers.
   - Add CI validation on macOS arm64, Linux (X11 & Wayland), and Windows x64; optionally port `tools/gen_raylib.py` to Blood using `std.json.Cursor`.

---

## Architecture & Code Generation

```text
┌───────────────────────────────────────────────────────────────────────────┐
│ Layer 3: `raylib` (Safe Idiomatic Blood API — Zero `std.Unsafe`)          │
│   raylib/src/{enums,resources,files,images,core,draw2d,draw3d,audio}.blood│
│   • Stateful `Window.Live` & `Audio.Live` capability layers (`defer`)     │
│   • 10 sealed `linear struct` handles + 6 scoped `Begin*`/`End*` closures │
│   • 17 typed enums, 2 `std.Flags32` bitflags, arena `CStr` + `*_cstr`     │
├─────────────────────────────────┬─────────────────────────────────────────┤
│ Layer 2: `raylib.{math,camera}` │ Layer 1: `raylib.sys` (Auto-Generated)  │
│   raylib/src/{math,camera}.blood│   raylib/src/sys.blood                  │
│   • 146/146 `raymath.h` (pure)  │   • 35 `@repr(C)` structs (`u64` ptrs)  │
│   • 12/12 `rcamera.h` (pure)    │   • 345 constants + 634 `Raw` FFI ops   │
├─────────────────────────────────┴─────────────────────────────────────────┤
│ Layer 0: Native C / Vendored Raylib 6.2.0 (`raylib/native/`)              │
│   • `shim.c` (115 LOC): `TraceLog` `"%s"` + `va_list` trampoline & D4 copy│
│   • `abi_check.c`: 240 C99/C11 static asserts vs `raylib/raylib.h`        │
│   • `raylib/`: Vendored official Raylib 6.2.0 (`rglfw_macos.m` on macOS)  │
└───────────────────────────────────────────────────────────────────────────┘
```

### Repository Layout

```text
workspace.blood                 Workspace manifest (`raylib`, `examples`, `examples_3d`)
tools/
  raylib_api_6_2.json           Official Raylib 6.2.0 API descriptor
  gen_raylib.py                 Reproducible generator -> sys.blood, abi_check.c, sys_layout_test.blood
raylib/
  package.blood                 Vendored C/Obj-C build + macOS/Linux/Windows link config
  native/
    raylib/                     Vendored official Raylib 6.2.0 sources & LICENSE (zlib/libpng)
    shim.c                      Layer 0 TraceLog + Decision D4 copy/unload helpers (115 LOC)
    abi_check.c                 Generated 240 compile-time C99/C11 layout assertions
  src/
    sys.blood                   Generated raw `raylib.sys` FFI bindings (634 ops)
    math.blood                  Pure-Blood `raylib.math` (146/146 `raymath.h` + 21 helpers; VM-compatible)
    camera.blood                Pure-Blood `raylib.camera` (12/12 `rcamera.h`; VM-compatible)
    enums.blood                 Safe typed enums (17), `std.BitFlags` (2), 26 Color constants
    resources.blood             10 sealed `linear struct` handles + `DefaultFont`, `TextureRef`
    files.blood                 Decision D4 file-list, DEFLATE, Base64, CRC32 & Unicode helpers
    images.blood                Decision D4 animated-image, PNG/memory export, palette & pixel helpers
    core.blood                  `Raylib` & `Window` services/layers, 2D/3D/Image/Wave/File/Input ops
    draw2d.blood                Scoped `draw`/`mode_2d`/etc. closures + fluent `Draw2D` helpers
    draw3d.blood                Scoped `mode_3d` closure + fluent `Draw3D` 3D primitives & billboards
    audio.blood                 `Audio` service/layer, `SoundAlias` + pure-Blood `build_sine_wav`
  tests/
    sys_layout_test.blood       Generated layout checks, live FFI test, 634-op lowering coverage (11 tests)
    math_test.blood             Pure VM-compatible raymath/rcamera/enum/bitflag/WAV tests (11 tests)
    api_test.blood              Headless safe API, 3D collision & camera parity tests (12 tests)
examples/
  package.blood                 2D demo consumer package (`allow_ffi: true`, zero `ffi` block)
  src/main.blood                Interactive 2D + Procedural Audio demo (`blood run examples.main`)
examples_3d/
  package.blood                 3D demo consumer package (`allow_ffi: true`, zero `ffi` block)
  src/main.blood                Interactive 3D + Ray-Picking + Audio demo (`blood run examples_3d.main`)
```

### Regenerating `raylib.sys`

Whenever `tools/raylib_api_6_2.json` or `tools/gen_raylib.py` is updated:

```sh
python3 tools/gen_raylib.py
blood load . && blood check && blood lint && blood test
```

Running `gen_raylib.py` deterministically regenerates `raylib/src/sys.blood`, `raylib/native/abi_check.c`, and `raylib/tests/sys_layout_test.blood`. Any struct size, alignment, or field-offset drift against the vendored `raylib/native/raylib/raylib.h` immediately fails C compilation via `abi_check.c`.

---

## License

The Blood bindings, code generator, C shim, and examples in this repository are licensed under the **MIT License** (see [`LICENSE`](LICENSE)).

Vendored Raylib 6.2.0 sources under `raylib/native/raylib/` are copyright Ramon Santamaria (`@raysan5`) and contributors under the unmodified **zlib/libpng** license (see [`raylib/native/raylib/LICENSE`](raylib/native/raylib/LICENSE)); bundled GLFW is under the zlib/libpng license (see [`raylib/native/raylib/external/glfw/LICENSE.md`](raylib/native/raylib/external/glfw/LICENSE.md)).
