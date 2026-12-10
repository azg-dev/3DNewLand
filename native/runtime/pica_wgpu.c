/* PICA200 renderer on WebGPU (webgpu.h): a third implementation of the pica_vk_* interface
 * (gpu.h, pica_int.h) after pica_vk.c (Vulkan) and pica_gl.c (OpenGL). See docs/WEBGPU_PORT.md.
 *
 * Milestone M1 scope (first real frame on desktop wgpu-native):
 *   - device/surface init through webgpu.h (wgpu-native on desktop; the browser's Dawn later)
 *   - Surf cache with RGBA8 color + D24S8-equivalent depth targets (see "depth" below)
 *   - the fixed seed pipelines only: WGSL translations of shaders/pica.vert + pica.frag
 *     (naga at build time) + present.* for scanout
 *   - immediate-mode draws with CPU-shaded vertices (vs_run in pica_sw.c; no vsgen yet)
 *   - scanout readback one frame late (rb_harvest analogue) - good enough for the title screen
 *
 * NOT in M1: vsgen WGSL emission (M2), async pipeline creation (M2), Emscripten/canvas/Asyncify
 * (M3), texture packs, FSR, layouts beyond stacked.
 *
 * This file is a scaffold: it is not in CMakeLists yet. PWR_RENDERER=wgpu selects it once wired.
 * GPL-2.0, as the rest of the runtime. Upstream: gminustwo/3DNewLand.
 */
#include "pica_int.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/html5.h>
#endif
#include <webgpu/webgpu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define R(i) pica_regs[i]

/* ---------------- device ---------------- */
/* One device, one queue, no bundles. The Vulkan file's command-buffer parts (MAX_PARTS) exist to
 * split submits; WebGPU command encoders are cheap, so a pass is ended and a new encoder started
 * wherever pica_vk.c would kick. */
static WGPUInstance inst;
static WGPUAdapter adapter;
static WGPUDevice dev;
static WGPUQueue queue;
static int state = -1;   /* -1 unknown, 0 off, 1 on (same convention as pica_vk.c) */

/* ---------------- shaders (seed, WGSL) ---------------- */
/* Generated at build time by naga from the GLSL originals (docs/WEBGPU_PORT.md "GLSL -> WGSL").
 * Until the CMake step exists, M1 development can paste the naga output here. The hand-written
 * set is small (pica.vert/frag, present.vert/frag); the runtime-generated vertex shaders are M2's
 * pica_vsgen_wgsl emitter, which plugs in at draw_pkey's module lookup. */
static const char pica_vert_wgsl[] = "";   /* TODO(M1): naga shaders/pica.vert -> WGSL */
static const char pica_frag_wgsl[] = "";   /* TODO(M1): naga shaders/pica.frag -> WGSL */
static WGPUShaderModule vs_mod, fs_mod;

/* ---------------- memory / upload rings ---------------- */
/* pica_vk.c's Ring + vkCmdUpdateBuffer becomes wgpuQueueWriteBuffer for the small dynamic data
 * (uniforms, light/fog LUTs, shader program words, CPU-shaded vertices). Texture uploads use a
 * per-batch staging buffer + queue.writeTexture. No persistently-mapped rings: WebGPU's write
 * path goes through the queue's own staging, which matches how often these change per batch. */
static WGPUBuffer ubuf;        /* VS/FS uniforms: pica_vk.c UBO_SIZE 2304 + VS_UBO_SIZE 2048 */
static WGPUBuffer lut_buf;     /* light_lut + fog_lut, uploaded when light_lut_version bumps */
static WGPUBuffer prog_buf;    /* pica_vs_prog words, uploaded when pica_vs_version bumps */
static uint32_t lut_uploaded_version = 0xFFFFFFFFu, prog_uploaded_version = 0xFFFFFFFFu;

/* ---------------- render targets ---------------- */
/* Surf cache as in pica_vk.c (MAX_SURF 64, keyed by guest addr/w/h/fmt, hash-checked against
 * guest memory, detiled on upload/writeback). Depth: PICA's D24S8 maps to
 * WGPUTextureFormat_Depth24PlusStencil8; the Vulkan file's depth_blit fallback (copy through a
 * 1x nearest blit when the format cannot be blitted) should be unneeded - WebGPU guarantees
 * copies into/out of depth24plus only via writeBuffer of the depth aspect, so keep pica_vk.c's
 * "depth written back from a 1x copy" path and validate on real hardware in M1. */
#define MAX_SURF 64
typedef struct {
    uint32_t addr, w, h; int fmt, depth;
    WGPUTexture tex; WGPUTextureView view;
    uint64_t hash; uint32_t hgen;
    int synced, wb_pending;         /* wb_pending: a mapAsync readback is in flight */
} Surf;
static Surf surfs[MAX_SURF]; static int nsurf;
static Surf *cur_c, *cur_d;

/* ---------------- readback (mapAsync, one frame late) ---------------- */
/* Vulkan fences + ring readback become wgpuBufferMapAsync callbacks. Scanout tolerates the
 * frame of latency (rb_harvest keeps the last complete frame per framebuffer address).
 * pica_vk_sync_range's synchronous semantics do NOT tolerate it: those sites get an Asyncify
 * sleep in the browser build (M3) or a blocking wait-poll loop on desktop wgpu-native (M1:
 * wgpuDevicePoll in a loop until the map callback fires - correct and simple on desktop). */
typedef struct { Surf *s; WGPUBuffer dst; uint8_t *guest; uint32_t size; } ReadReq;
static void on_map(WGPUMapAsyncStatus status, void *userdata) {
    ReadReq *r = userdata;
    if (status == WGPUMapAsyncStatus_Success) {
        const uint8_t *p = wgpuBufferGetConstMappedRange(r->dst, 0, r->size);
        /* surf_detile equivalent: unpack the target's guest format into g_mem + s->addr */
        (void)p;   /* TODO(M1): call the detile/writeback helper ported from pica_vk.c */
        wgpuBufferUnmap(r->dst);
    }
    r->s->wb_pending = 0;
    free(r);
}

/* ---------------- draws ---------------- */
/* One render pass per (color, depth) target pair, as begin_rendering/end_rendering in pica_vk.c.
 * Pipelines keyed by a packed state word (blend/depth/stencil/logic-cmask via pica_logic_cmask,
 * texture-unit enables via pica_sc_texen, lighting via pica_sc_light folded into WGSL overrides -
 * the same specialization scheme as pica_vk.c's PKey). M1 builds pipelines synchronously
 * (wgpuDeviceCreateRenderPipeline); M2 moves to ...Async with the vs_run interpreter as the
 * bridge, replacing pica_vk.c's pipe_worker pthreads. */
void pica_wgpu_draw(const Vtx *vcache, const uint32_t *vlist_index, const uint32_t *vlist_slot,
                    uint32_t nvlist, const uint32_t *slots, uint32_t n, int topo) {
    (void)vlist_index; (void)vlist_slot; (void)nvlist; (void)slots; (void)n; (void)topo;
    /* TODO(M1): ensure pass open for the draw's targets (surf_get), refresh uniforms/LUTs,
     * upload the CPU-shaded vertices (vcache != NULL) or the attribute words (GPU path is M2),
     * bind pipeline + bind groups, draw. */
    if (!vcache) return;   /* M1 shades on the CPU; the GPU vertex path arrives with vsgen-wgsl */
}

void pica_wgpu_flush(void) {
    /* TODO(M1): end the open pass, end the encoder, wgpuQueueSubmit. The Vulkan file's
     * fence-per-part tracking is replaced by wgpuQueueOnSubmittedWorkDone where a writeback
     * ordering guarantee is needed. */
}

/* ---------------- gsp-facing entry points (the gpu.h interface) ---------------- */
void pica_wgpu_filled(uint32_t start, uint32_t end, uint32_t value, uint32_t width) {
    (void)start; (void)end; (void)value; (void)width;
    /* TODO(M1): MemoryFill into a target: the Vulkan file's fill_hash path (a draw of a solid
     * quad through the same pipeline, since WebGPU has no vkCmdFillBuffer-into-image either). */
}

int pica_wgpu_display_transfer(uint32_t in, uint32_t out, uint32_t in_dim, uint32_t out_dim, uint32_t flags) {
    (void)in; (void)out; (void)in_dim; (void)out_dim; (void)flags;
    /* TODO(M1): keep the internal-resolution image of a display target (the scans[] cache in
     * pica_vk.c) so video_web.c's present pass can sample it. */
    return 0;
}

int pica_wgpu_texture_copy(uint32_t in, uint32_t out, uint32_t size, uint32_t in_line, uint32_t out_line) {
    (void)in; (void)out; (void)size; (void)in_line; (void)out_line;
    return 0;   /* M2: the alias/CopyAlias path of pica_vk.c (target <-> texture at internal res) */
}

int pica_wgpu_transfer_gpu(uint32_t in, uint32_t out, uint32_t in_dim, uint32_t out_dim, uint32_t flags) {
    (void)in; (void)out; (void)in_dim; (void)out_dim; (void)flags;
    return 0;   /* M2: display-transfer-on-GPU (bloom chain inputs, pica_vk.c bloom_out_note) */
}

void pica_wgpu_sync_range(uint32_t start, uint32_t end) { (void)start; (void)end; /* TODO(M1): wb_complete_range analogue - schedule mapAsync readbacks for the targets in [start, end) */ }
void pica_wgpu_sync_all(void) { pica_wgpu_sync_range(0, 0xFFFFFFFFu); }
void pica_wgpu_sync_ready(void) { /* desktop M1: wgpuDevicePoll until no wb_pending */ }
void pica_wgpu_discard_range(uint32_t start, uint32_t end) { (void)start; (void)end; }
void pica_wgpu_alias_discard(uint32_t start, uint32_t end) { (void)start; (void)end; }
void pica_wgpu_gx_reads(uint32_t start, uint32_t end) { (void)start; (void)end; }
void pica_wgpu_scanout_invalidate(uint32_t start, uint32_t end) { (void)start; (void)end; }

int pica_wgpu_bottom_pixels(uint32_t addr, uint8_t *out) { (void)addr; (void)out; return 0; }
void pica_wgpu_quality(int resolution, int aniso) { (void)resolution; (void)aniso; /* M1: 1x only */ }

int pica_wgpu_enabled(void) { return state == 1; }
int pica_wgpu_gpu_vs(void) { return 0; }      /* M1: CPU vertex shading only */
int pica_wgpu_vs_ready(void) { return 0; }    /* ...so a draw's GPU shader is never "ready" yet */

/* ---------------- init ---------------- */
static int init(void) {
    /* TODO(M1): wgpuCreateInstance -> requestAdapter -> requestDevice (required limits: the
     * UBO ring wants maxUniformBufferBindingSize >= 2304, fine by default; no features needed -
     * keep the base limit set so the browser build stays portable). Create the fixed buffers,
     * the seed shader modules (naga output above), and the two fixed pipelines.
     * Failure path mirrors pica_vk.c's init: log why, state = 0, caller falls back to pica_sw. */
    state = 0;
    return 0;
}
