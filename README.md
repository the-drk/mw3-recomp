# MW3 Recompiled for PS4

A work-in-progress PS4 port of *Call of Duty: Modern Warfare 3* (2011), to be
statically recompiled from **your own Xbox 360 disc**.

**There is no playable build yet.** No game files are included or may be uploaded.

## Status

| Piece | State |
|---|---|
| PS4 hardware test (ps4-kit's `kit-test`) | all checks passed on a PS4 (5 Dec 2026) |
| Guest memory (`runtime/ps4/`) | test 2 passed all checks on PS4 (5 Dec 2026) |
| 16 KB write-watch pages | changed, untested |
| Game runtime on PS4 (threads, crash handling) | runtime test 4 passed, including shadow lifetime and limited concurrency; actual game boot unverified |
| Graphics, audio, controller | not started |

## Hardware test

You need a PS4 that can install homebrew packages. The target console is a PS4 Pro.
This test is not the game and needs no game files.

1. Open a successful
   [ps4-kit-test run](https://github.com/the-drk/mw3-recomp/actions/workflows/ps4-kit-test.yml),
   download `ps4-kit-test-pkg` and unzip it.
2. Install the `.pkg` and start **PS4 Kit Test**.
3. It draws test frames, then turns green (all checks passed) or red (a check
   failed) for 20 seconds, and exits.
4. Copy `/data/ps4-kit/kit-test.log` off the console over FTP.

For a crash, freeze or install error, note what happened, the error code and the firmware version.

## Guest memory test

From the same run, download `guest-memory-test-pkg`, install it and start
**MW3 Guest Memory Test**. It shows no results on screen and exits by itself.
Copy `/data/mw3-ps4/guest-test.log` off the console.

## Runtime test

Download `runtime-test-pkg` from a successful **ps4-kit-test** workflow run,
extract and install it, then launch **MW3 Runtime Test**. It exits automatically
and writes `/data/mw3-ps4/runtime-test.log`. Send that log; if it crashes, also
send `/data/mw3-ps4/crash.log` and `boot-trace.log`. This is not a game build.

## Building

The [ps4-kit-test workflow](.github/workflows/ps4-kit-test.yml) builds the test
package with [ps4-kit](https://github.com/the-drk/ps4-kit) (OpenOrbis, clang 21,
Mesa RADV). SMB/NFS support is off. There is no build target for the game yet.

## Roadmap

See [docs/PS4.md](docs/PS4.md). Other documents and READMEs in this repository
come from upstream and do not describe PS4.

## Credits

- [yassinsolim/mw3-recomp](https://github.com/yassinsolim/mw3-recomp): the port
  this is forked from
- [mw2-recompiled](https://github.com/PaulCombal/mw2-recompiled) by Paul Combal
  and contributors: the runtime and recompilation pipeline
- [mw3recomp](https://github.com/the-drk/mw3recomp) by DrK: the MW3 desktop bring-up
- [ps4-kit](https://github.com/iHaiDeeZ/ps4-kit) by iHaiDeeZ: the PS4 base
- [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) (hedge-dev) and
  [Xenia](https://github.com/xenia-project/xenia)
- [LibertyRecomp](https://github.com/OZORDI/LibertyRecomp) and
  [gta4-ps4](https://github.com/plastikman/gta4-ps4): related work

Third-party licences: [THIRD_PARTY.md](THIRD_PARTY.md).

## Licence

[GNU General Public License v3.0 only](LICENSE), as upstream.

## Disclaimer

An unofficial fan project, not affiliated with or endorsed by Activision,
Infinity Ward, Sledgehammer Games, Microsoft or Sony. Trademarks belong to their
owners. You need your own legally obtained copy of the game, and what you build
from it is for your own use only.
