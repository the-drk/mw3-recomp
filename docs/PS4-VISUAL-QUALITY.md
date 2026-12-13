# PS4 remastered-inspired clarity — 00.36

00.35 is the user-approved performance baseline. 00.36 is a first visual
comparison build, not a remaster or a lighting overhaul. All 00.35 scheduling,
cache, memory and controller changes are retained.

## Default clarity profile

- Minimum **4x anisotropic filtering** on mipmapped materials. Improves detail
  on roads, floors and terrain at shallow angles; not new texture resolution.
- **35% RCAS sharpening** in the existing presentation pass. PS4 uses the same
  presenter path as the generic Vulkan build. This replaces the final linear
  blit when supported; it needs dynamic rendering and falls back to the normal
  blit if pipeline/view creation fails. Look for `sharpen:` and any sharpening
  warnings in `mw3-boot.log` to verify it actually activated on hardware.
- Original lighting, shadow dimensions, rendering resolution and FPS target.
  No extra scene-sized intermediate images are allocated by this pass (image
  views, descriptors and a pipeline are created). GPU sampling cost still needs
  PS4 measurement; no performance improvement or cost-free upgrade is claimed.

Rumble, health-sensitive controller lighting, default-on all-weapon reload
speaker audio, TV audio, the minimal FPS counter and COD MW3 title are unchanged.

## Reversible comparison

To restore baseline visual controls **without reinstalling**, create an empty
file `/data/mw3-ps4/disable-remastered-style` and restart the game. It forces
anisotropy minimum 1 and sharpening 0, overriding conflicting `.env` values.
Remove that marker and restart to return to clarity mode. Do not delete caches.
This restores those two baseline settings, not a byte-identical 00.35 binary.

Alternatively add `MW2_REMASTERED_STYLE=0` to `/data/mw3-ps4/.env` and restart.
When enabled, explicit `MW2_ANISOTROPY` (1/2/4/8/16) and `MW2_SHARPEN` (0–100)
values in that file override the profile defaults. No preset needs to be copied
beside eboot. Boot logs report the selected mode and effective requested values.

Compare the exact checkpoint, camera angle and route in both modes:

1. Photograph a road/floor viewed obliquely, weapon edges and a dark interior.
2. Run the same five-minute route with warmed caches. Send both log files for
   each mode; note freezes separately from sustained FPS.
3. Check for bright outlines, shimmering, overly crisp HUD/text and dark-scene
   artifacts. Sharpening also affects the game's baked-in HUD, not just scenery.
4. Compare flip cadence, longest-frame windows and heap use. If performance or
   visuals regress, retain the baseline marker until the next experiment.

## Evidence and remaining work

The supplied 00.35 trace covers roughly344 seconds. Its33 post-startup flip
windows average58.4 flips/s (range51.7–60), with a worst reported gameplay frame
of462.8ms. These are reporting-window statistics, not a percentile calculation
or a guarantee of stable60FPS. The final heap_live sample is1218MiB; this short
run does not resolve the existing long-session allocation failure.

Modern ambient occlusion, volumetrics and material relighting remain future
renderer work requiring validated depth/normal/material inputs and PS4 timing.
No such effects, higher-resolution assets, MW2 Remastered assets or doubled
shadow maps are included in00.36. Validate this clarity pass before adding
lighting or texture-memory pressure to the approved baseline.
