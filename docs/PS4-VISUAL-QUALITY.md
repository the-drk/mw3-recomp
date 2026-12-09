# PS4 Pro visual-quality pass

This branch starts a conservative, testable visual-quality pass for Modern Warfare 3.
The target is a sharper image and cleaner shadow detail, taking visual cues from
Modern Warfare 2 Campaign Remastered without changing MW3's art direction or
assuming that the PS4 Pro has spare GPU time.

## What is enabled now

The preset at `presets/ps4-pro-visual.env` uses renderer controls that already
exist in this repository:

| Setting | Effect | Trade-off |
|---|---|---|
| `MW2_ANISOTROPY=16` | Raises the minimum anisotropic filtering request for mipmapped materials. This is most visible on roads, floors, terrain and surfaces viewed at a shallow angle. | More texture-sampling work. Textures without mip chains, including UI, are not affected. |
| `MW2_SHADOWS=1` | Keeps the title's sun-shadow rendering enabled. | Shadow passes cost CPU and GPU time. |
| `MW2_SHADOW_SCALE=2` | Doubles shadow-map width and height. | Four times as many shadow-map texels; this is experimental on PS4 Pro. |
| `MW2_FPS_LIMIT=30` | Keeps the target at the console's 30 FPS cadence. | Does not guarantee that every frame meets 33.3 ms. |

The anisotropy control is implemented in `runtime/texture_filtering.cpp` and
applied when Vulkan samplers are created in
`runtime/gpu/vulkan/texture_cache.cpp`. The shadow scaling path is described
in [rendering.md](../docs/rendering.md#the-shadow-maps-scale) and implemented by
`runtime/shadow_resolution.cpp`.

## Applying the preset

Copy the contents of `presets/ps4-pro-visual.env` into the `.env` file beside
the game executable, or append the four settings to the existing file. Do not
replace unrelated settings such as game paths, controller options or logging
configuration.

For the first test, use the same campaign checkpoint and camera view as the
baseline. Compare:

1. Default settings.
2. Anisotropy only (`MW2_ANISOTROPY=16`).
3. Anisotropy plus shadows (`MW2_SHADOWS=1`).
4. The complete preset, including `MW2_SHADOW_SCALE=2`.

If the complete preset misses the 33.3 ms frame budget, change
`MW2_SHADOW_SCALE=2` to `1` first. If it still misses the budget, compare with
`MW2_SHADOWS=0`. Keep the highest-quality combination that sustains the
target, not simply the largest values.

## Higher-resolution texture replacements

The existing replacement system can substitute selected 2D textures without
changing the game's asset files. It is suitable for a curated pack of weapon,
uniform, signage and environment textures.

The workflow is documented in [textures.md](../docs/textures.md#texture-replacement-skins):

1. Dump textures from the player's own game data with `MW2_DUMP_TEXTURES=<dir>`.
2. Identify a texture from the generated PNGs and `textures.txt`.
3. Upscale or edit the image while preserving its original key filename.
4. Put the PNG in the game's `replace/` directory (or the directory named by
   `MW2_TEXTURE_REPLACE`).
5. Re-test the same scene and watch texture memory use.

The current replacement path creates a full mip chain and supports 2D images.
It does not replace cube maps, arrays or volumes, and the documented dump path
does not yet decode DXN normal maps. Replacements also consume the normal
texture budget. Do not ship a blanket 4K pack: start with a small, high-impact
selection and measure memory and frame time.

Only distribute replacement tools and instructions unless the rights holder
has authorised redistribution of the resulting game-derived assets.

## What this does not implement yet

This first pass deliberately does **not** claim to add:

- Screen-space ambient occlusion (SSAO/GTAO).
- Screen-space reflections (SSR).
- New physically based material response or relighting.
- New contact-shadow or volumetric-lighting passes.
- AI texture upscaling inside the runtime.

Those require new shader or render-pass work and must be developed against
MW3's actual shader inputs and render targets. Reusing MW2 Remastered assets or
blindly injecting its shaders is not a safe shortcut: the games' material,
lighting and asset pipelines are not interchangeable.

## Acceptance test

A visual change is accepted only after:

- It boots and renders correctly on the target PS4 Pro.
- The same route/checkpoint is compared with the baseline.
- Median, p95, p99 and maximum frame times are recorded.
- p95 stays at or below 33.3 ms for the 30 FPS target, with p99 and maximum
  reported rather than hidden.
- No texture corruption, missing mip levels, shadow artefacts or sustained
  memory growth is observed.

This branch provides an existing-feature preset and a texture-replacement
workflow. It is not evidence that new lighting effects have been implemented
or that the preset has been validated on PS4 Pro hardware.
