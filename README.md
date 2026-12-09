<p align="center">
  <img src="docs/media/ps4/banner.png" alt="MW3 Recompiled for PS4 — Campaign Alpha" width="100%">
</p>

<p align="center">
   <a href="https://github.com/the-drk/mw3-recomp/releases/tag/v0.1.0-alpha.2"><b>Download Alpha 2</b></a>
  &nbsp; · &nbsp;
  <a href="https://github.com/the-drk/mw3-recomp/issues">Report a problem</a>
  &nbsp; · &nbsp;
  <a href="https://discord.gg/fcdD5g6vV">Join Discord</a>
  &nbsp; · &nbsp;
  <a href="docs/PS4-DEVELOPMENT.md">Developer docs</a>
</p>

# COD MW3 for PS4

Play the **Modern Warfare 3 (2011) campaign** on a homebrew-capable PS4.
An unofficial native port with working graphics, sound, and **DualShock 4
features: rumble, health-reactive lights, and real weapon reload audio through
the controller speaker**, plus our own in-game FPS counter.

> **Alpha:** campaign only, tested on PS4 Pro. Frame drops, severe stutters and
> long-session stability issues remain under investigation. The full campaign
> and every mission transition have not been verified.

## Get started

1. Download and install the `.pkg` from [Releases](https://github.com/the-drk/mw3-recomp/releases/tag/v0.1.0-alpha.2).
2. Copy your extracted **Xbox 360 MW3** game files, including `default.xex`, to
   `/data/mw3-ps4/game/` on your PS4.
3. Launch the app and play. **OPTIONS = Start**, **touchpad click = Back**.

You need your own legally obtained copy of the supported game. Original game
files are **not included**. See the [setup guide](docs/PS4-SETUP.md) if you need help.

## What works

- **DualShock 4 rumble** driven by the game's vibration output.
- **Health-sensitive controller lights:** green at full health, blending through
  yellow to red at critical health; mission colours when health is unavailable.
- **Real weapon reload sounds through the DS4 speaker**, confirmed across weapons
  in hardware testing. Normal TV/headphone audio stays intact. Enabled by default;
  **no enable file is needed**. Radio dialogue routing is not implemented.
- **Our own minimal render FPS counter**, with a cached overlay panel.
- Campaign graphics, sound and native controller input; death, respawn and
  checkpoint progression tested.
- Persistent shader/pipeline caches and recorded-pipeline prewarming.
- No play timer. Close the app through the PS4 home screen.

## What's new in Alpha 2 (00.34)

Since Alpha 1 (00.15): controller rumble, health-reactive lighting, multi-weapon
reload-speaker audio and the FPS display, alongside texture-buffer reuse,
shared-memory safeguards, heap diagnostics and cache-save contention mitigation.
The latest cache changes move large allocations/disk writes outside the
pipeline-creation lock and reduce full driver-cache saves to once per minute.
**Their hardware performance benefit is still awaiting confirmation; this is
not a claim of stable 60 FPS or a complete stutter fix.**

Existing game files, saves and caches are retained by updates. Keep your cache.
For troubleshooting, create `/data/mw3-ps4/disable-reload-speaker` or
`/data/mw3-ps4/disable-lightbar` and restart to disable that feature. Remove the
file and restart to restore it. Old `test-reload-speaker` files are no longer
required and can be removed. See the [release changelog](docs/RELEASE-ALPHA-2.md).

Later missions and mission transitions still need testing. Shader caching may
make repeat visits smoother; first-time effects can still stutter.

<p align="center">
  <img src="docs/media/ps4/icon0.png" alt="MW3 Recompiled launcher icon" width="192">
  <br><sub>Project artwork · not gameplay screenshots</sub>
</p>

## Found a bug?

[Open an issue](https://github.com/the-drk/mw3-recomp/issues) with your PS4 model,
firmware, mission and what happened. If possible, attach `mw3-boot.log` and
`boot-trace.log` from `/data/mw3-ps4/`. **Do not upload game files.**

## Community

[Join our Discord](https://discord.gg/fcdD5g6vV) to discuss issues, ongoing
development, and ideas for future work.

## Credits

Built on [yassinsolim/mw3-recomp](https://github.com/yassinsolim/mw3-recomp),
[mw2-recompiled](https://github.com/PaulCombal/mw2-recompiled),
[mw3recomp](https://github.com/the-drk/mw3recomp),
[ps4-kit](https://github.com/iHaiDeeZ/ps4-kit),
[XenonRecomp](https://github.com/hedge-dev/XenonRecomp) and
[Xenia](https://github.com/xenia-project/xenia).
Related work: [LibertyRecomp](https://github.com/OZORDI/LibertyRecomp) and
[gta4-ps4](https://github.com/plastikman/gta4-ps4).

[GPL-3.0-only](LICENSE) · [Third-party notices](THIRD_PARTY.md)

Unofficial fan project. Not affiliated with Activision, Infinity Ward,
Sledgehammer Games, Microsoft or Sony. Trademarks belong to their owners.
