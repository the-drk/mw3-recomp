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

At build time, hardware performance and counter visibility were unverified;
see the subsequent tester report below. Stable 60 FPS remains unverified.
Compare a warm replay of the same section, retaining the cache, and collect
fresh logs before another launch. Published 00.15 remains the fallback.

Tester follow-up: 00.16's counter is visible and gameplay reportedly feels
smoother. A roughly 20-minute log confirms 1,529/1,529 recorded pipelines
prewarmed in 2.28 s and zero VideoOut timeouts. Last logged render-session
average was 50.6 FPS (includes startup/menus); stable 60 FPS is not established.
The 646 ms presentation gap near 600 s had no accompanying pipeline-time
increase, so compilation does not explain all remaining hitches.

### Texture refresh experiment (00.17)

Retains 00.16's prewarming and counter. Full texture reads now determine their
output size once, avoid zeroing bytes that are completely overwritten, and
offer a reusable destination. The synchronous consumer refresh path retains
its byte buffer between reads; parallel jobs do not share that storage.
Missing base levels and alignment padding are still explicitly zeroed, and
failed reads clear previous metadata/content. No refreshes or draws are skipped.

Host ASan/UBSan volume tests passed 224 checks, including byte equivalence,
allocation reuse, missing-base clearing and failed-read reset. A synthetic
256x256x8 tiled RGBA host benchmark (500 reads per trial, four trials) took
2.05–2.16 s with fresh output versus 1.53–1.74 s with reuse. These are host
microbenchmark results, not PS4 FPS or guaranteed gameplay gains. The tester
subsequently completed Manhattan on 00.17 but reported severe drops during
the helicopter shooting sequence; preserve 00.16/00.17 for comparison.

### Rumble and overlay experiment (unreleased)

DualShock 4 rumble: `XamInputGetCapabilities` again reports both motors and
`XamInputSetState` drives `scePadSetVibration` for player one. XInput 16-bit
motor speeds map to the pad's 8-bit range (`ps4input::Motor`, checked at
compile time; any non-zero request stays at least 1). Unchanged values are not
resent, and a reconnect or pad reopen starts with both motors at rest. Not yet
compiled against the PS4 SDK or run on hardware: confirm `OrbisPadVibeParam`
field names (`lgMotor`/`smMotor`) in the SDK headers, then check rumble on
weapon fire and explosions, that it stops on pause, and look for
`ps4 input: DualShock 4 rumble active` in `mw3-boot.log`.

FPS panel: the text changes about once a second, so the 180x30 panel is drawn
once per change and each swapchain frame's mapped buffer gets one copy when its
generation is behind, instead of rewriting every pixel each frame. The gain is
unmeasured; compare render FPS and presentation gaps against 00.17.

Reviewed and not applied: batching the recorder's `seq_cst` publish (a
lock-free change with an unmeasured benefit, and a possible wake delay for
waiters); idle priority for the cache saver (its comment keeps normal priority
on purpose, as it holds locks the consumer needs); defaulting
`MW2_TEXTURE_THREADS=2`, `MW2_PARALLEL_PIPELINES` and `MW2_COMPILE_THREADS` on
PS4 (untested on RADV; parallel creation has crashed Mali compilers). Try those
one at a time against a warm baseline.

### 00.18 follow-up

Includes the user's merged rumble/overlay changes from `3c89e92d`. Corrects
the motor-state cache: after reconnect/reopen or a failed vibration write,
zero is no longer assumed to have reached the pad. A connected poll establishes
stopped motors before accepting cached values; a failed read attempts a stop
before closing the handle. Actual vibration and pause behavior need hardware
confirmation. This is standard two-motor DS4 rumble, not DualSense haptics.

Extends full-read buffer reuse to end-of-segment batches. Each job has separate
storage, and buffers are reclaimed only after every reader has joined and all
staging/finish callbacks have completed. No refresh timing or draw is skipped.

The independent monitor samples the existing atomic renderer-stage label every
100 ms and reports the dominant stage every five seconds. These statistical
samples are neither exact CPU timings nor GPU timings; sleeping/waiting threads
can retain a stage label. They add no per-draw clock calls and help direct the
next investigation rather than assert that a stage is the bottleneck.

00.17's roughly 742 s trace reported 25.2–60 flips/s (mean of 74 windows:
53.64). Last logged render-session average was 53.2 FPS, including menus/loading.
At 156.6–166.7 s, ring time advanced about 10.0 s with almost no pipeline-time
increase, so low rates cannot be attributed only to compilation. At 197–202 s,
pipeline time rose about 557 ms alongside a 588 ms presentation gap. Both
non-compilation costs and new-pipeline hitches remain. Zero VideoOut timeouts
and zero dropped audio blocks were reported. Exact helicopter timestamps were
not supplied; do not assign all low-rate windows to that sequence.

### Issue #3 / 00.19 memory-pressure test

00.15 failed after 5,334.6 seconds on a base PS4: `malloc(2097152)` failed
in `gpu::ReadTexture` during refresh, then uncaught `std::bad_alloc` aborted
the consumer. Logs show Manhattan -> Harbor -> `sp_intro`. The largest live
owner/leak is not identified; this is distinct from the helicopter FPS report.

00.19 sets the texture budget to 384 MiB (reported baseline: 1,024) and the
upload arena to 256 MiB (baseline: 512), keeping the 512 MiB vertex shadow
to avoid extra CPU copies. Budgets compete for shared physical memory. The
texture budget is soft, not a total renderer cap. PS4 idle-image aging becomes
120 frames with a 32-frame sweep instead of 600/64. Existing deferred resource
destruction is unchanged; the Android emergency eviction pass is NOT enabled.

Full-read/decode scratch buffers above 4 MiB are released after staging and
reader join. Smaller allocations remain reusable. This bounds idle storage
per buffer, not peak decode size. No texture content or draws are skipped.

Every five seconds the monitor trims empty kit overflow heaps and logs live
heap MiB/mapped overflow count. Sampled allocation profiling is enabled
(~3.5 MiB tables), with reports approximately every minute. Texture/image
block accounting is logged every 1,800 frames in PS4 release builds too.

ASan/UBSan scratch-policy tests cover small-buffer reuse, oversized capacity
after shrinking, the exact boundary, empty trim and non-byte element sizing.
Hardware acceptance: reproduce Price/Soap, then test Manhattan -> Harbor ->
intro in one session for at least the original ~89 minutes, comparing memory
profiles. Watch for arena exhaustion/visual omissions and extra upload stalls.
This is an OOM mitigation, not a hardware-confirmed resolution of #3.

### 00.20 CPU optimization setup

The 00.19 hardware report confirms DS4 rumble and Harbor completion (Wet Work,
then `sp_intro`). Its 29-minute trace has no OOM abort or VideoOut timeout;
this is shorter than issue #3's original 89-minute failure. Live heap reaches
1,339 MiB and a third overflow heap, so long-session stability remains open.
Final logged render average is 58.9 FPS including menus/loading. Sustained
45.1/45.9/48.3 flips/s windows around 480-501 s have little pipeline growth.
A separate ~682 ms hitch coincides with ~670 ms additional pipeline creation.

00.20 preserves memory settings and rumble. It computes the six-word recent
texture hash lazily at most once per fetch lookup, instead of repeating it on
cross-slot misses/rebinds. Cache keys, invalidation and upload timing do not
change. No measured PS4 speedup is claimed for this small optimization.

One draw in 64 is timed in sections: setup, target lookup, frame/pass setup,
indices, constants/state preparation, pipeline/state preparation, texture
binding, and state/record. The selected ordinal rotates by frame number.
Early returns publish their active section. Unsampled draws make no profiler
clock calls. Monitor reports nanoseconds and visits per section every five
seconds; they are sampled wall durations, include stalls/preemption, and are
NOT total CPU time or GPU time. Fixed-stride sampling can still be biased.
The atomic stage labels now separate indices/constants from EnsureTarget;
00.19's broad label could not identify expensive target allocation by itself.

ASan/UBSan tests cover selection counts, disabled profiling and early returns.
Hardware comparison should replay the same Harbor checkpoint with warm cache
on 00.19/00.20, retaining logs and noting timestamps of visible drops. Watch
profiler overhead as well as FPS; the goal is actionable attribution before
larger changes. The CPU-only timings do not exclude a GPU bottleneck.

### 00.21 controller light experiment; radio routing blocked

Mission-load observation publishes an atomic RGB target; player-one pad polls
apply it through scePadSetLightBar, at most 20 updates/s while transitioning,
with no GPU readback or additional threads. Dim authored palettes cover
Manhattan (amber), Harbor (teal), intro (violet), Paris (green); unrecognised
missions use blue. These are atmosphere choices, NOT sampled scene colours,
damage detection or health indicators. Failed writes back off five seconds;
reconnect resends the target. Rumble/memory policy/draw sampling are unchanged.

Create `/data/mw3-ps4/disable-lightbar` and restart to leave the light under
system control. Remove the file and restart to enable. Tests cover palette
fallback, packing, monotonic transition endpoints and mission publication.
Hardware confirmation of colour changes and reconnection remains pending.

Radio-only controller audio is NOT implemented. `XAudioSubmitRenderDriverFrame`
hands the host six already-mixed channels; the XAudio mixer is inside the
recompiled guest. Center-channel extraction is not radio isolation and could
include nearby dialogue/effects. Existing `T_SND_OpenStream` only remaps packed
file records, not named voices or mixer buses. The installed OpenOrbis AudioOut
header declares only MAIN, so speaker-port parameters are not verified either.
Do not guess port constants or divert the full mix. Next prerequisite is a
verified MW3 sound-alias/voice hook with radio classification, identification
of its decoded PCM before mixing, and a separately tested speaker sink with
bounded queues and main-output fallback. Until then all audio remains normal.

### 00.22 lower-overhead gameplay and constant-table reuse

Detailed 00.20 draw profiling is now opt-in. Normal gameplay skips its draw
selection, timing/atomic accumulation and three extra per-draw stage stores;
the coarse stage sampler remains. Create `/data/mw3-ps4/enable-draw-profile`
and restart to enable diagnostic sampling; remove it and restart for normal
play. The setting is read once before guest startup.

Vertex constant-table preparation now reuses the existing arena table when
the aligned base is identical, the cached range covers the request, and its
maximum monotonically increasing register-write stamp is unchanged. Coverage
rounds to complete 16-vec4 blocks, including unused elements in the last block.
Base/range changes, writes and frame-slot invalidation retain the existing
block-walk/copy path. Metadata is refreshed even when that walk finds no table
address changes. Unaligned bases never take the shortcut. This skips repeated
block bookkeeping, not vertex-data copies or guest-memory validation.

Standalone ASan/UBSan tests cover shrink/growth, aligned/unaligned base changes,
full-block writes, unchanged writes, WriteRun, zero windows, final-register
boundaries and invalidation. The private two-job incremental PS4 build, OELF
segment and no-IFUNC checks passed; 00.21 executable/symbols/package are kept.
The 00.19 memory policy, synchronous pipeline prewarm, rumble, minimal submission
FPS panel and optional mission lightbar remain unchanged. No radio-speaker route.

Motivation: the submitted 00.20 intro trace has 231 ten-second presentation
windows averaging 47.2 flips/s, 64 below 40, and a sustained 27–31 stretch.
Constants/vertex preparation is the largest sampled draw section there;
pipeline compile totals are unchanged across that slow stretch. This does not
prove profiling caused the drops or that this shortcut will restore 60 FPS.
Hardware performance/visual correctness and long-session memory stability are
still unverified. Compare the same intro checkpoint/route against 00.19 with
cache intact, profiling off, and fresh logs before claiming an improvement.

### 00.23 health-driven DS4 lighting

Campaign TU0 `sub_820E96C0` is the HUD health-fraction leaf: it reads current
health at playerState +352 and maximum at +360, returns zero for missing
health/max or pm_type 6, otherwise clamps current/max to [0,1]. Its four direct
call sites are 820D05F0, 820E98B4, 820EBCE0 and 820EC06C. The injured/critical
HUD paths compare that return with `hud_health_startpulse_injured` and
`hud_health_startpulse_critical`, whose registered dvars are stored at
82686A0C and 826869F4. 820D05C0 and 820EBF50 form cg as
8253C1F8 + localClient * 387A0 and pass cg +15AF0 to the leaf.

A PS4-only hook observes its original result only for local-client-zero
playerState 82551CE8. It does not change guest registers/results or health and
does not read guest memory on the controller thread. The existing weak generated
function supports interception without regenerating private game inputs.
One atomic 64-bit value publishes a monotonic timestamp and permille fraction.
Unknown/stale (>1500 ms) health uses the mission fallback; mission observation
clears the previous sample. This is bounded staleness, not a verified menu-state
hook; a paused HUD which stops updating can fall back to mission colour.

Full health is RGB (0,52,0), 55% is yellow (64,52,0), and <=25% is red
(64,0,0), interpolated continuously between anchors. These are authored
thresholds, not changes to the game's critical/injured dvars. The existing
20Hz pad path approaches damage colours by 16/channel per update (<=200 ms),
recovery by 4 (<=800 ms); no flashing, readback, extra thread or draw profiling.
Write caching, reconnect resend, failure backoff and disable-lightbar remain.
Tests cover anchors, monotonicity, clamping, stale samples/time wrap, publication,
mission reset and transition endpoints under ASan/UBSan. Runtime health source,
death/restart and colour behaviour still require PS4 confirmation.

The supplied 00.22 trace spans ~21.9 minutes: 131 ten-second flip windows average
56.47 flips/s, with 2 below 40 (one is startup), compared with 47.21 across 231
windows in the previous 00.20 trace. The new log includes intro then hijack and
EXE_DISCONNECTED entries; session/menu time and route differ, so this is NOT a
matched performance gain. Heap live reaches 1188 MiB at the end; long-session
memory stability remains open. 00.23 retains the 00.22 performance/memory policy.

### 00.24 radio-routing discovery diagnostics (not implemented playback)

Public shadPS4 `src/core/libraries/audio/audioout.h` identifies PadSpk=4,
S16Mono=0, and its AudioOut implementation accepts 48kHz/256-sample blocks
with an actual logged-in user. This is public ABI evidence, NOT confirmation
of hardware output parameters or availability. No emulator implementation is
copied. Source reference:
https://github.com/shadps4-emu/shadPS4/blob/main/src/core/libraries/audio/audioout.h

`test-controller-speaker` starts a separate finite diagnostic worker after
normal output opens. It requests PADSPK for the initial user, sends a 256ms
660Hz synthetic tone at <=1000/32768 PCM amplitude with 10ms fades, quarter
port gain, then silence/drain/close. Errors stop the test; main output is not
modified and the guest mixer never waits on this worker. No gain changes to
the system/controller settings. The format/route and disconnect behaviour are
still unverified on PS4. A successful open/write does not prove audibility or
which physical output was used. Tone tests check bounds/endpoints/silence under
ASan/UBSan. Disabled by default; no diagnostic worker without the marker.

Campaign TU0 channel-definition loader `sub_8244DDD0` references
`soundaliases/channels.def`. It stores up to 64 entries, 84 bytes each, at
8425D850 (first 64 bytes name); count is at 8425EE58. Stores at 8244E0B0–128
establish name/stride/count. An original-preserving PS4-only hook logs those
bounded names after loading only with `trace-radio-channels` present, at most
four loads per launch. It does not log PCM or dump assets. Runtime confirmation
is needed before treating any name/index as a radio classifier.

Further static evidence: `sub_8244A090` compares alias flags at +60; the
17..22 PPC bit mask corresponds to entity-channel bits 9..14. This is not yet
a voice-start/stop hook or a reliable mapping to an XAudio/XMA context. The
existing XMA decoder can expose pre-mix PCM but lacks verified association
with the originating alias, its timing, pitch, gain and voice lifetime. Do not
tap all decoded PCM, infer radio from center-channel content, or suppress radio
on MAIN without a working sink and fallback. Radio-only output remains blocked
on that association, hardware sink confirmation and tests of voice reuse,
overlap, pause/restart, bounded queues and reconnection.

00.23 health lighting/rumble and 00.22 performance/memory settings are retained.
These opt-in diagnostics are not a performance or radio-playback release.

### 00.25 requested 00.19 baseline restoration plus health light

Restore renderer_draw.cpp, renderer_arena.cpp, boot_main.cpp and audio_ps4.cpp
byte-for-byte (Git content) to 12909a47, the 00.19 commit. Remove the later
constant-reuse helper, detailed draw profiling, speaker probe/channel trace and
their standalone tests/CI entries. Preserve the health source/palette/transition,
mission fallback/disable switch, reconnect handling and rumble. Relative to
00.19, runtime changes are confined to input_ps4.cpp, controller_effects.h,
ps4_health_light.cpp and mission publication in kernel/files.cpp. No history
rewrite; previous commits/packages/symbols remain available. Package version
advances to 00.25, title stays COD MW3. Same cached kit/toolchain and two-job
incremental build; this is source-baseline restoration, not binary identity
with the original 00.19 package or a proven hardware FPS recovery.

Both supplied 00.24 sessions log the channel table and successful MAIN open,
but neither logs a speaker-probe open/result. The probe checks its marker only
at audio initialization and silently returns if initial-user lookup fails.
Consequently the missing beep does NOT establish PADSPK open/output failure.
Further attempts with the same diagnostic are not useful without logging
marker detection, user lookup and worker entry. Channel trace confirms names
including voice/local/mission/critical/announcer, but no explicit radio name;
these alone do not establish which voices are radio. Leave routing research
separate from this requested gameplay rollback. No audio diversion is shipped.

### 00.26 controller-speaker prerequisite repair

Keep 00.25 renderer, boot, texture/memory policy, input and health hook
unchanged. Main output only gains a one-time diagnostic launcher after its
worker starts. `speaker_probe.cpp` is an explicit PS4-only CMake source.
Marker detection is always logged once; no worker without the existing
`test-controller-speaker` marker. No channel trace or draw instrumentation.

The old probe called GetInitialUser without initializing UserService, while
MAIN normally succeeds as SYSTEM and skips that initialization. Input
initializes UserService later. This is a plausible explanation for both silent
00.24 sessions, not a confirmed hardware diagnosis. Initialize on the separate
probe worker, log the result (already-initialized is acceptable), retry player
lookup at most ten times, 250ms apart, then wait two seconds before opening
PADSPK for a real player (not SYSTEM/INVALID). Never terminate UserService.
Log every stage/error. Integer C-ABI alias avoids the incomplete SDK enum.
Public reference: shadPS4 audioout.h/cpp (PadSpk=4, S16Mono=0, 48kHz/256).
Emulator evidence does not establish physical hardware support/audibility.

Two 256ms synthetic tones, 660/880Hz, separated by 256ms silence; peak PCM
2000, half port volume, 10ms fades, final silence and null drain before close.
No system volume changes or game PCM diversion. Finite worker, 256KiB stack;
all AudioOut calls are off guest/input/MAIN threads. Open/output can still
block in the platform API; the worker has no cancellation guarantee. Host
ASan/UBSan tests cover signal bounds/fades/silence, initialization ordering,
bounded user retries, open/volume/write failures, drain and cleanup.

Actual radio-only routing remains blocked on a verified voice/alias-to-XMA
association and timing/gain/pitch/lifetime handling plus hardware speaker
confirmation. No full-mix or center-channel substitute, no MAIN suppression.
00.26 is a prerequisite diagnostic, not completed radio playback.

### 00.27 opt-in alias/source-voice association discovery

User confirms both 00.26 tones came from the DS4 built-in speaker. Log shows
UserService init/lookup success, PADSPK open=20040014, output=256, successful
last-output-time query and close. This verifies synthetic controller output
on this user's hardware, not radio isolation or disconnect/reconnection.

Static TU0 evidence: 82324A08 reads alias pointer from startParams+0,
channel=(alias.flags@60 >>9)&63, writes selected engine slot through incoming
r4 at 82324AD4, calls 82323578 to construct a source voice, and submits its
buffer via 82469548. The source table at 83D1ABD4+4*slot is established by
82323578 (store at 82323680) and stop routines 82324678/82324770/82324868.
Alias stride 112 is independently visible in 822F0BD0. startParams+40/+48
are consumed as pitch/volume; log raw float bits, no presumed units/scales.

PS4-campaign-only original-preserving hook copies bounded alias/channel names
before original call and logs slot/source afterwards with `trace-radio-voices`.
Only channels containing voice/mission/critical/announcer or exactly local
are sampled, <=64 starts per channel/launch (<=320 records for those names).
These are candidates, NOT radio classification. Arithmetic address checks
are not a mapping validator; use pointers consumed by the original on the
same thread, no guest reads on the output/pad worker and no retained pointers.
Failed starts can leave a slot/source which is not a live voice; the return
and slot are logged, and no routing decisions are made from this trace.
No XMA decoder/mixer/render/input changes. Disabled path performs one static
marker check then delegates to original. Enabled trace adds bounded logging
and therefore is not a performance benchmark. Need runtime evidence and
further source-object/XMA mapping, voice generation/lifetime, effective gain,
pitch and playback cursor before diverting any dialogue. No PCM export.

### 00.28 reload-source/buffer discovery

User requests frequent weapon-reload audio as a repeatable controller test.
Real reload playback is not implemented by this diagnostic. With the separate
`trace-reload-voices` marker, sample <=96 alias starts whose bounded names
contain reload/magout/magin. These are discovery heuristics, not player-only
classification. Preserve 00.25 renderer/memory/input/health settings and MAIN.

Thread-local scoped association around 82324A08 labels synchronous calls to
82469548. Nested starts save/clear/restore the label. 82469548 forwards the
incoming source+76 interface and incoming r4 buffer to vtable offset 28
(82324D90 submits here). Log the conventional 36-byte XAudio buffer scalar
fields and source/interface pointer, never PCM; original call/register return
is preserved. Buffer format/codec and relation to XMA contexts are still
unverified, as is association for later asynchronous streaming submissions.
No pointer escapes the hook; no decoded full-mix tap or synthesized reload
substitute. This trace is needed before selecting real audio. ASan/UBSan host
test covers candidate-name bounds/positive/negative examples, not guest ABI
correctness or hardware playback. Enabled trace is not a performance benchmark.

### 00.29 investigate empty AK-47 trace

User's 00.28 logs load sp_warlord and confirm trace-reload-voices present=1,
but contain zero matched starts/submissions. Weapon reported as AK-47. This
does not prove the name filter alone is responsible: no entry/rejection
counters existed. Guest stacks in the logs (85xxxxxx) are within the existing
arithmetic guard, so do not broaden address reads speculatively.

Add <=8 entry and <=8 rejection records, independent <=8 samples on each of
64 channels, and a separate <=96 case-insensitive weapon candidate budget
(reload/magout/magin/ak47/ak_47/mag_/bolt/clip). Synchronous source submissions
for selected discovery samples carry the same scoped association. All paths
delegate to original; no PCM read, routing, decoder or renderer change.
Worst-case selected starts: 512 channel samples + 96 weapon matches (overlap
reduces this), rather than unbounded whole-session logging. Host sanitizer
tests cover uppercase names, AK-47 spellings, negatives and oversized names.
Still requires hardware logs to verify alias interpretation and buffer mapping.

### 00.30 native descriptor / XMA association discovery

00.29 user logs identify reload2d channel 24 and exact aliases:
weap_ak47_lift_plr, weap_ak47_clipout_plr, weap_ak47_clipin_plr,
weap_ak47_chamber_plr. Generic weapon budget was exhausted by earlier AK47
NPC/ambient/fire matches (weaponMatch=0 on reload samples); independent
channel samples saved discovery. Add a separate <=96 exact-reload budget.

Static evidence: 82324CDC copies 88 bytes from loaded sound+4 into the
descriptor submitted at 82324D90. This is NOT the conventional 36-byte XAudio
buffer. Trace raw native words, withdrawing old flags/data/play interpretations.
82470E78 copies 56 bytes from its incoming descriptor, used during source
creation; record these scalars for the four exact aliases only.

Register provisional word0 input-address/word1 byte-count pairs before original
submission in a fixed 96-record immutable publication table. Validate physical
apertures, packet alignment/size (<=1 MiB) and bank wrap. XMA Work reports exact
input base AND packet-count matches with context ID, rate/channels and read
offset. No PCM capture or playback, no context selection or mutation. A match
is discovery evidence, NOT ownership/lifetime proof: records can outlive a
voice and audio input memory may be reused. No guest pointer retained for
dereferencing. Records are never overwritten; release/acquire publishes fields,
atomic reported flag bounds reports to one per record. Disabled trace records
nothing and decoder checks only an empty count. Host ASan/UBSan covers exact
stage selection, malformed ranges, packet extent mismatch, one-shot reporting,
aperture normalization and capacity saturation. Hardware evidence still needed.

### 00.31 bounded real reload duplication experiment

00.30 hardware logs repeatedly match all four channel24 AK47 stages to XMA
input0 exact base/packet extent, readBits=32, 44100Hz mono; creation words
corroborate rate 0xAC44 and one channel. Context IDs vary/reuse between stages.

Separate test-reload-speaker marker launches PADSPK worker, overrides synthetic
tone test. Fixed 96 immutable per-start tickets; new submission on any source,
source destruction 82469368 or stop wrapper 82469648 invalidates that source's
tickets. Failed submit cancels ticket. Exact decoder input match claims once,
only at readBits32 with no pending frame, mono rate44100, <=500ms after submit;
ambiguous same-input tickets fail closed. Context clear/release/input change
invalidates selection. Per-decoded-frame token survives last-frame input-valid
clearing so remaining subframes can drain, but source invalidation still wins.
Copy BE PCM only as selected subframes enter normal output ring; do not alter
MAIN or decoder results. Queue is 24 fixed <=512-sample chunks, producer and
consumer use try-lock/drop (never wait for each other); <=80ms chunk age and
<=1500ms ticket lifetime bound stale copies. Ticket records never reused.

Worker rational zero-order hold resamples 44100->48000, PCM /8 and half-port
gain; no system-volume changes. No dynamic PCM allocation. PADSPK opening
retried <=10 times, output failure disables until restart. No auto reconnect.
This is a raw pre-mix decoder duplication test, NOT final gain/pitch/cursor
accurate routing. Game voice gain/pitch and cancellation within one hardware
block may differ, decoded-ahead timing/overlap still require hardware checking.
Captured aliases/channel are evidence of player reload names, not general
player-ownership proof. Fixed selection/queue caps can deliberately omit audio.
Tests cover BE conversion, cancellation, single claims, ambiguous matches,
extent mismatch and queue saturation under ASan/UBSan. Renderer/memory/input
remain untouched. No radio path enabled and no full-mix fallback to speaker.

### 00.32 broader reload playback and reduced audio-hook overhead

Hardware confirms real AK47 speaker playback in 00.31; logs also expose MK14
lift/clipout/clipin on channel24 and NPC SMG reloads on channel23. Stage selection
now accepts player `weap_*_plr` aliases on24 across weapons, with explicit
raise/lower/switch/pickup/drop/fire/melee exclusions. Other matching names are
treated as remaining reload stages; this is channel/name evidence, not an
exhaustive semantic audit of every weapon alias. All four XMA rates supported;
interleaved stereo BE S16 is averaged to mono before quiet speaker output.

Replace immutable lifetime tickets with 96 reusable slots carrying monotonic
32-bit generation tokens. A short metadata mutex protects all record accesses;
Begin/Claim/Valid try-lock and fail closed. Stop/Cancel serialize invalidation.
No PCM/hardware work or logging under metadata lock. Queue/metadata locks are
not held in opposing order. Live slots cannot be overwritten before expiry;
old queued chunks, decoder tokens and cancellation cannot refer to a reused
generation. Token wrap fails closed. Producer remains bounded/drop-on-pressure.

Playback-only start hooks read alias names only on channel24, without channel
name lookup, discovery counters or native descriptor dumps. Trace markers are
independent; playback labels are no longer exhausted by discovery budgets.
Submitted/selected diagnostics limited to first eight tokens. Worker checks
validity/age per block/chunk, not each sample; empty queue checked once per
output block rather than 256 times. Cancellation latency remains <=one 256
sample hardware block. No renderer, allocator policy, memory monitor, controller
effects or MAIN audio modifications.

Latest trace has gameplay longest frame644.6ms in window ending52.088s; shaders
and pipelines are essentially unchanged in that window while new-texture time
grows. One-minute heap profile output occurs later at60.695–60.809s, so it does
not explain that freeze by itself. Cumulative counters cannot attribute an
individual frame; audio overhead changes are mitigation candidates, not proof
of a root-cause fix. Memory growth and long-session stability remain open.
ASan/UBSan tests cover generalized names/exclusions, all rates, stereo averaging
and >300 generation-safe reuse/claim/cancel cycles in addition to prior tests.

### 00.33 PS4 pipeline-cache persistence contention

00.32 hardware feedback confirms reload audio across tested weapons, but more
frequent severe drops. New logs load a 77,470KB driver cache and repeatedly
allocate ~80MB temporaries, opening/reclaiming a third 512MiB overflow heap.
The common SaveCache holds c.lock across cache-size query, vector allocation,
driver snapshot and ReplaceFile. Creation uses that same lock. Saver wakes
every10s. At90.967s pipeline cumulative grows ~929ms and longest frame is959ms;
at111.173s it grows ~903ms with921.5ms longest; at237.432s it grows1300ms with
1321.7ms longest; at308.116s it grows1638ms with1666.7ms longest. This is strong
contention evidence, not per-frame proof or evidence all stalls share a cause.

PS4-only, unbudgeted cache path now has a separate writer mutex and minimum60s
snapshot interval, allocates the snapshot outside c.lock, calls Vulkan under
c.lock, then writes the immutable snapshot outside c.lock. VK_INCOMPLETE
retains the last good file rather than publishing truncated data. Existing
atomic replacement/header validation and final shutdown save remain; budgeted
cache rotation and non-PS4 paths are untouched. Snapshot lock/total save times
and creation-lock waits >=100ms are logged for hardware attribution. Driver
snapshot itself can still stall creations; frequency reduced but not removed.
No retained80MB staging buffer, cache deletion or allocator-policy change.
Abrupt-exit driver-cache loss window grows to about60s; shader record save
cadence remains10s. All audio/renderer quality settings, memory safeguards,
heap profiler, FPS counter, controller effects and title remain unchanged.

### Alpha 2 / 00.34 public release

User confirms reload-speaker playback across weapons in 00.32. Promote playback
to default-on in 00.34; legacy test-reload-speaker marker no longer read.
disable-reload-speaker opts out at startup; failure/queue/cancellation policies
unchanged. Optional diagnostic tone test requires reload output disabled first,
preventing simultaneous PADSPK probes. All three CI workflows passed for00.33;
its hardware stutter improvement remains unverified. Alpha2 packages the same
cache mitigation plus this default change, not an additional renderer change.
README and cumulative release notes distinguish confirmed controller features
from open memory/performance issues. See RELEASE-ALPHA-2.md for player changelog.

### 00.35 reviewed render-target stall experiment

Selectively ports `claude/render-stall-fix` at988b37fb, with Vulkan error handling
retained for reset/submit failures. New-target clear no longer waits immediately
under QueueMutex; pending setup work waits before reuse, including diagnostic
dumps. Retains resource-retirement device waits and logs their cause/duration.
No audio, memory policy, visual preset or baseline quality change. Reviewed the
performance-plan and remastered-style branches; neither adds runtime algorithms
or modern lighting. See PS4-BRANCH-REVIEW.md for evidence, scope and limitations.

### 00.36 first remastered-inspired clarity profile

User confirmed00.35 as one of the best builds with fewer frame drops and all
features working. Preserve it as performance baseline. After loading PS4 .env,
apply4x minimum anisotropy and35% existing RCAS sharpening defaults; explicit
per-effect controls win while enabled. The disable-remastered-style marker or
MW2_REMASTERED_STYLE=0 forces1x/0 baseline settings before cached switches read.
No scheduling, memory, shadow, audio or controller code is changed. PS4 uses
the existing Vulkan presenter sharpening path; activation and GPU cost require
hardware logs/comparison. See PS4-VISUAL-QUALITY.md for honest scope and tests.

### 00.37 separated visual/audio experiments

00.36 hardware log enters sharpening without a failure warning, but user sees
little visual difference. Preserve00.35 scheduling/cache safeguards. Increase
profile to8x/45%, add optional restrained display grade (not scene relighting),
guard RCAS divisions on black/white, expose existing2x shadow maps by opt-in.
Default explicit PS4 replacement directory,32MiB decoded retention and bounded
opt-in capture; offline selected-colour2x resampling tool, no supplied pack.
Experimental opt-in player-shot DSP uses strict aliases plus generation-checked
source/input matching, own tracker, source stop/failure invalidation and decoder
clear/release reset. No whole-mix boost, speaker routing or replacement audio.
Coverage and perceptual improvement unverified until hardware confirms matches.
ASan/UBSan tests and texture-tool checks accompany the work; genuine lighting
and curated assets remain open. See PS4-VISUAL-QUALITY.md for all controls.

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
- Tester completed Manhattan on 00.17; the log subsequently reports
  `sp_ny_harbor`. One mission transition is now supported by report/logs,
  not full-campaign or later-transition validation.
- Repeat-visit logs confirm persistent cache load/save; tester reports smoother
  replay. About 13 minutes of logs contain zero VideoOut timeouts and zero
  dropped audio blocks at the last report. This does not establish stable 60 FPS.
- The tester ended that replay with PS4 Close Application. An end-of-log
  `EXE_DISCONNECTED` has no established cause and no reported unexpected error.

Still unverified:

- Install 00.15 and confirm the COD MW3 title/icon.
- Later missions and further mission transitions.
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
