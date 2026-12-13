# PS4 remastered-inspired visual experiments

## 00.37 — textures, shadows, display grade and player gunshot experiment

### 00.38 shadow-startup correction

Hardware logs confirm scale2, successful pipeline-cache load and renderer
initialisation, followed by51+ seconds of shader compilation before game reads
or swaps. PrewarmFromCache rebuilds every cached shader synchronously before its
pipeline progress log; scale2 selects a different translation/library variant.
No crash or allocation failure is recorded in the supplied55-second trace.

00.38 bypasses bulk startup shader/pipeline prewarm **only for PS4 shadow scale
greater than scene scale**, letting the normal demand-driven shader path load
what the game actually uses. It does not cancel a single slow driver compile or
guarantee hitch-free play: first-use compilation can stutter. Normal-shadow
prewarm remains unchanged. Enhanced shadows now use separate
`pipeline-shadow2.vkcache` and `shaders-shadow2.bin` files, leaving original
cache files intact. No cache deletion required. Shadow texel cost and visual
correctness still need hardware testing; this is a boot-path correction, not
proof that2x shadows are affordable. Audio settings/gain are unchanged after
user reported possible improvement with no distortion.

00.36 logs requested4x/35% and entered sharpening with no failure warning.
The effect is intrinsically subtle: no assets or scene lighting were replaced.
Its37 post-startup reporting windows average54.6 flips/s (40.6–60), worst frame
637.1ms; heap_live ends1477MiB at379s. This differs in route/length from00.35,
so is not proof of regression. EXE_DISCONNECTED is present in the game log;
the trace continues afterward, not an observed allocation crash.

00.37 retains00.35 scheduling/cache/memory safeguards and adds these separately
testable controls. It is **not a completed remaster**:

| Area | Implemented | Not claimed |
|---|---|---|
| Texture clarity |8x minimum anisotropy,45% RCAS; explicit PS4 replacement folder; bounded diagnostic capture; offline selected-colour2x resampling/detail tool | No curated pack or invented texture detail |
| Shadows | Existing renderer2x shadow maps exposed by opt-in marker;4x texel work | Not enabled by default; not proven affordable or artifact-free |
| Lighting appearance |20% display-space contrast/saturation grade in the same presentation pass; protected RCAS black/white divisions | Not new lights, SSAO, volumetrics, relighting or material response |
| Shooting audio | Opt-in conservative presence/attack processing of strictly matched player-shot XMA PCM, peak knee, no added delay | Not replacement recordings; not proven all-weapon coverage |

The grade affects HUD/text too. It is intentionally restrained, not a dramatic
brightness/saturation filter. `MW2_VISUAL_GRADE=0` disables it. It currently shares
the sharpening pass: `MW2_SHARPEN=0` bypasses both. A new log confirms successful
pipeline/view creation before recording the presentation pass.

### Markers (empty files under `/data/mw3-ps4/`, restart required)

- `disable-remastered-style`: forces anisotropy1, sharpening0, grade0 and shadow
  scale1. Does not disable separately installed replacements or weapon audio.
- `enhanced-shadows`: requests shadow scale2 while visual mode is enabled.
  Explicit `.env` MW2_SHADOW_SCALE wins. Remove marker and remove any explicit
  override to return to1. Test alone first; retain caches.
- `enhanced-weapon-audio`: enables experimental MAIN-only player gunshot DSP.
  `disable-weapon-audio` overrides it. `MW2_WEAPON_AUDIO=1` also opts in. Weapon
  classification requires `weap_*_plr` with `_fire_`/`_shot_`, excludes reload
  channels23/24 and reload/dry-fire/melee/switch names. Ambiguous buffer matches,
  recycled sources, stops and expired tickets fail closed. Logs must contain
  both `selected player shot` and `decoder confirmed` before claiming activation.
  No NPC/dialogue/music processing, system-volume changes or controller gunfire.
- `capture-textures`: diagnostic only; writes up to64 flat texture keys and32MiB
  raw RGBA payload per run under `texture-capture`. PNG overhead/list adds a
  little disk usage; captures may stutter. Remove after one checkpoint run.
  Existing captured files persist; repeated sessions can capture additional keys.

### Actual texture enhancement workflow

No asset pack is embedded. Copy the captured PNGs and textures.txt to PC for
inspection; **select colour/albedo only**, never normal/specular/masks, HUD or
fonts. Textures have content-key filenames, not material names, so automatic
classification is unsafe. For an explicitly selected16–512px texture:

```sh
clang++ -std=c++20 tools/ps4/enhance-texture.cpp runtime/png.cpp -o enhance-texture
./enhance-texture selected/0123456789abcdef.png output
```

The tool performs bounded-detail2x bilinear resampling, preserves interpolated
alpha, retains the content key and refuses existing output. This is not an AI
upscaler and does not create true detail absent from the source. Inspect at100%
and in-game; use original PNGs as a backup. Install a few approved outputs into
`/data/mw3-ps4/replace/` and restart. The renderer generates mip chains; decoded
replacement retention on PS4 is now capped32MiB (GPU texture budgets unchanged).
Start with only a handful: RGBA replacements cost more than block-compressed
originals. A32MiB decoded cache is not a bound on all temporary/GPU allocations.
Override MW2_TEXTURE_REPLACE to an empty directory to disable installed assets.

### Verification and remaining gates

Host ASan/UBSan tests cover profile selection, gunshot name exclusions, DSP
finite/bounded output, channel independence and original reload lifetime tests.
The offline tool is checked with a synthetic keyed PNG for2x dimensions,
original preservation and overwrite refusal. Generated sharpening/grade SPIR-V
is compile-checked against source. Hardware still must establish shadow quality,
audio alias coverage, actual sound quality and same-route frame/memory costs.

Send same-checkpoint screenshots and both logs for defaults, shadows alone and
weapon audio alone. For the texture pack, send a small selected capture set
(not game archives) so material suitability can be reviewed. Curated new assets
and genuine modern lighting remain incomplete pending that material/input work.

## 00.36 historical first clarity pass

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
