# PS4 port

**Current status:** initial untimed campaign alpha; see [PS4-ALPHA.md](PS4-ALPHA.md)
for installation, validation, known limitations and performance diagnostics.
The bring-up entries below are historical, not the current compatibility status.

Base: this repository + [the-drk/ps4-kit](https://github.com/the-drk/ps4-kit). No game files, ever.
`kit-test` passed all checks on a console (5 Dec 2026). Guest memory test 1 ran,
but failed to map the second physical window with `0x80020010` (`EBUSY`).
Commit `9c7cd423` enables direct-memory aliasing; test 2 passed all checks on
console (5 Dec 2026): reservation, both aliases, heap, late commits, protection
and recovery through either window. This does not validate the game's full
write-watch/crash-handler integration.

## Done
- Runtime test 4 passed on console: 512 MiB shadow allocation, two-page
  serving, simulated in-flight lifetime checks and refresh, 400 concurrent
  writer/re-arm iterations and clean final re-arm. Completion was simulated,
  not a GPU fence; this is limited one-writer coverage, not a race proof.
- Runtime test 3 passed on console: real GPU tracking through both aliases,
  independent 16 KiB dirty pages, stamps, WrittenSince, WillWrite and Stop.
  Three expected write faults, clean exit(0).
- Runtime test 1 passed on console: detached worker, stack touches, IDs,
  priorities 700/767, recoverable fault and Orbis PC/SP/address decoding.
  Initial worker priority was already 700; scheduling fairness is not tested.
- `runtime/ps4/guest_memory_ps4.cpp`: guest address space on direct memory. Host test with a faked kernel:
  `clang++ -std=c++20 -DMW3_TITLE=1 -Itests/ps4/fake -Iruntime tests/ps4/guest_memory_ps4_test.cpp runtime/ps4/guest_memory_ps4.cpp -pthread -o gm && ./gm`
- `memory_watch.h`: 16 KB watch pages on PS4.
- PS4 guest-memory host regression test is registered with CTest on Linux and
  runs under ASan/UBSan in the PS4 workflow. Covers bounds, aliasing, late
  commits, allocation failure and releasing an allocation after map failure.

## Host regression test (no SDK or game files)

```sh
cmake -S . -B build-host -G Ninja -DMW2_TESTS_ONLY=ON -DBUILD_TESTING=ON \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build-host --target ps4-guest-memory-test
ctest --test-dir build-host -R '^ps4-guest-memory-test$' --output-on-failure
```

The fake kernel uses a memfd (or an unlinked temporary file on older Linux
kernels). A passing host test does not validate Orbis direct-memory behaviour.

## CI caches

The PS4 workflow caches the PacBrew SDK and built libc++/Mesa dependencies.
Dependency caches are saved before the test builds, so a packaging failure does
not throw them away. Test compilations use a separate rolling ccache; test
executables and packages are still linked/created from the current checkout.

Dependency keys include the runner platform, toolchain version, SDK cache key,
and hashes of the kit's toolchain/GPU/CMake files. No partial dependency-cache
fallback is used. To refresh PacBrew's mutable `latest` image, increment the
`ps4-sdk-v1` epoch in the workflow; to force a dependency rebuild, increment
`ps4-deps-v1`. The first run after a cache-key change still performs a full build.

## Next
0. Prioritize the private headless **game** target described below. Standalone
   Vulkan diagnostics are not a prerequisite for entering guest code.
1. Runtime test 2 passed the thread/context checks but failed guest-memory
   initialization before reaching the watch checks. It had suppressed backend
   errors. The alias-enable call was incorrectly inside a log argument, so
   disabled logging removed the kernel call. It is now unconditional.
   Run runtime test **3** (`runtime-test-pkg`, version 00.03), which
   records reservation/allocation/mapping error codes in `runtime-test.log`.
   It links the real `runtime/gpu/memory_watch.cpp` and direct-memory backend,
   with tracking enabled but no extra shadow allocation. Tests cover both
   aliases, 16 KiB boundaries, dirty stamps/`WrittenSince`, re-arming,
   `WillWrite`, and `Stop`. `runtime/ps4/write_watch_fault.h` dispatches Orbis
   fault addresses to the real tracker before the preserved kit crash handler.
   This is not yet connected to the game's `crash.cpp`.
   `runtime/ps4/platform_ps4.cpp` implements
   detached threads with explicit rounded stack sizes, thread naming/IDs and
   Orbis priorities (700 background, 767 idle). Unsupported telemetry/module
   loading returns unavailable; affinity remains scheduler-managed.
   `runtime/ps4/signal_context.h` decodes the pinned kit's Orbis ABI. The test
   saves/restores the kit's crash handlers around a recoverable page-write
   fault, checks PC/SP/address, and logs to `/data/mw3-ps4/runtime-test.log`.
   Full `crash.cpp`, watchpoint and GPU write-watch integration is still pending.
2. CMake PS4 target (`ps4_kit_app`, `ps4_kit_link_mesa`), x86 level `btver2`, no SDL, no LTO/PGO at first.
3. `platform.cpp`: threads, priorities (strict on PS4), no `/proc`.
4. `crash.cpp`, `watchpoint.cpp`, write-watch fault handling: Orbis signal context.
5. Vulkan loader through `ps4kit::vk_get_instance_proc_addr()`; check required extensions.
6. Audio (`SceAudioOut`) and pad (`ScePad`) in place of SDL.
7. Game build from the user's own disc, locally only.

## To verify on hardware
- Full runtime write-watch integration, beyond guest-test's controlled faults.

## Experimental private MW3 boot target

Heavy asset-free builds run in `ps4-kit-test`: `boot-compile` cross-compiles
the new platform entry/fault backends and the XMA decoder without game inputs.
This is compile-only, not a linked game or guest ABI validation. The
`ps4-cxx-runtime` artifact exports the CI-built sysroot for local reuse;
extract it into `~/ps4kit-build` with the matching pinned kit/OpenOrbis SDK.
Game-derived compilation/linking remains local because game inputs and generated
PPC code are prohibited in this repository's CI. Do not rebuild dependencies
locally when their matching workflow artifact is available.

`MW3_PS4_BOOT=ON` selects a separate build before the desktop launcher and
dependency setup. It links actual locally generated campaign PPC code with
the shared runtime and Orbis memory/thread/fault backends. It deliberately
does **not** enable Vulkan, SDL, audible audio or controller input. This first
milestone is guest entry and useful failure logs, not menu boot or playability.
The first private campaign build compiled and linked, and generated an
`eboot.bin` whose OELF segments passed the kit's check. Console guest entry is
still unverified; this does not establish menu boot or gameplay.

The first hardware game test faulted before guest entry in XMA initialization:
text-relative PC `0x3da8e` wrote the unbacked register window at `0x7FEA1800`.
The PS4 backend now explicitly commits that 64 KiB window; the fake-kernel
regression accesses the startup registers without a test-side commit. Boot
steps also go to the kit's persistent trace, stderr is unbuffered, and the hard
watchdog checks Orbis elapsed time instead of trusting one POSIX `sleep` call.
These changes still require a replacement package test on hardware.

Hardware test 00.02 passed XMA initialization and reached guest entry. Its
primary fault was MW3 dereferencing the unresolved `XboxHardwareInfo` import
marker `0x00010156` in `sub_82463588`; enable the existing kernel-variable
installer for MW3 as well as the other supported titles. A concurrent vblank
fault accessed guest `0x7FC80714`: commit the complete GPU register aperture
even in headless mode, with fake-kernel coverage for write-pointer polling,
display status and the register-file boundary. These follow-up fixes are not
yet hardware validated.

Hardware test 00.03 reached guest entry without either prior fault being
recorded, then showed an application error with no crash log. The trace alone
does not identify the termination cause. The next diagnostic build writes
runtime lines directly to an append-only file descriptor rather than redirected
stderr, records shutdown/unresolved-call/return paths in the kit trace, and
adds five-second watchdog heartbeats. No new guest-behavior fix is inferred
from the absence of a fatal-signal report.

Hardware test 00.04 produced runtime logs: guest workers, database, backend,
cinematic, stream and server threads started. At 21.335 seconds the requested
20-second deadline fired; GPU shutdown finished and the trace reached the
code-zero exit at 21.365 seconds. The reported application error followed
without a fatal-signal record. The deadline used raw `_exit`, bypassing the
kit's documented `ps4_kit_exit` shell-managed close path. Route boot exits
through that existing kit API; a clean console close still needs verification.
This bounded startup result does not establish menu boot or gameplay.

Hardware test 00.05 confirmed the bounded run and shell-managed close without
an application error: guest entry at 0.579 s, deadline at 20.579 s, and shell
close requested with code zero at 21.076 s. The next probe samples relaxed
atomic activity counters every five seconds: file opens/successes, read
requests/completed transfers/bytes, ring batches started/completed/dwords,
swaps and vblanks. Vblanks alone are host timer activity, not guest progress;
unchanged counters do not establish a deadlock, and audio reads alone cannot
prove loading or menu arrival. Rendering/audio output/controller integration
remain disabled.

Hardware test 00.06 confirmed continued reads (68.2 to 142.9 MB), completed
GPU batches (269 to 1186) and guest swaps (254 to 1162) across the four
five-second snapshots, then a clean shell close. These are not displayed
frames and do not prove menu arrival.

The next asset-free `tests/ps4/vulkan-test` package uses the pinned kit's
RADV/VideoOut WSI, never the desktop Vulkan loader. It reports capabilities,
checks a fenced 64 KiB GPU copy/readback and presents red, green, then blue
over 360 FIFO frames. GPU fences and an independent 60-second shell-close
watchdog bound the test. VideoOut submitted/shown flip counts are logged;
the user must verify the colours visually (flip counts do not prove pixels).
CI builds/packages this probe and compile-checks the runtime's PS4 loader.
It contains no game assets, installs separately as `MWVK00001`, and writes
`vulkan-test.log` and `boot-trace.log` under `/data/mw3-ps4/`.
The proven headless game build remains unchanged; the game's presenter is
not yet connected to PS4 WSI.

Hardware Vulkan Test 00.02 passed: exact 64 KiB GPU copy/readback, visible
red/green/blue phases, 360 submitted VideoOut flips (358 shown at the last
snapshot), and shell close at 6.911 seconds. Liverpool RADV reports Vulkan
1.3.335 and the queried descriptor-indexing/renderer extensions. This does
not validate the game's descriptor layout or shaders. VideoOut still held
scanout buffers at device destruction, so the bounded game rendering boot
retains its swapchain/device until the shell closes the application.

`MW3_PS4_RENDER=ON` opts the private boot target into the existing Vulkan
renderer with the kit loader and headless-surface/VideoOut presenter. Default
OFF preserves the proven headless build. CI cross-compiles all Vulkan renderer
translation units without game inputs; hardware game rendering remains
unverified. The 20-second guest deadline and independent 60-second watchdog
remain enabled, with audio/controller output still unavailable.

With the pinned kit and its SDK/libc++ installed, from WSL/Linux:

```sh
source ~/ps4-kit/toolchain/env.sh
ps4_cmake -S /path/to/ps4-port -B ~/ps4kit-build/build/mw3-boot -G Ninja \
  -DPS4_KIT="$PS4_KIT" -DPS4_KIT_NETFS=OFF -DMW3_PS4_BOOT=ON \
  -DMW3_PS4_PPC_DIR=/path/to/private/ppc_mw3 \
  -DMW3_PS4_XEX=/path/to/private/mw3/tu0/default.xex \
  -DMW3_PS4_SIMDE=/path/to/private/XenonRecomp/thirdparty/simde
cmake --build ~/ps4kit-build/build/mw3-boot --parallel 2
```

The XEX is verified against the supported inputs at configuration. Use a PPC
tree generated from that exact XEX; an unrelated supported XEX is not enough.
Never upload the generated sources, ELF, eboot or resulting game PKG to public
CI/artifacts: they contain game-derived code. Existing asset-free test packages
remain separate.

The experimental entry point expects your own extracted game files at
`/data/mw3-ps4/game/`, including `default.xex`. It writes
`/data/mw3-ps4/mw3-boot.log`, uses offline mode and requests a bounded 20-second
run, with an independent 60-second hard deadline as a fallback. Exit code 2
means the hard deadline fired, not a successful boot. Unhandled faults fall
through to the kit's crash diagnostics; desktop cross-thread dumps are not
implemented by this backend.
