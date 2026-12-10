# WebGPU port design (pica_wgpu.c)

Status: design + scaffold (branch `webgpu-port`). No builds run yet; nothing here is wired into CMake.
Fork note: this document lives on azjhf-dev/3DNewLand. Upstream: gminustwo/3DNewLand (GPL-2.0). The port stays GPL-2.0.

## Goal

Run 3DNewLand in a browser tab via WebGPU, on static hosting (surge.sh: no COOP/COEP
headers, so **no SharedArrayBuffer, no wasm threads**), with saves in IndexedDB. The same
backend should also run on desktop through wgpu-native for development, since Dawn (browser)
and wgpu-native share webgpu.h.

## What the Vulkan renderer actually is (from reading native/runtime)

- `pica_vk.c` (2,688 lines) is the whole hardware renderer: it implements the interface declared
  in `gpu.h`/`pica_int.h` (`pica_vk_draw`, `pica_vk_flush`, `pica_vk_sync_range`, `pica_vk_filled`,
  `pica_vk_display_transfer`, `pica_vk_texture_copy`, `pica_vk_transfer_gpu`, scanout and readback
  helpers). A second implementation, `pica_gl.c` (1,897 lines), proves the interface is a genuine
  port seam: the same entry points backed by a different API. `pica_wgpu.c` is a third.
- Vertex shaders: PICA200 shader programs are translated to text at runtime by `pica_vsgen.c`
  (672 lines): registers become variables, swizzles/indices baked, structured flow control where
  possible, switch(pc) dispatcher otherwise. Today it emits GLSL, compiled to SPIR-V with a
  dlopen'd libshaderc on background threads, with the CPU interpreter (`pica_sw.c vs_run`) as the
  fallback until a module is ready. The GL renderer takes the same translation as GLSL 3.30 text.
- Fragment side is a fixed uber-shader: `shaders/pica.frag` (375 lines) implements the PICA
  texture environment, lighting and fog; specialization constants fold the lighting setup into
  each pipeline (`pica_sc_light` in pica_int.h). All hand-written shaders total ~980 lines of
  GLSL 450 (`pica.vert`, `pica.frag`, `pica_vs.vert` GPU interpreter, `nl.*`, `present.*`,
  `fsr_*`, `hdr`).
- Memory model: guest VRAM/FCRAM surfaces become GPU images (`Surf` cache, 64 max), textures are
  decoded from tiled PICA formats on upload (`pica_texel`), and render targets are written back to
  guest memory through fences + ring buffers (`wb_complete`, `rb_harvest`). Hash-based change
  detection (`bytes_changed`) decides what re-uploads.
- Presentation: `video.c` (SDL) scans out top/bottom screens; `pica_vk_display_transfer` keeps an
  internal-resolution image per display target. A browser build replaces video.c with a small
  `video_web.c` driving an Emscripten canvas.

## The AOT module problem (and the dump flow)

The game itself is not emulated: `dispatch.cpp` loads a recompiled module
(`nl_aot.dll` / `libnl_aot.so`) built once from the player's own decrypted dump by
`tools/nl/recomp`, and looks up one C++ function per guest PC. **There is no interpreter or JIT
fallback.** Consequences for the browser:

1. A web build is game-specific: the recompiler runs on desktop (as today), producing C++ that is
   compiled with Emscripten into the same wasm module as the runtime (static linking; Emscripten
   side-module dlopen is possible but unnecessary complexity for M1-M3).
2. The browser never sees a dump. "Upload your dump to the page" is not viable: the recompiler is
   a Python + clang toolchain. The flow is: build your own page from your own dump once on a PC,
   host the result yourself. This is also the legally cleanest shape: nothing Nintendo-owned is
   ever distributed; the hosted shell contains only the runtime (GPL).
3. Saves: Emscripten IDBFS mounted where `PWR_SAVE_DIR` points, synced on the existing save
   notification points (`pica_vk_saves_wait` area) plus a page-hide flush. Export/import buttons
   can dump the IDBFS file as a download for moving saves to/from desktop builds.

## GLSL -> WGSL strategy

Two populations, two strategies:

1. **Hand-written seed shaders (~980 lines): translate offline at build time with naga.**
   Keep GLSL as source of truth (it is shared with the GL renderer), run `naga` (Rust,
   MIT/Apache, CLI) in CMake to emit WGSL, and ship the WGSL. Hand-fix the few things naga will
   not carry (push constants -> uniform structs, specialization constants -> WGSL overrides,
   gl_FragDepth -> @builtin(frag_depth), texture-buffer attribute reads). Measured risk is low:
   the shaders are small and already written in a portable style (the `#ifdef VULKAN` blocks show
   the author already abstracts GL/Vulkan differences).
   Rejected alternative: shipping naga or tint compiled to wasm to translate in the browser
   (multi-MB, slow, and pointless for static shaders).
2. **vsgen-generated vertex shaders: emit WGSL directly.** Add a WGSL backend to the
   `pica_vsgen.c` generator (or a sibling `pica_vsgen_wgsl.c`): the generator's hard part is the
   PICA semantics (register file, swizzles, flow control structuring, call stack), which is
   language-independent; GLSL and WGSL are structurally close (typed functions, if/for/calls,
   no pointers needed here). Emitting WGSL directly avoids any in-browser compiler dependency.
   Estimated: comparable in size to the existing emitter (~600-700 lines), mostly mechanical.
   The CPU interpreter fallback (`vs_run`) stays exactly as-is for shaders not yet compiled.

## Single-threaded Emscripten constraints (no SharedArrayBuffer)

This is the part that decides whether surge hosting works. Three threading uses exist today:

1. **Guest threads** (`kernel.c`): the guest main thread runs on its own host thread; the window
   thread drives VBlank. In wasm there is exactly one thread. Approach: **Asyncify**. Run the
   guest scheduler on the JS main thread; at each VBlank boundary the runtime yields to the
   browser via an Asyncify sleep, and presentation happens in the same rAF-driven loop. Kernel
   synchronization primitives that currently block (wait on event/semaphore) become scheduler
   switches, which the HLE kernel already models; anything that truly spins on another host
   thread must be found and converted (audit: `k_wait_*` callers, the audio callback).
2. **vsgen background compile threads** (`pica_vsgen.c`, `pipe_worker` in pica_vk.c): replaced by
   WebGPU's native async compilation - `wgpuDeviceCreateShaderModule` returns immediately and
   validation happens in the GPU process; `wgpuDeviceCreateRenderPipelineAsync` completes on a
   callback. The existing "draw with the interpreter until the module is ready" pattern maps
   one-to-one. This is strictly nicer than the pthread version.
3. **Readback fences** (`wb_complete`, `rb_harvest`): become `wgpuBufferMapAsync` callbacks.
   Where the Vulkan code completes a readback before a guest-visible write, the WebGPU backend
   either (a) defers the write to the callback (frame-late, fine for scanout), or (b) Asyncify-
   sleeps until the map resolves (required where `pica_vk_sync_range` semantics are synchronous,
   e.g. the CPU reading a render target). Case (b) must be rare or frame rate suffers; audit the
   `sync_range` call sites during M1.

Other API-shape notes:
- Ring buffers + `vkCmdUpdateBuffer`-style uploads -> `wgpuQueueWriteBuffer` (fine-grained, no
  mapping needed) for small dynamic data (UBOs, LUTs, vertex rings); staging buffers for textures.
- Descriptor sets -> bind groups; one bind group layout mirroring `dsl` (uniform ring + LUT
  texture + program buffer + 3 texture units). Pipeline cache (`pwr_pipelines.bin`) and shader
  seed cache (`pwr_shaders.bin`) become IDBFS files; the async pipeline API replaces
  `VK_PIPELINE_CREATE` worker threads.
- Dynamic rendering (`vk_rp.c` is already the Vulkan 1.3 dynamic-rendering path) -> WebGPU render
  passes are natively "dynamic"; the `vk_rp` compatibility layer is simply not needed.
- Depth: PICA clips z to [-w, 0] and the code negates z for Vulkan's [0, w]; WebGPU uses [0, w]
  like Vulkan, so the existing convention carries over unchanged.
- 16-bit per-mip texture formats / tiled PICA formats: decoded on CPU as today (`pica_texel`),
  uploaded as RGBA8. ETC1/ETC1A4 stay CPU-decoded (WebGPU BC/ETC2 compressed formats do not
  include ETC1; keep the existing decode path).
- Canvas presentation: `wgpuInstanceCreateSurface` from the Emscripten canvas selector,
  `wgpuSurfaceGetCurrentTexture` per frame, top/bottom screen composited with the `present`
  pipeline (WGSL port), respecting the existing layout options at a basic level (stacked/side/
  large) only in M3+.

## Milestones

- **M0 (this branch):** design doc + `pica_wgpu.c` scaffold + fork. No build.
- **M1 - first frame (desktop wgpu-native):** `pica_wgpu.c` implementing the `pica_vk_*` interface
  against webgpu.h: device init, Surf cache with RGBA8 targets, the fixed seed pipelines
  (naga-translated `pica.vert`/`pica.frag`/`present.*`), immediate-mode draws only, CPU-shaded
  vertices (the existing `vs_run` path - no vsgen yet), synchronous-enough readback for scanout.
  Success: the title screen renders one real frame on desktop through wgpu-native. This de-risks
  the interface mapping before any browser work.
- **M2 - GPU vertex shaders:** WGSL emitter for vsgen + async pipeline creation + LUT/program
  upload rings; game scenes render on desktop wgpu-native.
- **M3 - browser:** Emscripten target, `video_web.c` canvas presentation, Asyncify restructure,
  IDBFS saves, input (keyboard/gamepad API), audio via WebAudio (SDL2-audio under Emscripten).
  Target: local use in Ash's own browser only (steering, 2026-12-10) - serve locally; a surge static deploy stays optional. Single-threaded confirmed (no SAB) so no COOP/COEP needed.
- **M4 (optional):** texture packs, FSR upscale pass in WGSL, layout options, save export UI.

## Dependencies (all base-tier adoption, permissive licences)

- webgpu.h API; desktop dev via wgpu-native (Mozilla, MIT/Apache) or Dawn (Google, Apache-2.0)
- naga CLI (Rust gfx-rs, MIT/Apache) at build time for seed-shader translation
- Emscripten (MIT) for the browser build
- No new runtime dependencies in the browser beyond what Emscripten provides.

## Open risks (to revisit at each milestone)

1. Asyncify performance and stack-size behaviour with the recompiled module (large generated
   functions) - worst case, the guest scheduler needs explicit yield points instead.
2. Synchronous-readback sites (`pica_vk_sync_range` from gsp.c) that cannot tolerate a frame of
   latency - need the audit in M1; if frequent, the whole sync model needs rethinking.
3. WGSL expressiveness for the vsgen dispatcher pattern (switch(pc) with a call stack) - WGSL has
   no goto; the structured emitter covers most shaders, but the basic-block dispatcher needs
   loop/switch lowering, which WGSL supports. Validated in M2 on real game shaders.
4. Mobile browser performance is explicitly not a goal; desktop Chrome/Edge/Safari(TP) first.
