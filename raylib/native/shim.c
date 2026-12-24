// Layer 0 C shim for Blood <-> Raylib 6.2 bindings.
// Provides:
//   1. Non-variadic TraceLog wrapper and va_list->vsnprintf callback trampoline.
//   2. Decision D4 safe copy/read/alloc/unload helpers over raw uint64_t addresses so
//      external Blood packages never require std.Unsafe.
//   3. Typed shader uniform/location setters (avoiding raw const void *).
//   4. Bounds-checked Model, Material, Mesh, and ModelAnimation helpers.
//   5. Dangling-proof AutomationEventList heap handle, hash/random helpers, and
//      typed rlgl uniform setters.

#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "raylib/raylib.h"
#include "raylib/rlgl.h"

// Match Raylib 6.2 defaults (rlgl.h: RL_MAX_SHADER_LOCATIONS = 32, rmodels.c: MAX_MATERIAL_MAPS = 12)
#define RL_BLOOD_MAX_SHADER_LOCATIONS 32
#define RL_BLOOD_MAX_MATERIAL_MAPS    12

// Exported in vendored Raylib 6.2 rmodels.c:2309 (omitted from raylib.h)
extern void UpdateModelAnimationBones(Model model, ModelAnimation anim, float frame);

typedef void (*rl_blood_trace_log_fn)(int level, const char *msg);

static rl_blood_trace_log_fn g_rl_blood_log_cb = NULL;

static void rl_blood_trace_log_trampoline(int log_level, const char *text, va_list args) {
    rl_blood_trace_log_fn cb = g_rl_blood_log_cb;
    if (cb == NULL) return;

    char buf[4096];
    if (text != NULL) {
        int n = vsnprintf(buf, sizeof(buf), text, args);
        if (n < 0) buf[0] = '\0';
        else buf[sizeof(buf) - 1] = '\0';
    } else {
        buf[0] = '\0';
    }
    cb(log_level, buf);
}

void rl_blood_trace_log(int level, const char *msg) {
    TraceLog(level, "%s", msg != NULL ? msg : "");
}

void rl_blood_set_trace_log_cb(rl_blood_trace_log_fn cb) {
    g_rl_blood_log_cb = cb;
    if (cb != NULL) {
        SetTraceLogCallback(rl_blood_trace_log_trampoline);
    } else {
        SetTraceLogCallback(NULL);
    }
}

void rl_blood_copy_from_addr(uint64_t src_addr, uint8_t *dst, uint64_t byte_len) {
    if (src_addr == 0 || dst == NULL || byte_len == 0) return;
    memcpy(dst, (const void *)(uintptr_t)src_addr, (size_t)byte_len);
}

void rl_blood_copy_to_addr(uint64_t dst_addr, const uint8_t *src, uint64_t byte_len) {
    if (dst_addr == 0 || src == NULL || byte_len == 0) return;
    memcpy((void *)(uintptr_t)dst_addr, src, (size_t)byte_len);
}

uint64_t rl_blood_cstr_len(uint64_t cstr_addr) {
    if (cstr_addr == 0) return 0;
    return (uint64_t)strlen((const char *)(uintptr_t)cstr_addr);
}

uint64_t rl_blood_read_u64_at(uint64_t array_addr, uint64_t index) {
    if (array_addr == 0) return 0;
    const uint64_t *arr = (const uint64_t *)(uintptr_t)array_addr;
    return arr[index];
}

void rl_blood_free_raylib_mem(uint64_t ptr) {
    if (ptr == 0) return;
    MemFree((void *)(uintptr_t)ptr);
}

uint64_t rl_blood_mem_alloc_copy(const uint8_t *src, uint64_t len) {
    if (src == NULL || len == 0 || len > (uint64_t)UINT_MAX) return 0;
    void *dst = MemAlloc((unsigned int)len);
    if (dst == NULL) return 0;
    memcpy(dst, src, (size_t)len);
    return (uint64_t)(uintptr_t)dst;
}

uint64_t rl_blood_mem_alloc_cstr(const uint8_t *src, uint64_t len) {
    if (len >= (uint64_t)UINT_MAX || (len > 0 && src == NULL)) return 0;
    uint8_t *dst = (uint8_t *)MemAlloc((unsigned int)(len + 1));
    if (dst == NULL) return 0;
    if (len > 0) memcpy(dst, src, (size_t)len);
    dst[len] = '\0';
    return (uint64_t)(uintptr_t)dst;
}

void rl_blood_unload_file_data(uint64_t ptr) {
    if (ptr == 0) return;
    UnloadFileData((unsigned char *)(uintptr_t)ptr);
}

void rl_blood_unload_file_text(uint64_t ptr) {
    if (ptr == 0) return;
    UnloadFileText((char *)(uintptr_t)ptr);
}

void rl_blood_unload_image_colors(uint64_t ptr) {
    if (ptr == 0) return;
    UnloadImageColors((Color *)(uintptr_t)ptr);
}

void rl_blood_unload_image_palette(uint64_t ptr) {
    if (ptr == 0) return;
    UnloadImagePalette((Color *)(uintptr_t)ptr);
}

void rl_blood_unload_wave_samples(uint64_t ptr) {
    if (ptr == 0) return;
    UnloadWaveSamples((float *)(uintptr_t)ptr);
}

void rl_blood_unload_codepoints(uint64_t ptr) {
    if (ptr == 0) return;
    UnloadCodepoints((int *)(uintptr_t)ptr);
}

void rl_blood_unload_utf8(uint64_t ptr) {
    if (ptr == 0) return;
    UnloadUTF8((char *)(uintptr_t)ptr);
}

void rl_blood_unload_font_data(uint64_t ptr, int glyph_count) {
    if (ptr == 0) return;
    UnloadFontData((GlyphInfo *)(uintptr_t)ptr, glyph_count);
}

void rl_blood_unload_text_lines(uint64_t ptr, int line_count) {
    if (ptr == 0) return;
    UnloadTextLines((char **)(uintptr_t)ptr, line_count);
}

//----------------------------------------------------------------------------------
// Typed Shader Uniform & Location Helpers
//----------------------------------------------------------------------------------

int rl_blood_shader_get_loc(const Shader *shader, int loc_index) {
    if (shader == NULL || shader->locs == NULL) return -1;
    if (loc_index < 0 || loc_index >= RL_BLOOD_MAX_SHADER_LOCATIONS) return -1;
    return shader->locs[loc_index];
}

bool rl_blood_shader_set_loc(Shader *shader, int loc_index, int value) {
    if (shader == NULL || shader->locs == NULL) return false;
    if (loc_index < 0 || loc_index >= RL_BLOOD_MAX_SHADER_LOCATIONS) return false;
    shader->locs[loc_index] = value;
    return true;
}

void rl_blood_set_shader_f32(Shader shader, int loc_index, float value) {
    if (shader.id == 0 || loc_index < 0) return;
    SetShaderValue(shader, loc_index, &value, SHADER_UNIFORM_FLOAT);
}

void rl_blood_set_shader_vec2(Shader shader, int loc_index, Vector2 value) {
    if (shader.id == 0 || loc_index < 0) return;
    SetShaderValue(shader, loc_index, &value, SHADER_UNIFORM_VEC2);
}

void rl_blood_set_shader_vec3(Shader shader, int loc_index, Vector3 value) {
    if (shader.id == 0 || loc_index < 0) return;
    SetShaderValue(shader, loc_index, &value, SHADER_UNIFORM_VEC3);
}

void rl_blood_set_shader_vec4(Shader shader, int loc_index, Vector4 value) {
    if (shader.id == 0 || loc_index < 0) return;
    SetShaderValue(shader, loc_index, &value, SHADER_UNIFORM_VEC4);
}

void rl_blood_set_shader_i32(Shader shader, int loc_index, int value) {
    if (shader.id == 0 || loc_index < 0) return;
    SetShaderValue(shader, loc_index, &value, SHADER_UNIFORM_INT);
}

void rl_blood_set_shader_u32(Shader shader, int loc_index, unsigned int value) {
    if (shader.id == 0 || loc_index < 0) return;
    SetShaderValue(shader, loc_index, &value, SHADER_UNIFORM_UINT);
}

void rl_blood_set_shader_ivec2(Shader shader, int loc_index, int x, int y) {
    if (shader.id == 0 || loc_index < 0) return;
    int v[2] = { x, y };
    SetShaderValue(shader, loc_index, v, SHADER_UNIFORM_IVEC2);
}

void rl_blood_set_shader_ivec3(Shader shader, int loc_index, int x, int y, int z) {
    if (shader.id == 0 || loc_index < 0) return;
    int v[3] = { x, y, z };
    SetShaderValue(shader, loc_index, v, SHADER_UNIFORM_IVEC3);
}

void rl_blood_set_shader_ivec4(Shader shader, int loc_index, int x, int y, int z, int w) {
    if (shader.id == 0 || loc_index < 0) return;
    int v[4] = { x, y, z, w };
    SetShaderValue(shader, loc_index, v, SHADER_UNIFORM_IVEC4);
}

void rl_blood_set_shader_uivec2(Shader shader, int loc_index, unsigned int x, unsigned int y) {
    if (shader.id == 0 || loc_index < 0) return;
    unsigned int v[2] = { x, y };
    SetShaderValue(shader, loc_index, v, SHADER_UNIFORM_UIVEC2);
}

void rl_blood_set_shader_uivec3(Shader shader, int loc_index, unsigned int x, unsigned int y, unsigned int z) {
    if (shader.id == 0 || loc_index < 0) return;
    unsigned int v[3] = { x, y, z };
    SetShaderValue(shader, loc_index, v, SHADER_UNIFORM_UIVEC3);
}

void rl_blood_set_shader_uivec4(Shader shader, int loc_index, unsigned int x, unsigned int y, unsigned int z, unsigned int w) {
    if (shader.id == 0 || loc_index < 0) return;
    unsigned int v[4] = { x, y, z, w };
    SetShaderValue(shader, loc_index, v, SHADER_UNIFORM_UIVEC4);
}

void rl_blood_set_shader_f32_v(Shader shader, int loc_index, const float *values, int count) {
    if (shader.id == 0 || loc_index < 0 || values == NULL || count <= 0) return;
    SetShaderValueV(shader, loc_index, values, SHADER_UNIFORM_FLOAT, count);
}

void rl_blood_set_shader_vec2_v(Shader shader, int loc_index, const Vector2 *values, int count) {
    if (shader.id == 0 || loc_index < 0 || values == NULL || count <= 0) return;
    SetShaderValueV(shader, loc_index, values, SHADER_UNIFORM_VEC2, count);
}

void rl_blood_set_shader_vec3_v(Shader shader, int loc_index, const Vector3 *values, int count) {
    if (shader.id == 0 || loc_index < 0 || values == NULL || count <= 0) return;
    SetShaderValueV(shader, loc_index, values, SHADER_UNIFORM_VEC3, count);
}

void rl_blood_set_shader_vec4_v(Shader shader, int loc_index, const Vector4 *values, int count) {
    if (shader.id == 0 || loc_index < 0 || values == NULL || count <= 0) return;
    SetShaderValueV(shader, loc_index, values, SHADER_UNIFORM_VEC4, count);
}

void rl_blood_set_shader_i32_v(Shader shader, int loc_index, const int *values, int count) {
    if (shader.id == 0 || loc_index < 0 || values == NULL || count <= 0) return;
    SetShaderValueV(shader, loc_index, values, SHADER_UNIFORM_INT, count);
}

void rl_blood_set_shader_u32_v(Shader shader, int loc_index, const unsigned int *values, int count) {
    if (shader.id == 0 || loc_index < 0 || values == NULL || count <= 0) return;
    SetShaderValueV(shader, loc_index, values, SHADER_UNIFORM_UINT, count);
}

//----------------------------------------------------------------------------------
// Bounds-Checked Model, Material, Mesh & ModelAnimation Helpers
//----------------------------------------------------------------------------------

bool rl_blood_material_set_shader(Material *material, Shader shader) {
    if (material == NULL) return false;
    material->shader = shader;
    return true;
}

bool rl_blood_material_set_texture(Material *material, int map_type, Texture2D texture) {
    if (material == NULL || material->maps == NULL) return false;
    if (map_type < 0 || map_type >= RL_BLOOD_MAX_MATERIAL_MAPS) return false;
    SetMaterialTexture(material, map_type, texture);
    return true;
}

bool rl_blood_material_set_color(Material *material, int map_type, Color color) {
    if (material == NULL || material->maps == NULL) return false;
    if (map_type < 0 || map_type >= RL_BLOOD_MAX_MATERIAL_MAPS) return false;
    material->maps[map_type].color = color;
    return true;
}

bool rl_blood_material_set_value(Material *material, int map_type, float value) {
    if (material == NULL || material->maps == NULL) return false;
    if (map_type < 0 || map_type >= RL_BLOOD_MAX_MATERIAL_MAPS) return false;
    material->maps[map_type].value = value;
    return true;
}

bool rl_blood_model_set_material_texture(Model *model, int material_index, int map_type, Texture2D texture) {
    if (model == NULL || model->materials == NULL) return false;
    if (material_index < 0 || material_index >= model->materialCount) return false;
    return rl_blood_material_set_texture(&model->materials[material_index], map_type, texture);
}

bool rl_blood_model_set_material_color(Model *model, int material_index, int map_type, Color color) {
    if (model == NULL || model->materials == NULL) return false;
    if (material_index < 0 || material_index >= model->materialCount) return false;
    return rl_blood_material_set_color(&model->materials[material_index], map_type, color);
}

bool rl_blood_model_set_material_value(Model *model, int material_index, int map_type, float value) {
    if (model == NULL || model->materials == NULL) return false;
    if (material_index < 0 || material_index >= model->materialCount) return false;
    return rl_blood_material_set_value(&model->materials[material_index], map_type, value);
}

bool rl_blood_model_set_material_shader(Model *model, int material_index, Shader shader) {
    if (model == NULL || model->materials == NULL) return false;
    if (material_index < 0 || material_index >= model->materialCount) return false;
    return rl_blood_material_set_shader(&model->materials[material_index], shader);
}

bool rl_blood_model_get_mesh(const Model *model, int mesh_index, Mesh *out_mesh) {
    if (model == NULL || model->meshes == NULL || out_mesh == NULL) return false;
    if (mesh_index < 0 || mesh_index >= model->meshCount) return false;
    *out_mesh = model->meshes[mesh_index];
    return true;
}

bool rl_blood_material_list_get(uint64_t mats_ptr, int index, int count, Material *out_mat) {
    if (mats_ptr == 0 || out_mat == NULL || index < 0 || index >= count) return false;
    const Material *mats = (const Material *)(uintptr_t)mats_ptr;
    *out_mat = mats[index];
    return true;
}

void rl_blood_unload_material_list(uint64_t mats_ptr, int count) {
    if (mats_ptr == 0) return;
    Material *mats = (Material *)(uintptr_t)mats_ptr;
    for (int i = 0; i < count; i++) {
        UnloadMaterial(mats[i]);
    }
    MemFree(mats);
}

bool rl_blood_model_anim_get(uint64_t anims_ptr, int index, int count, ModelAnimation *out_anim) {
    if (anims_ptr == 0 || out_anim == NULL || index < 0 || index >= count) return false;
    const ModelAnimation *anims = (const ModelAnimation *)(uintptr_t)anims_ptr;
    *out_anim = anims[index];
    return true;
}

void rl_blood_unload_model_animations(uint64_t anims_ptr, int count) {
    if (anims_ptr == 0) return;
    UnloadModelAnimations((ModelAnimation *)(uintptr_t)anims_ptr, count > 0 ? count : 0);
}

static bool rl_blood_anim_frame_ok(float frame) {
    return (frame >= 0.0f) && (frame < 1000000000.0f);
}

static bool rl_blood_anim_ready(const Model *model, const ModelAnimation *anim, float frame) {
    if (model == NULL || anim == NULL) return false;
    if (!rl_blood_anim_frame_ok(frame)) return false;
    if (model->boneMatrices == NULL || model->currentPose == NULL) return false;
    if (model->skeleton.bones == NULL || model->skeleton.bindPose == NULL) return false;
    if (anim->keyframeCount <= 0 || anim->keyframePoses == NULL) return false;
    if (model->skeleton.boneCount != anim->boneCount) return false;
    int cf = (int)frame % anim->keyframeCount;
    int nf = (cf + 1) % anim->keyframeCount;
    if (anim->keyframePoses[cf] == NULL || anim->keyframePoses[nf] == NULL) return false;
    return true;
}

bool rl_blood_is_model_animation_valid_at(const Model *model, uint64_t anims_ptr, int anim_index, int anim_count) {
    if (model == NULL || anims_ptr == 0 || anim_index < 0 || anim_index >= anim_count) return false;
    const ModelAnimation *anims = (const ModelAnimation *)(uintptr_t)anims_ptr;
    return IsModelAnimationValid(*model, anims[anim_index]);
}

bool rl_blood_update_model_animation_at(const Model *model, uint64_t anims_ptr, int anim_index, int anim_count, float frame) {
    if (model == NULL || anims_ptr == 0 || anim_index < 0 || anim_index >= anim_count) return false;
    const ModelAnimation *anims = (const ModelAnimation *)(uintptr_t)anims_ptr;
    const ModelAnimation *anim = &anims[anim_index];
    if (!rl_blood_anim_ready(model, anim, frame)) return false;
    UpdateModelAnimation(*model, *anim, frame);
    return true;
}

bool rl_blood_update_model_animation_bones_at(const Model *model, uint64_t anims_ptr, int anim_index, int anim_count, float frame) {
    if (model == NULL || anims_ptr == 0 || anim_index < 0 || anim_index >= anim_count) return false;
    const ModelAnimation *anims = (const ModelAnimation *)(uintptr_t)anims_ptr;
    const ModelAnimation *anim = &anims[anim_index];
    if (!rl_blood_anim_ready(model, anim, frame)) return false;
    UpdateModelAnimationBones(*model, *anim, frame);
    return true;
}

bool rl_blood_update_model_animation_ex_at(const Model *model, uint64_t anims_ptr, int anim_a_index, float frame_a, int anim_b_index, float frame_b, int anim_count, float blend) {
    if (model == NULL || anims_ptr == 0) return false;
    if (anim_a_index < 0 || anim_a_index >= anim_count) return false;
    if (anim_b_index < 0 || anim_b_index >= anim_count) return false;
    if (!(blend >= 0.0f && blend <= 1.0f)) return false;
    const ModelAnimation *anims = (const ModelAnimation *)(uintptr_t)anims_ptr;
    const ModelAnimation *anim_a = &anims[anim_a_index];
    const ModelAnimation *anim_b = &anims[anim_b_index];
    if (!rl_blood_anim_ready(model, anim_a, frame_a) || !rl_blood_anim_ready(model, anim_b, frame_b)) return false;
    UpdateModelAnimationEx(*model, *anim_a, frame_a, *anim_b, frame_b, blend);
    return true;
}

//----------------------------------------------------------------------------------
// Dangling-Proof AutomationEventList Handle
//----------------------------------------------------------------------------------

static AutomationEventList *g_rl_blood_active_automation_list = NULL;

uint64_t rl_blood_automation_list_load(const char *file_name) {
    AutomationEventList *ptr = (AutomationEventList *)MemAlloc((unsigned int)sizeof(AutomationEventList));
    if (ptr == NULL) return 0;
    *ptr = LoadAutomationEventList(file_name);
    if (ptr->events == NULL) {
        MemFree(ptr);
        return 0;
    }
    return (uint64_t)(uintptr_t)ptr;
}

void rl_blood_automation_list_unload(uint64_t handle) {
    if (handle == 0) return;
    AutomationEventList *ptr = (AutomationEventList *)(uintptr_t)handle;
    if (g_rl_blood_active_automation_list == ptr) {
        StopAutomationEventRecording();
        SetAutomationEventList(NULL);
        g_rl_blood_active_automation_list = NULL;
    }
    UnloadAutomationEventList(*ptr);
    MemFree(ptr);
}

bool rl_blood_automation_list_export(uint64_t handle, const char *file_name) {
    if (handle == 0 || file_name == NULL || file_name[0] == '\0') return false;
    const AutomationEventList *ptr = (const AutomationEventList *)(uintptr_t)handle;
    if (ptr->events == NULL) return false;
    return ExportAutomationEventList(*ptr, file_name);
}

void rl_blood_automation_list_set_active(uint64_t handle) {
    AutomationEventList *ptr = (handle != 0) ? (AutomationEventList *)(uintptr_t)handle : NULL;
    if (ptr == NULL) {
        StopAutomationEventRecording();
    }
    g_rl_blood_active_automation_list = ptr;
    SetAutomationEventList(ptr);
}

bool rl_blood_automation_start_recording(void) {
    if (g_rl_blood_active_automation_list == NULL || g_rl_blood_active_automation_list->events == NULL) {
        return false;
    }
    StartAutomationEventRecording();
    return true;
}

uint32_t rl_blood_automation_list_count(uint64_t handle) {
    if (handle == 0) return 0;
    const AutomationEventList *ptr = (const AutomationEventList *)(uintptr_t)handle;
    return ptr->count;
}

uint32_t rl_blood_automation_list_capacity(uint64_t handle) {
    if (handle == 0) return 0;
    const AutomationEventList *ptr = (const AutomationEventList *)(uintptr_t)handle;
    return ptr->capacity;
}

bool rl_blood_automation_list_get(uint64_t handle, uint32_t index, AutomationEvent *out_event) {
    if (handle == 0 || out_event == NULL) return false;
    const AutomationEventList *ptr = (const AutomationEventList *)(uintptr_t)handle;
    if (ptr->events == NULL || index >= ptr->count) return false;
    *out_event = ptr->events[index];
    return true;
}

//----------------------------------------------------------------------------------
// Decision D4 Core Random Sequence & Hash Helpers
//----------------------------------------------------------------------------------

void rl_blood_unload_random_sequence(uint64_t ptr) {
    if (ptr == 0) return;
    UnloadRandomSequence((int *)(uintptr_t)ptr);
}

bool rl_blood_compute_md5(const uint8_t *data, int data_size, uint32_t *out_words) {
    static const unsigned char empty_byte[1] = { 0 };
    if (out_words == NULL || data_size < 0 || data_size > 0x1FFFFFFF) return false;
    if (data_size > 0 && data == NULL) return false;
    const unsigned char *src = (data_size == 0) ? empty_byte : (const unsigned char *)data;
    unsigned int *res = ComputeMD5(src, data_size);
    if (res == NULL) return false;
    memcpy(out_words, res, 4 * sizeof(uint32_t));
    return true;
}

bool rl_blood_compute_sha1(const uint8_t *data, int data_size, uint32_t *out_words) {
    static const unsigned char empty_byte[1] = { 0 };
    if (out_words == NULL || data_size < 0 || data_size > 0x1FFFFFFF) return false;
    if (data_size > 0 && data == NULL) return false;
    const unsigned char *src = (data_size == 0) ? empty_byte : (const unsigned char *)data;
    unsigned int *res = ComputeSHA1(src, data_size);
    if (res == NULL) return false;
    memcpy(out_words, res, 5 * sizeof(uint32_t));
    return true;
}

bool rl_blood_compute_sha256(const uint8_t *data, int data_size, uint32_t *out_words) {
    static const unsigned char empty_byte[1] = { 0 };
    if (out_words == NULL || data_size < 0 || data_size > 0x7FFFFF00) return false;
    if (data_size > 0 && data == NULL) return false;
    const unsigned char *src = (data_size == 0) ? empty_byte : (const unsigned char *)data;
    unsigned int *res = ComputeSHA256(src, data_size);
    if (res == NULL) return false;
    memcpy(out_words, res, 8 * sizeof(uint32_t));
    return true;
}

//----------------------------------------------------------------------------------
// Typed rlgl Uniform Setters
//----------------------------------------------------------------------------------

void rl_blood_rlgl_set_uniform_f32(int loc_index, float value) {
    if (loc_index < 0) return;
    rlSetUniform(loc_index, &value, RL_SHADER_UNIFORM_FLOAT, 1);
}

void rl_blood_rlgl_set_uniform_vec2(int loc_index, Vector2 value) {
    if (loc_index < 0) return;
    rlSetUniform(loc_index, &value, RL_SHADER_UNIFORM_VEC2, 1);
}

void rl_blood_rlgl_set_uniform_vec3(int loc_index, Vector3 value) {
    if (loc_index < 0) return;
    rlSetUniform(loc_index, &value, RL_SHADER_UNIFORM_VEC3, 1);
}

void rl_blood_rlgl_set_uniform_vec4(int loc_index, Vector4 value) {
    if (loc_index < 0) return;
    rlSetUniform(loc_index, &value, RL_SHADER_UNIFORM_VEC4, 1);
}

void rl_blood_rlgl_set_uniform_i32(int loc_index, int value) {
    if (loc_index < 0) return;
    rlSetUniform(loc_index, &value, RL_SHADER_UNIFORM_INT, 1);
}

void rl_blood_rlgl_set_uniform_u32(int loc_index, unsigned int value) {
    if (loc_index < 0) return;
    rlSetUniform(loc_index, &value, RL_SHADER_UNIFORM_UINT, 1);
}

//----------------------------------------------------------------------------------
// Dangling-Proof rlRenderBatch Handle
//----------------------------------------------------------------------------------

static rlRenderBatch *g_rl_blood_active_render_batch = NULL;

uint64_t rl_blood_render_batch_load(int num_buffers, int buffer_elements) {
    if (num_buffers <= 0 || buffer_elements <= 0) return 0;
    if ((uint64_t)num_buffers * (uint64_t)buffer_elements > 2000000ULL) return 0;
    rlRenderBatch *ptr = (rlRenderBatch *)MemAlloc((unsigned int)sizeof(rlRenderBatch));
    if (ptr == NULL) return 0;
    *ptr = rlLoadRenderBatch(num_buffers, buffer_elements);
    if (ptr->bufferCount <= 0 || ptr->vertexBuffer == NULL || ptr->draws == NULL) {
        MemFree(ptr);
        return 0;
    }
    return (uint64_t)(uintptr_t)ptr;
}

void rl_blood_render_batch_unload(uint64_t handle) {
    if (handle == 0) return;
    rlRenderBatch *ptr = (rlRenderBatch *)(uintptr_t)handle;
    if (g_rl_blood_active_render_batch == ptr) {
        rlSetRenderBatchActive(NULL);
        g_rl_blood_active_render_batch = NULL;
    }
    rlUnloadRenderBatch(*ptr);
    MemFree(ptr);
}

void rl_blood_render_batch_draw(uint64_t handle) {
    if (handle == 0) return;
    rlDrawRenderBatch((rlRenderBatch *)(uintptr_t)handle);
}

void rl_blood_render_batch_set_active(uint64_t handle) {
    if (handle == 0) {
        g_rl_blood_active_render_batch = NULL;
        rlSetRenderBatchActive(NULL);
        return;
    }
    rlRenderBatch *ptr = (rlRenderBatch *)(uintptr_t)handle;
    g_rl_blood_active_render_batch = ptr;
    rlSetRenderBatchActive(ptr);
}

int rl_blood_render_batch_buffer_count(uint64_t handle) {
    if (handle == 0) return 0;
    return ((const rlRenderBatch *)(uintptr_t)handle)->bufferCount;
}

int rl_blood_render_batch_current_buffer(uint64_t handle) {
    if (handle == 0) return 0;
    return ((const rlRenderBatch *)(uintptr_t)handle)->currentBuffer;
}

int rl_blood_render_batch_draw_counter(uint64_t handle) {
    if (handle == 0) return 0;
    return ((const rlRenderBatch *)(uintptr_t)handle)->drawCounter;
}

float rl_blood_render_batch_current_depth(uint64_t handle) {
    if (handle == 0) return 0.0f;
    return ((const rlRenderBatch *)(uintptr_t)handle)->currentDepth;
}
