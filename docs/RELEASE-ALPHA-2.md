# COD MW3 — Alpha 2 (00.34)

The second public PS4 campaign alpha, following **Alpha 1 / 00.15**. This release
brings the controller features developed and hardware-tested since the initial
release, plus the latest performance and memory work. It remains a **pre-release**.

## Install / update

1. Install **MW3-PS4-Alpha-2-00.34.pkg**.
2. New players: copy your own supported extracted Xbox 360 MW3 files, including
   `default.xex`, into `/data/mw3-ps4/game/`.
3. Launch **COD MW3**. OPTIONS = Start; touchpad click = Back.

Same title ID (`MWBT00001`); existing game files, saves and caches are retained.
Back up saves before updating and **keep the cache**. No play timer. Requires a
homebrew-capable PS4; testing so far is on PS4 Pro. Game data and the original
XEX are not bundled. The executable contains game-derived recompiled code.

## Highlights

- **DualShock 4 rumble**, driven by the game's vibration output.
- **Health-sensitive lightbar:** green at full health, yellow around half health,
  red at critical health, with blended damage/healing transitions and mission
  colours when no fresh health reading is available.
- **Actual player weapon reload audio through the controller speaker**, confirmed
  across weapons in hardware testing. TV/headphone audio remains intact. This is
  selected reload PCM duplication, not synthetic sounds or full-mix speaker output.
- **Our own minimal render FPS counter**, with a cached overlay panel.
- **No enable file needed:** reload-speaker output is on by default in 00.34.

## Cumulative changes since 00.15

### Controller and audio
- Added and restored game-driven rumble, with corrected reconnect-state handling.
- Added dim mission-themed lights, then connected lighting to local player health.
- Repaired speaker initialization and established real reload PCM playback.
- Expanded the initial AK-47-only speaker path to player reload aliases across
  weapons; excludes NPC reload channel and weapon raise/switch/fire/melee names.
- Added 24/32/44.1/48 kHz support and stereo-to-mono conversion.
- Added bounded PCM queues, stale-audio dropping, exact decoder-input matching,
  voice stop/reuse cancellation and generation-checked reusable playback slots.
- Removed the original 96-reload-stage limit per launch.
- Separated normal playback from opt-in discovery tracing; reduced per-sample
  queue/clock overhead and bounded routine playback logging.

### Display and performance
- Added the render FPS overlay and cached its panel to reduce repeated work.
- Added synchronous prewarming of recorded pipelines before gameplay.
- Reused texture-refresh buffers and avoided redundant output initialization.
- Added shared-memory pressure controls and retained renderer/memory safeguards.
- Added render-stage sampling, cumulative timing and heap ownership diagnostics
  to investigate long-session growth and frame stalls.
- Restored the 00.19-derived runtime baseline in 00.25 after experimental
  performance changes; superseded experiments are not advertised as active fixes.
- **00.33 cache-save mitigation, included here:** move large driver-cache buffer
  allocation and disk writes outside the pipeline-creation lock; limit full PS4
  driver-cache snapshots to once per minute instead of every ten seconds.
  Keep final-shutdown saves, file validation and atomic replacement. Log snapshot
  duration and creation-lock waits of at least 100 ms for follow-up diagnosis.

### 00.34 release defaults
- Enable reload-speaker output without `test-reload-speaker`.
- Add optional `disable-reload-speaker` opt-out for troubleshooting.
- Refresh the README/setup instructions and document the cumulative feature set.

## Feature switches

No empty files are required for normal play. Optional opt-outs in
`/data/mw3-ps4/` (restart after changing):

| File | Effect |
|---|---|
| `disable-reload-speaker` | Disable game-controlled reload speaker audio |
| `disable-lightbar` | Disable game-controlled controller lighting |

Old `test-reload-speaker` files are ignored and can be removed. Remove diagnostic
`trace-reload-voices`, `trace-radio-voices` and `test-controller-speaker` files
unless intentionally testing. Radio dialogue routing is **not** available.

## Known issues and testing status

- **Frame drops and severe stutters remain under investigation.** The cache-save
  change targets evidenced contention; its improvement has not yet been confirmed
  on hardware. This is not a stable-60-FPS claim.
- Snapshotting the driver cache still needs the creation lock. Abrupt exits may
  lose about a minute of new driver-cache entries; shader-record save cadence is
  unchanged. First-time effects can still stutter.
- Long-session memory growth/crash stability is unresolved. Full campaign and
  mission transitions have not been verified; campaign only.
- Reload audio was confirmed across weapons by the tester, not exhaustively
  audited across every mission/alias. Unknown naming/channel conventions may be
  omitted. Pre-mix duplication can differ from the game's final gain/pitch/timing.
- Controller-speaker output errors disable that output until restart; automatic
  speaker reconnection is not implemented. Normal MAIN audio remains available.

Please attach `mw3-boot.log` and `boot-trace.log` with PS4 model, firmware,
mission and reproduction details when reporting issues. **Do not upload game files.**

[Setup](PS4-SETUP.md) · [Development history](PS4-DEVELOPMENT.md)

Unofficial fan project; not affiliated with Activision, Infinity Ward,
Sledgehammer Games, Microsoft or Sony.
