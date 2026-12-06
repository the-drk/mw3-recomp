# PS4 developer notes

Player instructions: [PS4-SETUP.md](PS4-SETUP.md).

## Build and architecture

- [Port bring-up, toolchain and CI](PS4.md): OpenOrbis, clang 21, libc++, Mesa
  RADV and the pinned [kit fork](https://github.com/the-drk/ps4-kit).
- The local game target selects `MW3_PS4_BOOT=ON` and `MW3_PS4_RENDER=ON`.
  Original XEX and generated PPC translation units stay outside public CI.
- Heavy public dependencies build in GitHub Actions and export reusable
  artifacts; private incremental builds use two jobs.
- `MW3_PS4_RENDER=OFF` preserves a bounded headless diagnostic route.
- The rendering alpha is untimed. Its independent monitor logs progress but
  does not terminate the process. Exit uses the kit's shell-managed path.

## Compatibility and measurements

See [PS4-ALPHA.md](PS4-ALPHA.md) for the supported XEX hash, hardware validation,
cache paths, timing semantics and known gaps. The 30-minute test establishes
opening-mission play, not full-campaign completion or later-level compatibility.

Vulkan uses kit RADV/VideoOut, one in-order queue and no renderer IFUNC dispatch.
Controller input uses the initial signed-in player. AudioOut main output uses
the system user (`0xFF`), 48 kHz stereo float and 256-sample blocks, with a
bounded consumer queue separate from the guest mixer.

Persistent driver and recorded-shader caches are local to the console under
`/data/mw3-ps4/cache/`. Compare the same section cold versus warm before claiming
an improvement. Five-second cumulative timings overlap and include background
work in some categories: do not sum them as a frame-time breakdown. Presentation
flips are not necessarily unique gameplay FPS.

### Performance experiment (00.16)

This separate test package is not a replacement for the published alpha.
`MW2_SHADER_PREWARM_ALL=1` finishes the recorded pipeline set synchronously
before guest play. Startup can take longer; progress is logged as
`compiling shaders: ...%`. A first visit still compiles previously unseen
pipelines. Draw-skipping asynchronous compilation remains disabled.

The top-right `R ... FPS` bitmap panel samples successful renderer submissions,
not repeated VideoOut flips, simulation ticks, GPU completion, or verified
visual changes. Counts can lead GPU execution and include menus/loading.
It updates approximately once per second; the log reports session average
(total submissions divided by elapsed time) and min/max of the observed
sampling intervals, not instantaneous frame-time extremes or gameplay-only FPS.
Each presenter slot owns a coherent transfer buffer reused after its fence;
the panel uses no additional queue waits or font/shader pipelines.

Hardware performance, counter visibility and stable 60 FPS remain unverified.
Compare a warm replay of the same section, retaining the cache, and collect
fresh logs before another launch. Published 00.15 remains the fallback.

## Release provenance

The published `v0.1.0-alpha.1` tag remains at `b9e66ed6`, the source of the
00.14 runtime. Package **00.15** reuses that executable unchanged and applies
the icon and **COD MW3** package title using the artwork/repack procedure in
`a6475aba`. The tag was created before that packaging-only refresh; it is not
a complete snapshot of 00.15's packaging inputs. It has not been moved.

Current release asset: `MW3-PS4-Alpha-1-00.15.pkg` (51,707,904 bytes).
SHA-256, verified against GitHub's uploaded-asset digest:

```text
65c44fc978e99a8b64bc5fa86222ac40eb8c4e7bcded2d4cb5bb93528940e8e1
```

The release also carries a `.sha256` file. 00.14 and its checksum were removed
from release downloads. Asset availability alone is not hardware validation.
Future releases should use a new tag covering both runtime and packaging inputs,
rather than retargeting an already-published tag.

### Hardware reports and pending checks

- Tester confirmed save, shell close, relaunch and checkpoint resume.
- Repeat-visit logs confirm persistent cache load/save; tester reports smoother
  replay. About 13 minutes of logs contain zero VideoOut timeouts and zero
  dropped audio blocks at the last report. This does not establish stable 60 FPS.
- The tester ended that replay with PS4 Close Application. An end-of-log
  `EXE_DISCONNECTED` has no established cause and no reported unexpected error.

Still unverified:

- Install 00.15 and confirm the COD MW3 title/icon.
- Complete a mission transition.
- Controlled same-section cold/warm performance comparison.
- Confirm sustained audio and untimed gameplay beyond 30 minutes.

Keep these unverified until logs or tester reports establish the result.

## Asset-free diagnostics

Successful [ps4-kit-test workflows](https://github.com/the-drk/mw3-recomp/actions/workflows/ps4-kit-test.yml)
export kit, guest-memory, runtime and Vulkan-probe packages. These are not the
game. Logs are under `/data/ps4-kit/` for the kit test and `/data/mw3-ps4/` for
port diagnostics. Host memory/audio/input/timing regression tests require no
game inputs; backend and renderer compile checks run in CI.

## Artwork and packaging

`docs/media/ps4/icon0.png` is the package icon; `banner.png` is README artwork.
Recreate both on Windows with:

```powershell
powershell -ExecutionPolicy Bypass -File tools/ps4/create-artwork.ps1
```

The script draws original vector-like shapes and text locally with System.Drawing;
no gameplay screenshots or game textures are used. Package icon is 512×512 RGB PNG.
Copy it to `stage/sce_sys/icon0.png` before packaging. See
`tools/ps4/repack-alpha-artwork.sh` for the local repack procedure. It does not
change runtime code. Do not overwrite published release assets in place; publish
a new package version and keep the prior checksum available.
