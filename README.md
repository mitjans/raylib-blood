# raylib-blood

Idiomatic, memory-safe **Raylib 6.2.0** bindings for the [Blood](https://blood-lang.org/) programming language (`v0.0.19`).

- **Zero setup / vendored Raylib 6.2.0:** Official `raysan5/raylib` v6.2.0 C/Objective-C sources are vendored directly inside `raylib/native/raylib/` (zero symlinks) and compiled automatically by `blood` via `raylib/package.blood`. Downstream packages require **no** `libraylib` install, **no** `pkg-config`, and **no** `ffi` block of their own.
- **100% raw API + 240 C ABI compile-time guards:** `raylib.sys` auto-generates bindings for all **619 / 619** Raylib 6.2 functions, **35 / 35** `@repr(C)` structs, **21 / 21** enums, and **26 / 26** color constants from official `tools/raylib_api_6_2.json`, verified by **240** compile-time C99/C11 `sizeof` / `alignof` / `offsetof` static assertions (`abi_check.c`) plus Blood `size_of` / `align_of` tests.
- **Zero `std.Unsafe` (Decision D4 compliant):** External packages cannot use `std.Unsafe` in Blood `v0.0.19`; all C buffer copies, string length checks, and Raylib-allocator frees route through a minimal 115-LOC `raylib/native/shim.c`.
- **Compile-time leak & double-free prevention:** GPU, CPU, and audio resources (`Image`, `Texture2D`, `RenderTexture2D`, `Font`, `Wave`, `Sound`, `Music`, `AudioStream`) are sealed `pub linear struct` handles — forgetting to unload a handle fails `blood check` with `linear_not_consumed`.
- **Capability layers & scoped drawing:** Window and audio lifetimes use stateful capability layers (`Window.Live`, `Audio.Live`) with automatic `defer` teardown, and `Begin*` / `End*` pairs use zero-allocation scoped brace closures (`raylib.draw`, `mode_2d`, `texture_mode`, `scissor_mode`, `blend_mode`).
- **Pure-Blood math & procedural audio:** `raylib.math` and `raylib.build_sine_wav` require zero FFI and run under `blood test --engine vm`.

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

# 2. Run pure Blood tests on the VM (zero FFI)
blood test raylib/tests/math_test.blood --engine vm

# 3. Run the full native test suite (ABI layouts, all 634 FFI ops, live headless Raylib 6.2)
blood test
blood test --release

# 4. Build and run the interactive 2D + Procedural Audio demo
blood run examples.main
# Or build an optimized standalone executable:
blood build examples.main -o raylib_demo && ./raylib_demo
```

The included demo (`examples/src/main.blood`) features WASD/Arrow movement, bouncing gradient orbs with vector reflection, a tiled procedural `Texture2D`, smooth `Camera2D` tracking + zoom (`Wheel` / `Q` / `E` / `R`), and procedural bounce/chime audio synthesized in pure Blood (`build_sine_wav` -> `Wave` -> `Sound`) with zero external asset files.

---

## Porting Status Tracker (Raylib 6.2.0)

Every count below is programmatically verified against the vendored official Raylib 6.2.0 headers (`raylib/native/raylib/{raylib,raymath,rlgl,rcamera}.h`), `tools/raylib_api_6_2.json`, `raylib/src/sys.blood`, `raylib/src/math.blood`, and `raylib/src/{enums,resources,core,draw2d,audio}.blood`.

### High-Level Module Coverage

| Module / Header | Raw FFI (`raylib.sys`) | Safe Idiomatic API (`raylib` / `raylib.math`) | Summary: Done vs. Missing |
|---|---:|---:|---|
| **Core** *(Window / Input / Timing / Files / Misc)* | **180 / 180** (100%) | **110 / 180** (61.1%) | **Done:** Window lifecycle & `Window.Live`, display/DPI/clipboard, cursor, timing, RNG, logging, keyboard/mouse/gamepad input, 2D camera transforms, `load_file_data`/`text` & `save_file_data`/`text`. **Missing:** directory/dropped files (`FilePathList`), file ops (`FileCopy`/`Move`/`Rename`), compression/base64/hashes, touch input, gamepad vibration/mappings, custom callbacks, multi-icon/event-wait/custom frame control. |
| **Shapes (2D)** | **75 / 75** (100%) | **44 / 75** (58.7%) | **Done:** Pixels, lines/bezier/strip, circles/sectors/rings/ellipses/gradients, rectangles/pro/rounded, triangles/gradient, polygons, core 2D collisions (`Recs`, `Circles`, `CircleRec`, `Point*`, `Lines`, `GetCollisionRec`). **Missing:** 2D splines (`DrawSpline*`, `GetSplinePoint*` — 15 fns), dashed lines, triangle fans/strips, `*LinesEx` variants, `SetShapesTexture`, polygon/line collision helpers. |
| **Textures & Images** | **125 / 125** (100%) | **60 / 125** (48.0%) | **Done:** `Image`/`Texture2D`/`RenderTexture2D` linear handles, load/gen/copy/crop/resize/flip/rotate/color-adjust, core `ImageDraw*` (incl. 6.2 `image_draw_circle_gradient`), `image_load_colors`, GPU upload/update/mipmaps/filter/wrap, all 6 `DrawTexture*`. **Missing:** Image anim/raw/export/noise/blur/convolution/dither/palette, remaining `ImageDraw*` variants, cubemaps, `LoadRenderTextureEx`, C color/pixel helpers *(5 color ops already exist in pure Blood `raylib.math`)*. |
| **Text & Fonts** | **59 / 59** (100%) | **12 / 59** (20.3%) | **Done:** `Font` linear handle + borrowed `DefaultFont`, `load_font`/`ex`/`from_memory`, `draw_fps`/`text`/`text_ex`/`text_pro` (+ `*_cstr` fast paths), `measure_text`/`ex`. **Missing:** `LoadFontFromImage`/`Data`/`GenImageFontAtlas`/`ExportFontAsCode`, glyph/codepoint draw & metrics (`SetTextLineSpacing`, `GetGlyph*`, `DrawTextCodepoint*`). *(24 legacy C `Text*` string functions are intentionally superseded by Blood `std.text` + string interpolation.)* |
| **Audio** *(Wave / Sound / Music / Stream)* | **66 / 66** (100%) | **56 / 66** (84.8%) | **Done:** `Audio.Live` device layer, `Wave`/`Sound`/`Music`/`AudioStream` linear handles, load/from-memory, wave edit + `load_wave_samples`, full playback/volume/pitch/pan/seek/stream update, plus pure-Blood `build_sine_wav`. **Missing:** `LoadSoundAlias`/`UnloadSoundAlias`, `UpdateSound`, `ExportWave*`, safe wrappers for the 5 `AudioCallback` processor hooks. |
| **Models & 3D** *(incl. 3D camera & rays)* | **82 / 82** (100%) | **0 / 82** (0.0%) | **Done:** All 3D/model structs & raw FFI ops generated and ABI-verified. **Missing:** `mode_3d` guard, `UpdateCamera`/`Pro`, screen-to-world rays, 3D primitives (`DrawCube`/`Sphere`/`Grid`/etc.), `Mesh`/`Model`/`Material`/`ModelAnimation` linear handles, `GenMesh*`, 3D ray/box/sphere collisions. |
| **Shaders** | **12 / 12** (100%) | **0 / 12** (0.0%) | **Done:** Raw FFI ops & `Shader` struct ABI-verified. **Missing:** `Shader` linear handle, `shader_mode` guard, `load_shader`/`from_memory`, typed uniform setters (`set_shader_f32`/`vec2`/`vec3`/`vec4`/`i32`/`mat4`/`texture`) replacing raw `const void *`. |
| **VR / Automation / Gestures** | **20 / 20** (100%) | **3 / 20** (15.0%) | **Done:** `set_gestures_enabled`, `is_gesture_detected`, `get_gesture_detected` (+ `std.Flags32<Gesture>`). **Missing:** Gesture drag/pinch/hold vectors (5 fns), `AutomationEventList` recording/playback (8 fns), `VrStereoConfig` + `vr_stereo_mode` (4 fns). |
| **Subtotal: `raylib.h` (6.2.0)** | **619 / 619** (100%)¹ | **285 / 619** (46.0%) | Full raw coverage + complete 2D & Audio MVP safe wrapper. |
| **`raymath.h` (v2.0)** *(pure Blood)* | *N/A* ² | **42 / 146** (28.8%)³ | **Done:** `6/6` scalar, `31/31` `Vector2`, `5/24` `Matrix` (+ `21` extra pure-Blood constructors / `Rectangle` / `Color` / angle helpers = **63** public fns). **Missing:** `Vector3` (`39`), `Vector4` (`22`), `Quaternion` (`24`), remaining `Matrix` (`19`: 3D rotations, look-at, perspective/ortho, invert, determinant, decompose). |
| **`rlgl.h` (v6.0)** *(low-level GL)* | **0 / 163** (0.0%) | **0 / 163** (0.0%) | Symbols already compiled into vendored `rcore.c`; bindings pending (requires `rlVertexBuffer` `#if` parser override). |
| **`rcamera.h`** *(camera helpers)* | **0 / 12** (0.0%) | **0 / 12** (0.0%) | Symbols already compiled into vendored `rcore.c`; planned as ~150-LOC pure-Blood module over 3D `raylib.math`. |

> ¹ `raylib.sys.Raw` exposes **634** ops total: `617` direct Raylib 6.2 C symbols + `2` safe `shim.c` wrappers (`rl_blood_trace_log` for variadic `TraceLog`, `rl_blood_set_trace_log_cb` for `va_list` `SetTraceLogCallback`) + `14` Decision D4 memory/unload helpers (`rl_blood_copy_*`, `rl_blood_cstr_len`, `rl_blood_read_u64_at`, `rl_blood_free_raylib_mem`, `rl_blood_unload_*`) + `1` fixed-arity `text_format_i32`.
> ² `raymath.h` is intentionally ported to pure Blood rather than bound over FFI for zero call overhead, full LLVM inlining, and VM testability (`--engine vm`).
> ³ `42 / 146` direct `raymath.h` counterparts plus `21` idiomatic Blood helpers (`63` total functions in `raylib.math`).

### Types, Resources, Enums, Callbacks & Scoped Guards

| Category | Raw (`raylib.sys`) | Safe (`raylib`) | Implemented | Remaining |
|---|---:|---:|---|---|
| **`@repr(C)` Structs** | **35 / 35** | *reused / wrapped* | All 35 structs (`167` fields, Option 1 `u64` ptrs, `240` C static asserts) | — |
| **Color Constants** | **26 / 26** | **26 / 26** | `LIGHTGRAY` .. `RAYWHITE` | — |
| **Enums** | **21 / 21** (`305` consts) | **13 / 21** | `Key`, `MouseButton`, `MouseCursor`, `GamepadButton`, `GamepadAxis`, `PixelFormat`, `TextureFilter`, `TextureWrap`, `BlendMode`, `LogLevel`, `NPatchLayout`, `ConfigFlag`, `Gesture` | `MaterialMapIndex`, `ShaderLocationIndex`, `ShaderUniformDataType`, `ShaderAttributeDataType`, `CubemapLayout`, `FontType`, `CameraMode`, `CameraProjection` (8) |
| **Bitflags (`std.Flags32`)** | **2 / 2** (`u32` consts) | **2 / 2** | `ConfigFlag`, `Gesture` (manual `impl std.BitFlags` for sparse masks) | — |
| **Linear Handles (`linear struct`)** | — | **8 / 15** | `Image`, `Texture2D`, `RenderTexture2D`, `Font`, `Wave`, `Sound`, `Music`, `AudioStream` *(+ borrowed `DefaultFont`)* | `Shader`, `Mesh`, `Model`, `Material`, `ModelAnimations`, `SoundAlias`, `VrStereoConfig` (7) |
| **Scoped `Begin*`/`End*` Guards** | **8 / 8** | **5 / 8** | `draw`, `mode_2d`, `texture_mode`, `scissor_mode`, `blend_mode` | `mode_3d`, `shader_mode`, `vr_stereo_mode` (3) |
| **Callbacks** | **6 / 6** | **0 / 6** | All 6 reachable on `Raw` (`TraceLogCallback` via `shim.c` `vsnprintf` trampoline) | Safe ergonomics for `TraceLogCallback`, `AudioCallback`, and `Load`/`SaveFile*Callback` (6) |

<details>
<summary><strong>Detailed Checklist of Missing Safe API Items by Module (click to expand)</strong></summary>

- **Core (70 missing in safe `raylib`):**
  - [ ] Window / Display extras (11): `SetWindowIcons`, `SetWindowMonitor`, `GetWindowHandle`, `GetMonitorPosition`, `GetMonitorPhysicalWidth`, `GetMonitorPhysicalHeight`, `GetClipboardImage`, `EnableEventWaiting`, `DisableEventWaiting`, `SwapScreenBuffer`, `PollInputEvents`
  - [ ] Random / URL / Memory / Export (7): `LoadRandomSequence`/`UnloadRandomSequence`, `OpenURL`, `ExportDataAsCode`, `MemAlloc`/`MemRealloc`/`MemFree` *(low-level; mostly unnecessary in safe Blood)*
  - [ ] Custom Callbacks (5): `SetTraceLogCallback`, `SetLoadFileDataCallback`, `SetSaveFileDataCallback`, `SetLoadFileTextCallback`, `SetSaveFileTextCallback`
  - [ ] Directory & File System Utilities (31): `LoadDirectoryFiles`/`Ex`/`UnloadDirectoryFiles`, `IsFileDropped`/`LoadDroppedFiles`/`UnloadDroppedFiles`, `GetDirectoryFileCount`/`Ex`, `FileRename`/`Remove`/`Copy`/`Move`/`TextReplace`/`TextFindIndex`, `IsFileExtension`/`Hidden`, `GetFileLength`/`ModTime`/`Extension`/`Name`/`NameWithoutExt`, `GetDirectoryPath`/`PrevDirectoryPath`/`WorkingDirectory`/`ApplicationDirectory`, `MakeDirectory`/`ChangeDirectory`, `IsPathFile`/`Directory`/`Absolute`, `IsFileNameValid`
  - [ ] Compression / Encoding / Hashes (8): `CompressData`, `DecompressData`, `EncodeDataBase64`, `DecodeDataBase64`, `ComputeCRC32`, `ComputeMD5`, `ComputeSHA1`, `ComputeSHA256` *(note: Blood `std.crypto`/`std.hash`/`std.enc` already cover most natively)*
  - [ ] Input extras (8): `GetKeyName`, `SetGamepadMappings`, `SetGamepadVibration`, `GetTouchX`, `GetTouchY`, `GetTouchPosition`, `GetTouchPointId`, `GetTouchPointCount`
- **Shapes 2D (31 missing):**
  - [ ] Shapes texture (3): `SetShapesTexture`, `GetShapesTexture`, `GetShapesTextureRectangle`
  - [ ] Additional 2D primitives (10): `DrawLineDashed`, `DrawTriangleLinesEx`, `DrawTriangleFan`, `DrawTriangleStrip`, `DrawCircleSectorLines`/`Ex`, `DrawEllipseV`, `DrawEllipseLinesV`/`Ex`, `DrawRingLinesEx`
  - [ ] 2D Splines (15): `DrawSpline{Linear,Basis,CatmullRom,BezierQuadratic,BezierCubic}`, `DrawSplineSegment*`, `GetSplinePoint*`
  - [ ] Extra 2D Collisions (3): `CheckCollisionCircleLine`, `CheckCollisionPointLine`, `CheckCollisionPointPoly`
- **Textures & Images (65 missing):**
  - [ ] Image load/export/gen (14): `LoadImageRaw`, `LoadImageAnim`/`FromMemory`, `ExportImage`/`ToMemory`/`AsCode`, `GenImage{WhiteNoise,PerlinNoise,Cellular,Text}`, `ImageFromImage`, `ImageFromChannel`, `ImageText`/`Ex`
  - [ ] Image transforms & palette (14): `ImageToPOT`, `ImageAlpha{Crop,Clear,Mask,Premultiply}`, `ImageBlurGaussian`, `ImageKernelConvolution`, `ImageResizeCanvas`, `ImageMipmaps`, `ImageDither`, `ImageRotate`, `LoadImagePalette`/`UnloadImagePalette`, `GetImageAlphaBorder`
  - [ ] Additional `ImageDraw*` (18): `ImageDrawLine{Ex,Strip}`, `ImageDrawTriangle*`, `ImageDrawRectangle{V,Pro,Lines,GradientEx}`, `ImageDrawCircleLines*`, `ImageDrawImage{Ex,Rec,Pro}`, `ImageDrawText{Ex,Pro}`
  - [ ] Cubemaps & custom FBO format (2): `LoadTextureCubemap`, `LoadRenderTextureEx`
  - [ ] Color & Pixel utilities (17): `ColorIsEqual`, `Fade`, `ColorToInt`, `ColorNormalize`, `ColorFromNormalized`, `ColorToHSV`, `ColorFromHSV`, `ColorTint`, `ColorBrightness`, `ColorContrast`, `ColorAlpha`, `ColorAlphaBlend`, `ColorLerp`, `GetColor`, `GetPixelColor`, `SetPixelColor`, `GetPixelDataSize` *(5 already available in pure Blood `raylib.math`)*
- **Text & Fonts (47 missing — 23 font/glyph/codepoint + 24 C string helpers):**
  - [ ] Font atlas & glyph APIs (12): `LoadFontFromImage`, `LoadFontData`/`UnloadFontData`, `GenImageFontAtlas`, `ExportFontAsCode`, `DrawTextCodepoint`/`s`, `SetTextLineSpacing`, `MeasureTextCodepoints`, `GetGlyphIndex`/`Info`/`AtlasRec`
  - [ ] UTF-8 / Codepoint helpers (9): `LoadUTF8`/`UnloadUTF8`, `LoadCodepoints`/`UnloadCodepoints`, `GetCodepoint{Count,,Next,Previous}`, `CodepointToUTF8`
  - [ ] Text lines (2): `LoadTextLines`/`UnloadTextLines`
  - [ ] Legacy C string helpers (24, low priority — use Blood `std.text` instead): `TextCopy`, `TextIsEqual`, `TextLength`, `TextFormat`, `TextSubtext`, `TextRemoveSpaces`, `GetTextBetween`, `TextReplace*`, `TextInsert*`, `TextJoin`, `TextSplit`, `TextAppend`, `TextFindIndex`, `TextTo{Upper,Lower,Pascal,Snake,Camel,Integer,Float}`
- **Audio (10 missing):**
  - [ ] Sound alias & streaming updates (5): `LoadSoundAlias`/`UnloadSoundAlias`, `UpdateSound`, `ExportWave`, `ExportWaveAsCode`
  - [ ] Audio callbacks/processors (5): `SetAudioStreamCallback`, `{Attach,Detach}Audio{Stream,Mixed}Processor`
- **Models & 3D (82 missing):** `BeginMode3D`/`EndMode3D`, 3D screen-space rays (5), `UpdateCamera`/`Pro` (2), 3D shape drawing (21), `Model` & `Billboard` (13), `Mesh` upload/draw/gen (20), `Material` (6), `ModelAnimation` (5), 3D collisions & raycasts (8).
- **Shaders (12 missing):** `BeginShaderMode`/`EndShaderMode`, `LoadShader`/`FromMemory`, `IsShaderValid`, `GetShaderLocation`/`Attrib`, `SetShaderValue`/`V`/`Matrix`/`Texture`, `UnloadShader`.
- **VR / Automation / Gestures (17 missing):** Gesture metrics (5), `AutomationEventList` (8), `VrStereoConfig` + `BeginVrStereoMode`/`EndVrStereoMode` (4).
- **Companion headers:** `raymath.h` (`Vector3` 39, `Vector4` 22, `Quaternion` 24, `Matrix` 19), `rcamera.h` (12), `rlgl.h` (163).

</details>

---

## Roadmap: What to Port Next

Ordered milestones building directly on the verified 2D + Audio MVP:

1. **Phase 2 — Complete 2D, Image, Text & File Polish**
   - Finish 2D shapes: 2D splines (`DrawSpline*` / `GetSplinePoint*`), dashed lines, triangle fans/strips, `*LinesEx`, polygon/line collisions, `SetShapesTexture`.
   - Finish CPU `Image` & `Texture`: noise generators, blur/convolution/dither/alpha ops, `ExportImage`/`ToMemory`, `LoadImagePalette`, `LoadRenderTextureEx`, remaining `ImageDraw*`, and pure-Blood `Color` HSV/contrast/brightness helpers.
   - Finish `Font` & `Text`: `SetTextLineSpacing`, `DrawTextCodepoint`/`s`, `GetGlyph*`, `LoadFontFromImage`, `FontType` enum.
   - Finish `Core` & `Audio` ergonomics: `load_directory_files` / `load_dropped_files` returning `Vec<str>` (via `shim.c` `rl_blood_read_u64_at`), touch input, remaining gesture vectors, gamepad vibration/mappings, `SoundAlias`, `UpdateSound`, `ExportWave`.
2. **Phase 3 — 3D Core, `Camera3D`, `rcamera` & Full Pure-Blood `raymath`**
   - Complete pure-Blood `raylib.math`: `Vector3` (39 fns), `Vector4` (22 fns), `Quaternion` (24 fns), and full `Matrix` (remaining 19 fns: 3D rotations, `look_at`, `perspective`, `ortho`, `frustum`, `invert`, `determinant`, `decompose`), all verified under `--engine vm`.
   - Pure-Blood `raylib.camera` port of `rcamera.h` (12 fns) + `CameraMode` & `CameraProjection` enums.
   - Add `raylib.mode_3d(camera) { mut d3 => ... }` scoped guard, 3D primitives (`DrawCube`, `DrawSphere`, `DrawCylinder`, `DrawGrid`, `DrawPlane`, `DrawRay`, etc.), `UpdateCamera`/`Pro`, screen-to-world rays, and 3D ray/box/sphere collisions.
   - Add a 3D first-person / orbital camera demo to `examples/`.
3. **Phase 4 — Shaders, Models, Meshes, Materials & Animations**
   - `Shader` linear handle + `shader_mode` scoped guard + typed uniform setters (`set_shader_f32`, `vec2`, `vec3`, `vec4`, `i32`, `mat4`, `texture`) and `ShaderLocationIndex` / `ShaderUniformDataType` / `ShaderAttributeDataType` enums.
   - `Mesh`, `Model`, `Material`, and `ModelAnimations` linear handles (`MaterialMapIndex`, `CubemapLayout`), `GenMesh*`, glTF/OBJ model loading, instanced rendering, billboards, and skeletal animation updates.
   - Safe ergonomics for `TraceLogCallback`, `Load`/`SaveFile*Callback`, and real-time-safe `AudioCallback` guidance.
4. **Phase 5 — `rlgl`, VR / Automation & Cross-Platform CI**
   - Generate `raylib.rlgl` bindings from `rlgl.h` (with an explicit generator override for `rlVertexBuffer`, whose `#if defined(GRAPHICS_API_OPENGL_*)` fields are mangled by upstream `raylib_parser`).
   - Add `VrStereoConfig` (`vr_stereo_mode`) and `AutomationEventList` wrappers.
   - Add CI validation on macOS arm64, Linux (X11 & Wayland), and Windows x64; optionally port `tools/gen_raylib.py` to Blood using `std.json.Cursor`.

---

## Architecture & Code Generation

```text
┌───────────────────────────────────────────────────────────────────────────┐
│ Layer 3: `raylib` (Safe Idiomatic Blood API — Zero `std.Unsafe`)          │
│   raylib/src/{enums,resources,core,draw2d,audio}.blood                    │
│   • Stateful `Window.Live` & `Audio.Live` capability layers (`defer`)     │
│   • 8 sealed `linear struct` handles + scoped `Begin*`/`End*` closures    │
│   • Typed enums, `std.Flags32` bitflags, arena `CStr` + `*_cstr` fast path│
├─────────────────────────────────┬─────────────────────────────────────────┤
│ Layer 2: `raylib.math`          │ Layer 1: `raylib.sys` (Auto-Generated)  │
│   raylib/src/math.blood         │   raylib/src/sys.blood                  │
│   • Pure Blood (VM-testable)    │   • 35 `@repr(C)` structs (`u64` ptrs)  │
│   • Zero FFI call overhead      │   • 345 constants + 634 `Raw` FFI ops   │
├─────────────────────────────────┴─────────────────────────────────────────┤
│ Layer 0: Native C / Vendored Raylib 6.2.0 (`raylib/native/`)              │
│   • `shim.c` (115 LOC): `TraceLog` `"%s"` + `va_list` trampoline & D4 copy│
│   • `abi_check.c`: 240 C99/C11 static asserts vs `raylib/raylib.h`        │
│   • `raylib/`: Vendored official Raylib 6.2.0 (`rglfw_macos.m` on macOS)  │
└───────────────────────────────────────────────────────────────────────────┘
```

### Repository Layout

```text
workspace.blood                 Workspace manifest (`raylib`, `examples`)
tools/
  raylib_api_6_2.json           Official Raylib 6.2.0 API descriptor
  gen_raylib.py                 Reproducible generator -> sys.blood, abi_check.c, sys_layout_test.blood
raylib/
  package.blood                 Vendored C/Obj-C build + macOS/Linux/Windows link config
  native/
    raylib/                     Vendored official Raylib 6.2.0 sources & LICENSE (zlib/libpng)
    shim.c                      Layer 0 TraceLog + Decision D4 copy/unload helpers
    abi_check.c                 Generated 240 compile-time C99/C11 layout assertions
  src/
    sys.blood                   Generated raw `raylib.sys` FFI bindings (634 ops)
    math.blood                  Pure-Blood `raylib.math` (VM-compatible)
    enums.blood                 Safe typed enums, `std.BitFlags`, 26 Color constants
    resources.blood             Sealed `linear struct` handles + borrowed `DefaultFont`
    core.blood                  `Raylib` & `Window` services/layers, 2D/Image/Wave/File ops
    draw2d.blood                Scoped `draw`/`mode_2d`/etc. closures + `Draw2D` helpers
    audio.blood                 `Audio` service/layer + pure-Blood `build_sine_wav`
  tests/
    sys_layout_test.blood       Generated layout checks, live FFI test, 634-op lowering coverage
    math_test.blood             Pure VM-compatible math/enum/bitflag/WAV tests
    api_test.blood              Headless safe API & Decision D4 integration tests
examples/
  package.blood                 Consumer package (`allow_ffi: true`, zero `ffi` block)
  src/main.blood                Interactive 2D + Procedural Audio demo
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
