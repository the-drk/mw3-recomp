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
