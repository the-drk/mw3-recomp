# PS4 branch review — 00.35

Reviewed against Alpha 2 (`1d9cab0b`):

| Branch / reviewed tip | Assessment |
|---|---|
| `claude/render-stall-fix` / `988b37fb` | Useful implementation. Selectively ported into 00.35: defer new-target clear fence waits until setup-buffer reuse; never wait with queue mutex held; time full GPU retirement and log target/resolve growth. |
| `perf/ps4-stall-attribution` / `8ab47974` | Useful measurement plan only; no runtime changes. Per-frame attribution, texture-worker matrix and bounded scratch-pool experiments remain future work, not implemented fixes. |
| `visual/ps4-remastered-style` / `f97361d7` | Documentation and preset only, not remastered lighting or new assets. Keep separate from the performance baseline. |

## New hardware evidence

Alpha 2 logs show full cache saves taking867–2373ms total, but creation-lock
snapshot holds only52–61ms. Pipeline standing time stays almost flat during
the649ms frame in the window ending50.923s. Another718.7ms frame occurs in the
window ending81.506s; GPU wait time grows about652ms by85.923s. EnsureTarget
dominates many sample windows. This supports investigating target/setup waits;
it does not prove a single cause for all freezes. The long ~29FPS stretch is
also distinct from isolated near-freezes. These are different runs/routes, not
a controlled numerical performance comparison.

## 00.35 implementation and limitations

The original ClearNewTarget submits to the graphics queue and immediately waits
for its fence while holding QueueMutex. The port keeps its clear/layout
barriers, submits on that same queue, and records a pending flag. The fence is
waited before setup-buffer reuse, outside QueueMutex. Diagnostic image dumps
also wait before reusing the buffer. Queue barriers still order future target
use; no images or command buffers are recycled before completion. Consecutive
new targets can still incur a wait. Target-growth full-device waits are retained
for resource lifetime safety and timed when >=20ms. Submission/reset errors use
the renderer's Vulkan error reporting (device loss invokes the registered end
handler); a failed submit is not marked pending. Generic allocation/submission
failure recovery is not redesigned here. No rendering quality, cache policy or
memory-budget changes in this test.

## Can we add remastered-inspired visuals?

Yes, incrementally, but this branch is not a lighting overhaul:

- **Sharper sampling:** the existing anisotropy control can improve oblique
  surfaces without changing texture assets. Benchmark2x/4x before16x on PS4.
  Filtering is not new texture detail.
- **Sharper assets:** the existing 2D texture-replacement path is a starting
  point for a small curated pack made from legally usable/user-supplied assets.
  Verify PNG loading, mip generation, PS4 paths, memory and frame times before
  shipping. No replacement pack is supplied by this branch.
- **Shadows:** scale2 doubles each dimension, quadrupling shadow-map texels.
  Do not enable it by default while gameplay is already missing frame budgets.
- **Modern lighting:** SSAO/GTAO, new material response, relighting and volumetric
  effects need actual render-pass/shader development against MW3 depth/normal/
  material data. They cannot be obtained by copying MW2 Remastered shaders or
  adding environment-variable names. No such effects are implemented here.

The proposed preset's30FPS setting is a target, not a guarantee or a description
of current PS4 defaults. The preset's installation path also needs correction:
PS4 boot calls mw2::Run with argc3; install::Folder returns an empty path for
that launch, so settings::Load reads `.env` relative to the boot working
directory, `/data/mw3-ps4/`, not beside eboot. A separate opt-in, PS4-specific
quality experiment should follow
stutter validation, with identical checkpoint/camera before/after images and
frame-time/memory measurements. Do not merge visual defaults into00.35.
