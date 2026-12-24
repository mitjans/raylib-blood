# raylib-blood

[![CI](https://github.com/mitjans/raylib-blood/actions/workflows/ci.yml/badge.svg)](https://github.com/mitjans/raylib-blood/actions/workflows/ci.yml)

Idiomatic, memory-safe **Raylib 6.2.0** (plus **`raymath` v2.0**, **`rcamera`**, and **`rlgl` v6.0**) bindings for the [Blood](https://blood-lang.org/) programming language (`v0.0.19`).

- **Zero setup / vendored Raylib 6.2.0:** Official `raysan5/raylib` v6.2.0 C/Objective-C sources are vendored directly inside `raylib/native/raylib/` (zero symlinks) and compiled automatically by `blood` via `raylib/package.blood`. Downstream packages require **no** `libraylib` install, **no** `pkg-config`, and **no** `ffi` block of their own.
- **100% raw API + 264 C ABI compile-time guards:** `tools/gen_raylib.py` deterministically emits bindings for all **619 / 619** `raylib.h` functions (`raylib.sys`), all **163 / 163** `rlgl.h` v6.0 functions (`raylib.rlgl`), all **38 / 38** `@repr(C)` structs (`35` Raylib + `3` `rlgl`), all **21 / 21** Raylib + **11 / 11** `rlgl` enums, and **26 / 26** color constants, verified by **264** compile-time C99/C11 `sizeof` / `alignof` / `offsetof` static assertions (`abi_check.c`) plus Blood `size_of` / `align_of` tests.
- **Zero `std.Unsafe` (Decision D4 compliant):** External packages cannot use `std.Unsafe` in Blood `v0.0.19`; all C buffer copies, string length checks, Raylib-allocator copies/frees, typed shader/`rlgl` uniforms, dangling-proof heap `AutomationEventList` & `RenderBatch`, hashes, and bounds-checked Model/Material/Animation helpers route through `raylib/native/shim.c` (618 LOC, 81 helpers).
- **Compile-time leak & double-free prevention:** All **19** GPU, CPU, 3D, shader, VR, automation, audio, and render-batch resources (`Image`, `AnimatedImage`, `Texture2D`, `RenderTexture2D`, `Font`, `Wave`, `Sound`, `SoundAlias`, `Music`, `AudioStream`, `Shader`, `Mesh`, `Model`, `Material`, `MaterialList`, `ModelAnimations`, `VrStereoConfig`, `AutomationEventList`, and `raylib.rlgl.RenderBatch`) are sealed `pub linear struct` handles — forgetting to unload a handle (or double-unloading a `Mesh` transferred into `load_model_from_mesh`) fails `blood check` with `linear_not_consumed` / `use_after_move`.
- **Capability layers & 100% scoped drawing:** Window and audio lifetimes use stateful capability layers (`Window.Live`, `Audio.Live`) with automatic `defer` teardown, and all **8 / 8** Raylib `Begin*` / `End*` pairs (`raylib.draw`, `mode_2d`, `mode_3d`, `texture_mode`, `scissor_mode`, `blend_mode`, `shader_mode`, `vr_stereo_mode`) plus `raylib.rlgl` (`draw_batch`, `matrix_scope`, `with_render_batch`) use zero-allocation scoped brace closures.
- **Pure-Blood math, camera & procedural audio:** `raylib.math` (`146 / 146` `raymath.h`), `raylib.camera` (`12 / 12` `rcamera.h`), and `raylib.build_sine_wav` require zero FFI and run under `blood test --engine vm`.
- **Cross-platform CI:** `.github/workflows/ci.yml` verifies repo hygiene, deterministic codegen, strict C99/C11 ABI checks, and full vendored Raylib compilation on macOS (`macos-latest`), Linux (`ubuntu-latest`), and Windows (`windows-latest`), plus Blood build/lint/test jobs.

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

Add `raylib` to your `package.blood` (note: your consumer package needs **no `ffi` block** — only `allow_ffi: true` and `path: "raylib"` since `raylib/` lives in a workspace subdirectory):

```blood
Package {
    name: "my_game"
    version: "0.1.0"
    entry: "my_game.main"
    deps: [
        Dep {
            name: "raylib"
            source: .Git {
                url: "https://github.com/mitjans/raylib-blood.git"
                tag: "v0.1.0"
                path: "raylib"
            }
            allow_ffi: true
        }
    ]
}
```

Then run `blood pkg lock` (or add it via CLI: `blood pkg add github:mitjans/raylib-blood@v0.1.0 --path raylib --allow-ffi && blood pkg lock`).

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

# 2. Run pure Blood tests on the VM (zero FFI — 11 tests: raymath 146/146, rcamera 12/12, all 21 enums, bitflags, WAV)
blood test raylib/tests/math_test.blood --engine vm

# 3. Run the full native test suite (47 tests: 11 VM/pure, 12 raylib ABI/685-op FFI, 16 headless safe API/VR/automation/hashes/callbacks, 6 rlgl ABI/178-op FFI, 2 safe rlgl)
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

# 6. Build and run the interactive Shaders + Procedural Models + Instancing demo
blood run examples_shaders.main
# Or build an optimized standalone executable:
blood build examples_shaders.main -o raylib_shaders && ./raylib_shaders

# 7. Build and run the interactive rlgl + VR Stereo + Automation Events demo
blood run examples_rlgl.main
# Or build an optimized standalone executable:
blood build examples_rlgl.main -o raylib_rlgl && ./raylib_rlgl
```

- **2D Demo (`examples/src/main.blood`):** WASD/Arrow movement, bouncing gradient orbs with vector reflection, a tiled procedural `Texture2D`, smooth `Camera2D` tracking + zoom (`Wheel` / `Q` / `E` / `R`), and procedural bounce/chime audio synthesized in pure Blood (`build_sine_wav` -> `Wave` -> `Sound`) with zero external asset files and zero `ffi` block in `examples/package.blood`.
- **3D Demo (`examples_3d/src/main.blood`):** Orbital/Free camera toggle (`Tab` / `C`), Perspective/Orthographic projection toggle (`P`), WASD + Q/E + RMB `raylib.camera` controls + wheel zoom, ground plane/grid/axes, 5 pickable 3D primitives, a procedural checked `Texture2D` billboard, live mouse ray picking (`get_screen_to_world_ray` + `get_ray_collision_sphere`/`box`) with per-object pitched `build_sine_wav` chimes, and zero `ffi` block in `examples_3d/package.blood`.
- **Shaders & Models Demo (`examples_shaders/src/main.blood`):** Inline GLSL 330 post-processing fragment shader (`load_shader_from_memory` with `u_time`/`u_resolution`/`u_tint`/`u_mode` typed uniforms) + instancing vertex/fragment shader, procedural knot/sphere/cube models (`gen_mesh_*` -> `load_model_from_mesh(move mesh)`), 18 orbiting instanced cubes (`draw_mesh_instanced`), offscreen `RenderTexture2D` drawn through `d.shader_mode(post_shader)` (`Space` toggle), `get_ray_collision_model_mesh` ray picking + procedural chime, and zero `ffi` block in `examples_shaders/package.blood`.
- **`rlgl` + VR + Automation Demo (`examples_rlgl/src/main.blood`):** Custom rotating colored 3D octahedron emitted via scoped `raylib.rlgl.matrix_scope` + `raylib.rlgl.draw_batch(RL_TRIANGLES)`, live `VrStereoConfig` split-screen toggle (`V` via `d.vr_stereo_mode`), and live dangling-proof `AutomationEventList` record (`R`) / replay (`P`), with zero `ffi` block in `examples_rlgl/package.blood`.

---

## Porting Status Tracker (Raylib 6.2.0)

Every count below is programmatically verified against the vendored official Raylib 6.2.0 headers (`raylib/native/raylib/{raylib,raymath,rlgl,rcamera}.h`), `tools/raylib_api_6_2.json`, `tools/rlgl_api_6_2.json`, `raylib/native/shim.c`, `raylib/src/sys.blood`, `raylib/src/rlgl_sys.blood`, `raylib/src/rlgl.blood`, `raylib/src/math.blood`, `raylib/src/camera.blood`, and `raylib/src/{enums,resources,files,images,shaders,models,core,draw2d,draw3d,audio}.blood`.

### High-Level Module Coverage

| Module / Header | Raw FFI (`raylib.sys` / `raylib.rlgl`) | Safe Idiomatic API (`raylib` / `math` / `camera` / `rlgl`) | Summary: Done vs. Missing |
|---|---:|---:|---|
| **Core** *(Window / Input / Timing / Files / Hashes / Callbacks)* | **180 / 180** (100%) | **168 / 180** (93.3%) | **Done:** Window lifecycle & `Window.Live`, monitors/DPI/clipboard (`Image` + text), event-wait/custom frame, cursor, timing, RNG (`load_random_sequence` incl. `UnloadRandomSequence`), `export_data_as_code`, RFC-verified MD5/SHA-1/SHA-256 hashes, logging, **all 5 Core callbacks** (`TraceLog` + `Load`/`SaveFile{Data,Text}` + `mem_alloc_{copy,cstr}`), keyboard/mouse/gamepad/touch input, 2D camera transforms, file & directory ops (`FilePathList -> Vec<str>`), dropped files, DEFLATE, Base64, CRC32. **Missing (12):** 3 `Mem*`, 5 C path string slicers *(covered by `std.path`)*, `FileTextReplace`/`FindIndex`, `SetWindowIcons`, `GetWindowHandle`. |
| **Shapes (2D)** | **75 / 75** (100%) | **75 / 75** (100%) ✅ | **Complete:** All 2D primitives (pixels, lines/dashed/bezier/strip, circles/sectors/rings/ellipses/gradients, rectangles/pro/rounded, triangles/fans/strips, polygons), all 15 2D splines, all 2D collisions (`Recs`, `Circles`, `CircleRec`, `CircleLine`, `Point*`, `Lines`, `GetCollisionRec`), and `Set`/`GetShapesTexture`. |
| **Textures & Images** | **125 / 125** (100%) | **125 / 125** (100%) ✅ | **Complete:** `Image`/`AnimatedImage`/`Texture2D`/`RenderTexture2D` linear handles, all load/gen/export (`export_image_to_memory` via D4 shim)/noise/blur/convolution/dither/alpha/palette ops, all CPU `ImageDraw*` (incl. 6.2 `image_draw_circle_gradient`), cubemaps, `load_render_texture_ex`, GPU upload/mipmaps/filter/wrap, all 6 `DrawTexture*`, and all 17 color/pixel utilities. |
| **Text & Fonts** | **59 / 59** (100%) | **27 / 59** (45.8%) | **Done:** `Font` linear handle + borrowed `DefaultFont`, `load_font`/`ex`/`from_image`/`from_memory`, `export_font_as_code`, `set_text_line_spacing`, `draw_fps`/`text`/`ex`/`pro`/`codepoint`/`codepoints` (+ `*_cstr` fast paths), `measure_text`/`ex`/`codepoints`, `get_glyph_{index,info,atlas_rec}`, `load_codepoints`, `load_utf8`, `get_codepoint_count`, `codepoint_to_utf8`. **Missing (32):** low-level `Load`/`UnloadFontData` + `GenImageFontAtlas` (3), raw C codepoint cursor fns (3), `Load`/`UnloadTextLines` (2), and 24 legacy C `Text*` string helpers *(intentionally superseded by Blood `std.text` + `"$x"` interpolation)*. |
| **Audio** *(Wave / Sound / Music / Stream / Callbacks)* | **66 / 66** (100%) | **66 / 66** (100%) ✅ | **Complete:** `Audio.Live` device layer, `Wave`/`Sound`/`SoundAlias`/`Music`/`AudioStream` linear handles, load/from-memory, wave edit/export + `load_wave_samples`, `update_sound`, full playback/volume/pitch/pan/seek/stream update, pure-Blood `build_sine_wav`, and all 5 `AudioCallback` stream/mixed processor hooks. |
| **Models & 3D** *(Camera, Rays, Primitives, Mesh, Model, Material, Animations)* | **82 / 82** (100%) | **82 / 82** (100%) ✅ | **Complete:** Scoped `mode_3d` / `Draw2D.mode_3d` + fluent `Draw3D`, `UpdateCamera`/`Pro`, `CameraMode`/`CameraProjection` enums, all 5 screen-to-world rays & projections, all 25 3D primitives & billboards, all 8 3D collisions (incl. `get_ray_collision_mesh` & `get_ray_collision_model_mesh`), `Mesh`/`Model`/`Material`/`MaterialList`/`ModelAnimations` linear handles, all 11 `gen_mesh_*`, `load_model_from_mesh(move mesh)`, `draw_mesh_instanced`, and Raylib 6.2 `float`-frame skeletal animation ops (incl. `update_model_animation_bones` & `ex`). |
| **Shaders** | **12 / 12** (100%) | **12 / 12** (100%) ✅ | **Complete:** `Shader` linear handle, scoped `shader_mode` / `Draw2D.shader_mode` / `Draw3D.shader_mode`, `load_shader`/`from_memory`, `get_shader_location`/`attrib`, bounds-checked `shader_{get,set}_loc`, all 18 typed uniform setters (`f32`, `vec2..4`, `i32`, `u32`, `ivec2..4`, `uivec2..4`, and `*_v` slices), `set_shader_matrix`, and `set_shader_texture`. |
| **VR / Automation / Gestures** | **20 / 20** (100%) | **20 / 20** (100%) ✅ | **Complete:** **100% Gestures (`8/8`)** + `std.Flags32<Gesture>`, **100% VR Stereo (`4/4`)** (`VrStereoConfig` linear handle + scoped `vr_stereo_mode`), and **100% Automation Events (`8/8`)** (`AutomationEventList` dangling-proof heap linear handle + record/export/replay). |
| **Subtotal: `raylib.h` (6.2.0)** | **619 / 619** (100%)¹ | **575 / 619** (92.9%) | **100%** raw + **100%** Shapes 2D, Textures & Images, Models & 3D, Shaders, Audio, VR, Automation, and Gestures *(only 44 remaining, of which 34 are legacy C string/path/`Mem*` fns superseded by Blood `std`)*. |
| **`raymath.h` (v2.0)** *(pure Blood)* | *N/A* ² | **146 / 146** (100%) ✅³ | **Complete:** `6/6` scalar, `31/31` `Vector2`, `39/39` `Vector3`, `22/22` `Vector4`, `24/24` `Quaternion` (over `Vector4`, double-cover `±q`), `24/24` `Matrix` (incl. 6.2 `matrix_multiply_value`, `matrix_compose`, `matrix_decompose -> MatrixDecomposed`) + `21` extra pure-Blood helpers = **167** public fns (zero FFI, VM-tested). |
| **`rcamera.h`** *(pure Blood)* | *N/A* ² | **12 / 12** (100%) ✅ | **Complete:** Pure-Blood `raylib.camera` over `Camera3D` + `raylib.math` (`get_camera_{forward,up,right,view_matrix,projection_matrix}`, `camera_move_{forward,up,right,to_target}`, `camera_{yaw,pitch,roll}` + `CameraPitchOptions`, 6.2 `0.05`/`4000.0` cull constants; C-vs-Blood matrix parity verified). |
| **`rlgl.h` (v6.0)** *(low-level GL)* | **163 / 163** (100%)⁴ | **163 / 163** (100%) ✅ | **Complete:** Auto-generated `raylib.rlgl.Raw` (`RlVertexBuffer` desktop GL 3.3 override + `RlDrawCall` + `RlRenderBatch`, 11 enums, 87 defines, 178 ops) + safe `raylib.rlgl.Rlgl` / `Rlgl.Live`, dangling-proof heap linear `RenderBatch`, typed `set_uniform_*`, and scoped `draw_batch` / `matrix_scope` / `with_render_batch`. |
| **Combined 4-Header Total (`940` APIs)** | **782 / 782** (100% FFI) | **896 / 940** (95.3%) | **100%** of `raymath.h`, `rcamera.h`, and `rlgl.h` + **92.9%** of `raylib.h` (**98.3%** excluding legacy C `Text*`/path/`Mem*` utilities). |

> ¹ `raylib.sys.Raw` exposes **685** ops total: `618` Raylib 6.2 entries (`617` direct C symbols incl. `text_format_i32` + `trace_log` aliased to `rl_blood_trace_log`; `SetTraceLogCallback` routes through `rl_blood_set_trace_log_cb`) plus **67** Layer 0 `shim.c` helpers (`2` TraceLog/callback, `17` Decision D4 copy/alloc/unload, `20` typed shader loc/uniform, `17` bounds-checked Model/Material/Mesh/Animation, `8` heap `AutomationEventList`/recording, `3` C99-UB-safe hashes).
> ² `raymath.h` and `rcamera.h` are intentionally ported to pure Blood rather than bound over FFI for zero call overhead, full LLVM inlining, and VM testability (`--engine vm`).
> ³ `146 / 146` direct `raymath.h` counterparts plus `21` idiomatic Blood helpers (`167` total functions plus `MatrixDecomposed` in `raylib.math`).
> ⁴ `raylib.rlgl.Raw` exposes **178** ops total: all **163** vendored `rlgl.h` v6.0 C symbols + `rl_set_render_batch_active_default` (`NULL` reset alias) + **14** Layer 0 `shim.c` helpers (`6` typed `rl_blood_rlgl_set_uniform_*` + `8` dangling-proof heap `rl_blood_render_batch_*`; `67 + 14 = 81` total `shim.c` helpers).

### Types, Resources, Enums, Callbacks & Scoped Guards

| Category | Raw (`raylib.sys` / `rlgl`) | Safe (`raylib` / `rlgl`) | Implemented | Remaining |
|---|---:|---:|---|---|
| **`@repr(C)` Structs** | **38 / 38** ✅ | *reused / wrapped* | All 35 Raylib structs + 3 `rlgl` structs (`185` fields, Option 1 `u64` ptrs, `264` C static asserts) | — |
| **Color Constants** | **26 / 26** ✅ | **26 / 26** ✅ | `LIGHTGRAY` .. `RAYWHITE` | — |
| **Enums** | **21 + 11** (`421` consts) ✅ | **21 / 21** (100%) ✅ | All 21 typed `raylib` enums (`Key` .. `ShaderAttributeDataType`) + all 11 `rlgl` enum groups (`116` consts) & `87` defines | — |
| **Bitflags (`std.Flags32`)** | **2 / 2** (`u32` consts) ✅ | **2 / 2** ✅ | `ConfigFlag`, `Gesture` (manual `impl std.BitFlags` for sparse masks) | — |
| **Linear Handles (`linear struct`)** | — | **19 / 19** (100%) ✅ | `Image`, `AnimatedImage`, `Texture2D`, `RenderTexture2D`, `Font`, `Wave`, `Sound`, `SoundAlias`, `Music`, `AudioStream`, `Shader`, `Mesh`, `Model`, `Material`, `MaterialList`, `ModelAnimations`, `VrStereoConfig`, `AutomationEventList`, and `raylib.rlgl.RenderBatch` *(+ non-owning `DefaultFont`, `TextureRef`)* | — |
| **Scoped `Begin*`/`End*` Guards** | **8 / 8** ✅ | **8 / 8** (+ 3 `rlgl`) ✅ | `draw`, `mode_2d`, `mode_3d`, `texture_mode`, `scissor_mode`, `blend_mode`, `shader_mode`, `vr_stereo_mode` + `rlgl.{draw_batch,matrix_scope,with_render_batch}` | — |
| **Callbacks** | **6 / 6** ✅ | **6 / 6** (100%) ✅ | `TraceLogCallback` (`shim.c` `vsnprintf` trampoline), `Load`/`SaveFile{Data,Text}Callback` (+ `mem_alloc_{copy,cstr}`), `AudioCallback` (stream & mixed processors) | — |

<details>
<summary><strong>Detailed Checklist of Remaining Safe API Items (44 of 619 `raylib.h` remaining — 34 superseded by Blood `std`, 10 low-level C APIs — click to expand)</strong></summary>

- **Shapes 2D:** ✅ **75 / 75 (100% complete)**
- **Textures & Images:** ✅ **125 / 125 (100% complete)**
- **Audio:** ✅ **66 / 66 (100% complete)**
- **Models & 3D:** ✅ **82 / 82 (100% complete)**
- **Shaders:** ✅ **12 / 12 (100% complete)**
- **VR / Automation / Gestures:** ✅ **20 / 20 (100% complete)**
- **Safe Enums, Linear Handles, Scoped Guards & Callbacks:** ✅ **21/21 enums, 19/19 linear handles, 8/8 guards, 6/6 callbacks (100% complete)**
- **`raymath.h` (pure Blood `raylib.math`):** ✅ **146 / 146 (100% complete)**
- **`rcamera.h` (pure Blood `raylib.camera`):** ✅ **12 / 12 (100% complete)**
- **`rlgl.h` (raw + safe `raylib.rlgl`):** ✅ **163 / 163 (100% complete)**
- **Core (12 remaining in safe `raylib` — all reachable on `raylib.sys.Raw`):**
  - [ ] Low-level Window Handles/Icons (2): `SetWindowIcons`, `GetWindowHandle`
  - [ ] Low-level C Allocators (3, unnecessary in safe Blood — `mem_alloc_copy`/`mem_alloc_cstr` provided for `LoadFile*Callback`): `MemAlloc`, `MemRealloc`, `MemFree`
  - [ ] C Path String & File Text Helpers (7, superseded by Blood `std.path` / `std.text`): `FileTextReplace`, `FileTextFindIndex`, `GetFileExtension`, `GetFileName`, `GetFileNameWithoutExt`, `GetDirectoryPath`, `GetPrevDirectoryPath`
- **Text & Fonts (32 remaining — 8 low-level font/cursor/lines + 24 legacy C string helpers, all reachable on `raylib.sys.Raw`):**
  - [ ] Low-level Font Atlas (3): `LoadFontData`, `GenImageFontAtlas`, `UnloadFontData`
  - [ ] Raw C Codepoint Cursors & Lines (5): `GetCodepoint`, `GetCodepointNext`, `GetCodepointPrevious`, `LoadTextLines`, `UnloadTextLines`
  - [ ] Legacy C String Helpers (24, intentionally superseded by Blood `std.text` + `"$x"` interpolation): `TextCopy`, `TextIsEqual`, `TextLength`, `TextFormat`, `TextSubtext`, `TextRemoveSpaces`, `GetTextBetween`, `TextReplace*`, `TextInsert*`, `TextJoin`, `TextSplit`, `TextAppend`, `TextFindIndex`, `TextTo{Upper,Lower,Pascal,Snake,Camel,Integer,Float}`

</details>

---

## Roadmap

1. **✅ Phase 1 — Foundation & 2D + Audio MVP (Complete)**
   - Vendored Raylib 6.2.0, reproducible codegen (`619/619` raw ops + `240` C static asserts), Decision D4 `shim.c`, pure-Blood `raylib.math` 2D, core 2D + Audio safe wrapper, interactive 2D demo.
2. **✅ Phase 2 — Complete 2D, Image, Text, File & Audio Polish (Complete)**
   - `100%` Shapes 2D (`75/75`, incl. all 15 splines & polygon/line collisions), `100%` Textures & Images (`125/125`, incl. `AnimatedImage`, `export_image_to_memory`, noise/filters/convolution/dither/palette, cubemaps, `load_render_texture_ex`), `100%` Gestures (`8/8`), `Font`/glyph/Unicode APIs, `FilePathList -> Vec<str>` directory/dropped files, DEFLATE/Base64/CRC32, touch/gamepad vibration, `SoundAlias`/`UpdateSound`/`ExportWave`.
3. **✅ Phase 3 — 3D Core, `Camera3D`, `rcamera` & Full Pure-Blood `raymath` (Complete)**
   - `100%` pure-Blood `raylib.math` (`146/146` `raymath.h`: `Vector3`, `Vector4`, `Quaternion`, full `Matrix` incl. `matrix_multiply_value`/`matrix_compose`/`matrix_decompose`) and `100%` pure-Blood `raylib.camera` (`12/12` `rcamera.h` + `CameraPitchOptions`), verified under `--engine vm` and C-vs-Blood parity tests.
   - Safe `CameraMode` & `CameraProjection` enums, scoped `mode_3d` / `Draw2D.mode_3d` + fluent `Draw3D`, `UpdateCamera`/`Pro`, screen-to-world rays & projections, all 25 3D primitives & billboards, all 7 non-Mesh 3D collisions, and standalone zero-`ffi` `examples_3d` interactive 3D + ray-picking + procedural audio demo.
4. **✅ Phase 4 — Shaders, Models, Meshes, Materials, Animations & Safe Callbacks (Complete)**
   - `100%` Shaders (`12/12`): `Shader` linear handle, scoped `shader_mode` / `Draw2D.shader_mode` / `Draw3D.shader_mode`, all 18 typed uniform setters, matrix/texture uniforms, and all 4 remaining safe enums (`21/21` = `100%`).
   - `100%` Models & 3D (`82/82`): `Mesh`, `Model`, `Material`, `MaterialList`, and `ModelAnimations` linear handles, all 11 `gen_mesh_*`, `load_model_from_mesh(move mesh)`, `draw_mesh_instanced`, Raylib 6.2 `float`-frame skeletal animations (incl. `update_model_animation_bones`/`ex`), and `get_ray_collision_mesh`/`model_mesh`.
   - `100%` Safe Callbacks (`6/6`) & `100%` Audio (`66/66`), plus standalone zero-`ffi` `examples_shaders` post-processing & instancing demo.
5. **✅ Phase 5 — `rlgl`, VR / Automation, Core Hashes/RNG & Cross-Platform CI (Complete)**
   - `100%` `rlgl.h` v6.0 (`163/163` raw + safe): parsed `tools/rlgl_api_6_2.json` with desktop OpenGL 3.3 `rlVertexBuffer` override, `+24` C99/C11 static asserts (`264` total), `raylib.rlgl.Raw` (`178` ops) + safe `raylib.rlgl.Rlgl`, dangling-proof heap linear `RenderBatch`, and scoped `draw_batch` / `matrix_scope` / `with_render_batch`.
   - `100%` VR Stereo (`4/4`: `VrStereoConfig` linear handle + `vr_stereo_mode` = `8/8` scoped guards), `100%` Automation Events (`8/8`: dangling-proof heap `AutomationEventList` linear handle), `load_random_sequence`, `export_data_as_code`, RFC-verified MD5/SHA-1/SHA-256 hashes, standalone zero-`ffi` `examples_rlgl` demo, and cross-platform `.github/workflows/ci.yml` (macOS, Linux, Windows).

---

## Architecture & Code Generation

```text
┌───────────────────────────────────────────────────────────────────────────┐
│ Layer 3: `raylib` & `raylib.rlgl` (Safe Idiomatic Blood — Zero Unsafe)    │
│   src/{enums,resources,files,images,shaders,models,core,draw*,audio,rlgl} │
│   • Stateful `Window.Live` & `Audio.Live` capability layers (`defer`)     │
│   • 19 sealed `linear struct` handles + 8 Raylib / 3 `rlgl` scoped guards │
│   • 21 typed enums, 2 `std.Flags32` bitflags, 6 safe callbacks, `*_cstr`  │
├─────────────────────────────────┬─────────────────────────────────────────┤
│ Layer 2: `raylib.{math,camera}` │ Layer 1: `raylib.{sys,rlgl}` (Codegen)  │
│   raylib/src/{math,camera}.blood│   raylib/src/{sys,rlgl_sys}.blood       │
│   • 146/146 `raymath.h` (pure)  │   • 38 `@repr(C)` structs (`u64` ptrs)  │
│   • 12/12 `rcamera.h` (pure)    │   • 685 `sys.Raw` + 178 `rlgl.Raw` ops  │
├─────────────────────────────────┴─────────────────────────────────────────┤
│ Layer 0: Native C / Vendored Raylib 6.2.0 (`raylib/native/`)              │
│   • `shim.c` (618 LOC, 81 helpers): TraceLog, D4 copy/alloc, Shader/Model,│
│     heap AutomationEventList & RenderBatch, MD5/SHA1/SHA256 & rlgl shims  │
│   • `abi_check.c`: 264 C99/C11 static asserts vs `raylib/{raylib,rlgl}.h` │
│   • `raylib/`: Vendored official Raylib 6.2.0 (`rglfw_macos.m` on macOS)  │
└───────────────────────────────────────────────────────────────────────────┘
```

### Repository Layout

```text
.github/workflows/ci.yml        Cross-platform C ABI/codegen (macOS/Linux/Windows) + Blood CI
workspace.blood                 Workspace manifest (`raylib`, `examples`, `examples_3d`, `examples_shaders`, `examples_rlgl`)
tools/
  raylib_api_6_2.json           Official Raylib 6.2.0 API descriptor
  rlgl_api_6_2.json             Vendored rlgl 6.0 API descriptor (desktop GL 3.3 profile)
  gen_raylib.py                 Reproducible generator -> sys.blood, rlgl_sys.blood, abi_check.c & layout tests
raylib/
  package.blood                 Vendored C/Obj-C build + macOS/Linux/Windows link config
  native/
    raylib/                     Vendored official Raylib 6.2.0 sources & LICENSE (zlib/libpng)
    shim.c                      Layer 0 TraceLog, D4 copy/alloc, Shader/Model, heap Automation/Batch, Hash & rlgl shims (618 LOC, 81 fns)
    abi_check.c                 Generated 264 compile-time C99/C11 layout assertions (`raylib.h` + `rlgl.h`)
  src/
    sys.blood                   Generated raw `raylib.sys` FFI bindings (685 ops: 618 Raylib + 67 shim)
    rlgl_sys.blood              Generated raw `raylib.rlgl.Raw` FFI bindings (178 ops: 163 rlgl + alias + 14 shim)
    rlgl.blood                  Safe `raylib.rlgl` service (`163/163`), `RenderBatch`, `draw_batch`/`matrix_scope`
    math.blood                  Pure-Blood `raylib.math` (146/146 `raymath.h` + 21 helpers; VM-compatible)
    camera.blood                Pure-Blood `raylib.camera` (12/12 `rcamera.h`; VM-compatible)
    enums.blood                 Safe typed enums (21/21), `std.BitFlags` (2/2), 26 Color constants
    resources.blood             18 sealed `linear struct` handles (`Image`..`AutomationEventList`) + `DefaultFont`, `TextureRef`
    files.blood                 Decision D4 file-list, DEFLATE, Base64, CRC32, hashes, VR/automation & Unicode helpers
    images.blood                Decision D4 animated-image, PNG/memory export, palette & pixel helpers
    shaders.blood               Internal typed shader uniform & location helpers
    models.blood                Internal safe Model, Mesh, Material & skeletal animation helpers
    core.blood                  `Raylib` & `Window` services/layers, 2D/3D/Shader/Model/VR/Automation/Callback ops
    draw2d.blood                Scoped `draw`/`mode_2d`/`shader_mode`/`vr_stereo_mode` closures + fluent `Draw2D`
    draw3d.blood                Scoped `mode_3d` closure + fluent `Draw3D` primitives, models, meshes & VR
    audio.blood                 `Audio` service/layer, callbacks, `SoundAlias` + pure-Blood `build_sine_wav`
  tests/
    sys_layout_test.blood       Generated Raylib layout checks, live FFI/shim test, 685-op lowering (12 tests)
    rlgl_layout_test.blood      Generated rlgl layout checks, live CPU rlgl test, 178-op lowering (6 tests)
    math_test.blood             Pure VM-compatible raymath/rcamera/21-enum/bitflag/WAV tests (11 tests)
    api_test.blood              Headless safe API, 3D/camera parity, VR/automation, RFC hashes & callbacks (16 tests)
    rlgl_test.blood             Headless safe `raylib.rlgl` tests + 163-op lowering coverage (2 tests)
examples/
  package.blood                 2D demo consumer package (`allow_ffi: true`, zero `ffi` block)
  src/main.blood                Interactive 2D + Procedural Audio demo (`blood run examples.main`)
examples_3d/
  package.blood                 3D demo consumer package (`allow_ffi: true`, zero `ffi` block)
  src/main.blood                Interactive 3D + Ray-Picking + Audio demo (`blood run examples_3d.main`)
examples_shaders/
  package.blood                 Shader/Model demo consumer package (`allow_ffi: true`, zero `ffi` block)
  src/main.blood                GLSL 330 post-processing, procedural models & instancing (`blood run examples_shaders.main`)
examples_rlgl/
  package.blood                 rlgl/VR/Automation demo consumer package (`allow_ffi: true`, zero `ffi` block)
  src/main.blood                Custom `rlgl` 3D geometry, VR stereo toggle & automation record/replay (`blood run examples_rlgl.main`)
```

### Regenerating `raylib.sys` & `raylib.rlgl`

Whenever `tools/raylib_api_6_2.json`, `tools/rlgl_api_6_2.json`, or `tools/gen_raylib.py` is updated:

```sh
python3 tools/gen_raylib.py
blood load . && blood check && blood lint && blood test
```

Running `gen_raylib.py` deterministically regenerates `raylib/src/sys.blood`, `raylib/src/rlgl_sys.blood`, `raylib/native/abi_check.c`, `raylib/tests/sys_layout_test.blood`, and `raylib/tests/rlgl_layout_test.blood`. Any struct size, alignment, or field-offset drift against the vendored `raylib/native/raylib/{raylib,rlgl}.h` immediately fails C compilation via `abi_check.c`.

---

## License

The Blood bindings, code generator, C shim, and examples in this repository are licensed under the **MIT License** (see [`LICENSE`](LICENSE)).

Vendored Raylib 6.2.0 sources under `raylib/native/raylib/` are copyright Ramon Santamaria (`@raysan5`) and contributors under the unmodified **zlib/libpng** license (see [`raylib/native/raylib/LICENSE`](raylib/native/raylib/LICENSE)); bundled GLFW is under the zlib/libpng license (see [`raylib/native/raylib/external/glfw/LICENSE.md`](raylib/native/raylib/external/glfw/LICENSE.md)).
