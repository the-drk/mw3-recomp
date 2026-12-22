# Playing on PS4

## You need

- A PS4 able to install homebrew packages. Testing so far is on PS4 Pro.
- The latest alpha `.pkg` from [Releases](https://github.com/the-drk/mw3-recomp/releases).
- Your own extracted, supported **Xbox 360 Modern Warfare 3 (2011)** game files.
  PS3, PC and remastered game files are not substitutes.

## Install

1. Back up any existing saves in `/data/mw3-ps4/saves/`.
2. Install the `.pkg` on your PS4.
3. Either:
   - **ISO (automatic):** Copy your supported Xbox 360 MW3 `.iso` directly into
     `/data/mw3-ps4/`. On launch, the package detects the `.iso`, validates
     `default.xex`, and extracts the game files into `/data/mw3-ps4/game/`
     automatically. Progress is written to `/data/mw3-ps4/boot-trace.log`.
     Interrupted extractions resume on the next launch.
   - **Extracted files:** Transfer the game files to `/data/mw3-ps4/game/`
     using your usual file-transfer tool. `default.xex` must be directly inside
     that folder, not another subfolder. Keep the extracted game's folder
     structure intact.
4. Launch **COD MW3**.

Updates replace earlier boot-test packages (title ID `MWBT00001`). Existing
game files and saves are retained. The alpha has no play timer; close through the
PS4 home screen.

## Controls

### 00.37 visual and weapon-audio experiments

Default8x filtering/45% sharpening plus restrained display grading. Shadow2x
and gunshot processing are opt-in with `enhanced-shadows` and
`enhanced-weapon-audio` empty markers in `/data/mw3-ps4/` (restart required).
Texture replacement/capture and exact rollback controls are documented in
[visual-quality experiments](PS4-VISUAL-QUALITY.md). No new texture pack or
scene-lighting overhaul is included. Preserve caches and compare one effect
at a time on the same route.

### 00.36 remastered-inspired clarity comparison

The first visual test retains the approved00.35 performance changes and adds
4x minimum anisotropic filtering plus35% presentation sharpening by default.
Create `/data/mw3-ps4/disable-remastered-style` and restart for baseline visuals.
Keep caches. See [visual-quality testing and limitations](PS4-VISUAL-QUALITY.md)
for configuration, same-scene comparison and what is not implemented.

### 00.35 performance comparison build

00.35 selectively ports the `claude/render-stall-fix` branch's deferred
render-target clear waits and adds timing for setup waits and target/resolve
replacement. Keep the Alpha 2 cache and all normal controller features. No new
markers required. Replay the same checkpoint/route for at least5 minutes and
send both logs, noting near-freezes separately from sustained FPS. Renderer
quality settings are unchanged; this is not a confirmed fix until tested.
See [branch review and visual feasibility](PS4-BRANCH-REVIEW.md).

| PS4 | Game |
|---|---|
| OPTIONS | Start |
| Touchpad click | Back |
| Cross / Circle / Square / Triangle | A / B / X / Y |

Other controls follow the game's controller layout. Alpha 2 includes DualShock 4
rumble, health-reactive lights, real reload-speaker audio and a render FPS counter.

### Alpha 2 / 00.34: no enable markers required

Reload audio is now enabled by default. You do **not** need the old empty
`test-reload-speaker` file; it is ignored and may be removed. To opt out for
troubleshooting, create `/data/mw3-ps4/disable-reload-speaker` and restart.
Remove it and restart to restore reload audio. Normal TV/headphone audio remains
unchanged. Speaker output failure disables the speaker until restart; automatic
reconnection is not yet supported. Radio dialogue routing is not implemented.

Remove `trace-reload-voices`, `trace-radio-voices` and `test-controller-speaker`
unless intentionally collecting diagnostics. Keep existing caches when updating.
The versioned test notes below describe historical builds, not current enable
requirements. See [Alpha 2 release notes](RELEASE-ALPHA-2.md).

Test build 00.21 also experiments with dim, mission-themed controller lights.
To disable these, create an empty file named `disable-lightbar` in
`/data/mw3-ps4/` and restart the game. Remove it and restart to enable again.
Radio dialogue through the controller speaker is not available yet.

Test build 00.22 disables detailed draw profiling by default and reduces
repeated constant-table preparation. It is a performance test, not a verified
60 FPS fix. Leave `/data/mw3-ps4/cache/` intact. For a useful comparison, replay
the same checkpoint and route as 00.19 and keep the new logs.

Test build 00.23 uses player health for the controller light during gameplay:
green at full health, yellow around half health, and red at critical health.
Colours blend between those levels, reacting quickly to damage and more gently
to healing. Without a fresh health reading, the mission colour returns. The
same `disable-lightbar` file disables all game-controlled lighting.

Test build 00.33 targets pipeline-cache save stalls while preserving the
hardware-confirmed all-weapon reload playback from 00.32. Keep your existing
cache and speaker marker; no new marker is required. PS4's unbudgeted Vulkan
cache is snapshotted at most once per minute during play, instead of every
10 seconds; allocation and disk writing no longer hold the pipeline-creation
lock. A clean shutdown still saves. An abrupt exit may lose up to about a
minute of newly compiled driver-cache entries (recorded shaders/pipelines
continue to save on their existing schedule).

Replay the same section for at least 5 minutes and send both logs. Report
whether near-freezes are reduced, plus the usual sustained FPS. New logs show
`PS4 cache saved` snapshot/total duration and creation-lock waits >=100ms.
This targets evidenced cache contention, not every possible frame drop.

Test build 00.32 expands the speaker experiment beyond AK-47 to player weapon
reload aliases (`weap_*_plr` on reload2d/channel 24), excluding raise/lower,
switch, pickup/drop, fire and melee names. NPC channel 23 remains excluded.
Mono/stereo XMA at 24/32/44.1/48 kHz is supported (stereo downmixed).
The old 96-stage-per-launch cap is removed: slots are safely generation-checked
and reused. Unrecognised alias conventions or sounds on other channels can
still be omitted; every weapon has not yet been verified on hardware.

Keep `test-reload-speaker` enabled; remove `trace-reload-voices` and
`trace-radio-voices`, then restart. Test several weapon types, including MK14,
pistol, SMG and a shotgun if available; also switch weapons without reloading
to check no raise sound leaks through. Normal TV audio stays unchanged.

00.32 also decouples playback from broad discovery tracing and reduces speaker
worker clock/queue checks from per-sample to per-block/chunk. These remove
avoidable overhead, not a proven fix for all freezes. Renderer/performance
settings and heap safeguards/profiling remain unchanged. Compare the same
mission section/cache with 00.31, send both logs and note whether freezes occur
while reloading or also away from reloads. For an audio-path A/B, remove only
`test-reload-speaker` and restart; restore it and restart to re-enable.

Test build 00.31 adds the first opt-in **real AK-47 reload speaker** experiment.
Place the empty `test-reload-speaker` marker in `/data/mw3-ps4/` and restart.
Keep TV audio on; reload 3–5 times and report whether the DS4 plays the actual
magazine/chamber sounds, and whether timing/volume is acceptable. Send both
logs. Remove `trace-reload-voices` and `trace-radio-voices` to avoid broad
discovery logging. Startup tones are suppressed while this test is enabled.
Output is deliberately quiet. At most 96 reload stages are selected per launch;
restart to reset. Remove `test-reload-speaker` and restart to disable. Output
errors disable the speaker test until restart; automatic reconnection is not
implemented. Normal MAIN audio is never suppressed. This is not radio routing.

Test build 00.30 follows the four captured AK-47 reload stages to XMA input
contexts. Keep the same `trace-reload-voices` marker and reload 3–5 times.
It records native buffer/creation scalars and exact input address/size matches
with decoder rate/channels. **Still no controller reload playback.** The four
reload stages have a separate budget so NPC AK-47 gunfire cannot exhaust it.
Send both logs; keep cache intact. MAIN audio and renderer/input are unchanged.

Test build 00.29 fixes blind spots in 00.28's reload discovery. Use the same
`trace-reload-voices` marker, restart, and fire/reload the AK-47 3–5 times.
It samples eight starts per channel independently of sound names, plus up to
96 case-insensitive weapon/reload matches, and reports initial hook entries
and address rejections. Send both logs. This is still discovery, **not DS4
reload playback**; normal audio, renderer, health lighting and rumble are unchanged.

Test build 00.28 adds reload-specific discovery to make the real-audio test
repeatable. **It does not yet play reload audio on the DS4.** Put the supplied
empty `trace-reload-voices` file in `/data/mw3-ps4/`, restart, then fire/reload
several times in a quiet section. Send both logs and the weapon/mission name.
Names containing reload/magout/magin are candidates, not proof of player
ownership. At most 96 matching starts are recorded per launch. Keep the cache;
remove `trace-radio-voices` to avoid unnecessary dialogue logging. Remove the
reload marker and restart to disable. Normal game audio is unchanged.

Test build 00.27 adds opt-in dialogue voice discovery, not radio playback.
Extract the supplied marker ZIP and copy `trace-radio-voices` directly into
`/data/mw3-ps4/`. Restart, load a section with radio dialogue, play a short
section, and send both logs plus the mission/dialogue heard. Trace budgets
are limited to 64 starts per candidate channel per launch. Delete the marker
and restart to disable; normal dialogue is never muted/diverted. Renderer,
memory settings, health light and rumble remain at the 00.25 baseline.
The old `trace-radio-channels` marker is unused. The confirmed 00.26 speaker
test is retained but its `test-controller-speaker` marker can be removed.

Test build 00.26 keeps 00.25's renderer/memory/health-light settings and adds a
repaired, opt-in controller-speaker diagnostic. **Radio routing is not yet
implemented.** Keep the empty `test-controller-speaker` file in
`/data/mw3-ps4/` to request two quiet, short tones during startup (a two-second
delay after player lookup). No new marker is required. The log now reports
marker detection even when disabled, worker creation, UserService/player
lookup, PADSPK open, volume, output, drain and close. Report controller/TV/
neither and send both logs, even if nothing is heard. Do not sharply increase
volume. Delete the marker and restart to disable. `trace-radio-channels` is
still unused; all dialogue stays on normal audio. Keep the cache intact.

Test build 00.25 returns to the 00.19 renderer, memory and main-audio baseline,
while keeping the working health-based controller light and rumble. Later
profiling/constant-table experiments and radio diagnostics are removed. The
old `test-controller-speaker`, `trace-radio-channels` and `enable-draw-profile`
files have no effect in 00.25 and may be deleted. Keep the cache intact.
Restored hardware performance still needs confirmation.

Test build 00.24 added optional radio-audio research diagnostics, **not radio
playback**. Normal audio is unchanged. To help test, create these empty files
in `/data/mw3-ps4/` before launching:

- `test-controller-speaker`: requests a very quiet, short test beep once per
  launch. Report whether it comes from the controller, TV, or neither.
- `trace-radio-channels`: logs the game's sound-channel names. Play a short
  section containing radio dialogue and share the new logs.

Remove both files and restart to disable the diagnostics. Do not turn your
speaker volume up sharply if the beep is inaudible. Radio dialogue is still
played normally through the main output.

## Before reporting a problem

This is an early campaign alpha. Occasional frame drops remain; later missions
are not fully tested. Keep `/data/mw3-ps4/cache/` between runs so the game can
reuse compiled shaders. Do not share these generated caches.

Copy `mw3-boot.log`, `boot-trace.log`, and `crash.log` (if present) from
`/data/mw3-ps4/` **before launching again**. Include your console model,
firmware, mission and a short description. Redact personal information and
never upload the original game files.

Advanced compatibility and performance notes: [developer guide](PS4-DEVELOPMENT.md).
