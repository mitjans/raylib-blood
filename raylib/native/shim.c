// Layer 0 C shim for Blood <-> Raylib 6.2 bindings.
// Provides:
//   1. Non-variadic TraceLog wrapper and va_list->vsnprintf callback trampoline.
//   2. Decision D4 safe copy/read/unload helpers over raw uint64_t addresses so
//      external Blood packages never require std.Unsafe.

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "raylib/raylib.h"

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
