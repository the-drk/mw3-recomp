# PS4 campaign alpha 1 (current package 00.15)

Package 00.15 repackages the 00.14 runtime with the new icon and **COD MW3**
app title. No gameplay code changed. See [release provenance](PS4-DEVELOPMENT.md#release-provenance).

An untimed campaign testing build, not a full-campaign compatibility claim.
The executable contains game-derived statically recompiled code; original
Xbox 360 game data and the XEX are not bundled. Supply your own legally
obtained supported Xbox 360 MW3 files. No multiplayer support is claimed.

## Install and play

1. Use a homebrew-capable PS4. Testing so far targets PS4 Pro; compatibility
   with other models/firmwares is not established.
2. Install the release `.pkg`. Title ID `MWBT00001` replaces the boot-test app.
3. Copy the extracted game files, including `default.xex`, to
   `/data/mw3-ps4/game/`. The supported XEX SHA-256 is
   `d90bc8d93b7b8f6001ead8330271196a6ef7a5c2e4a9e9b63118f47d58a05912`.
4. Launch. OPTIONS maps to Start; touchpad click maps to Back;
   cross/circle/square/triangle map to A/B/X/Y. Rumble is disabled.
5. There is no automatic play deadline or hard timeout in the rendering build.
   Close the application through the PS4 shell. Back up important saves first.

Existing data under `/data/mw3-ps4/` is not erased by upgrading. Saves live in
`/data/mw3-ps4/saves/`. Original game data must not be attached to bug reports.

## Validation and limitations

The preceding 00.13 build completed a 30-minute hardware session in
`sp_ny_manhattan`: two deaths/respawns and two checkpoints reported by the tester,
working audio/input, no VideoOut timeouts, and clean scheduled shutdown.
This does not establish whole-campaign completion or mission transitions.
The tester subsequently confirmed checkpoint save, close, relaunch and resume
on the alpha, and completed Manhattan on test build 00.17; its logs show entry
into Harbor. Later missions/transitions and longer untimed sessions remain
unverified. The helicopter shooting sequence has reported severe frame drops.

Occasional significant frame drops remain. Alpha 1 fixes missing persistent
cache configuration in the PS4 launch path: driver pipeline data and recorded
shaders/pipelines now save to `/data/mw3-ps4/cache/` using the existing runtime
cache saver (approximately every ten seconds). A cold first run still compiles
new effects. Later launches can reuse and prewarm previously encountered work;
repeat-visit logs confirm cache load/save and the tester reports smoother replay,
but a controlled FPS improvement has not been established. Do not distribute these
locally generated caches. If a cache causes trouble, close the app and move
the cache directory aside; do not delete game files or saves.

The independent progress monitor logs cumulative timings for shader translation,
pipeline creation, new/refreshed textures, GPU waits, query reads and ring
execution every five seconds. These costs overlap (ring execution includes
other categories), include background work where applicable, and must not be
summed as a frame-time breakdown. Pipeline-standing time separately measures
consumer blocking. Presentation rates are not necessarily unique gameplay FPS.

## Report a problem

Send `/data/mw3-ps4/mw3-boot.log`, `boot-trace.log`, and `crash.log` if present.
Copy logs before the next launch overwrites them. Note the mission, approximate
elapsed time, what happened, console model and firmware. Redact personal data.
For performance testing, compare the same section on a first and second launch,
keeping the cache between runs. Test resume after closing and relaunching,
death/retry and a mission transition when time permits. Keep the published 00.15
package as a fallback when trying experimental builds.
