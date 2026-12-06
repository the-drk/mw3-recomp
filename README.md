<p align="center">
  <img src="docs/media/ps4/banner.png" alt="MW3 Recompiled for PS4 — Campaign Alpha" width="100%">
</p>

<p align="center">
  <a href="https://github.com/the-drk/mw3-recomp/releases/tag/v0.1.0-alpha.1"><b>Download Alpha 1</b></a>
  &nbsp; · &nbsp;
  <a href="https://github.com/the-drk/mw3-recomp/issues">Report a problem</a>
  &nbsp; · &nbsp;
  <a href="https://discord.gg/fcdD5g6vV">Join Discord</a>
  &nbsp; · &nbsp;
  <a href="docs/PS4-DEVELOPMENT.md">Developer docs</a>
</p>

# COD MW3 for PS4

Play the **Modern Warfare 3 (2011) campaign** on a homebrew-capable PS4.
An early, unofficial port with working graphics, sound and controller support.

> **Alpha:** expect occasional frame drops and bugs. Tested on PS4 Pro;
> the full campaign has not been verified. Campaign only; rumble is disabled.

## Get started

1. Download and install the `.pkg` from [Releases](https://github.com/the-drk/mw3-recomp/releases/tag/v0.1.0-alpha.1).
2. Copy your extracted **Xbox 360 MW3** game files, including `default.xex`, to
   `/data/mw3-ps4/game/` on your PS4.
3. Launch the app and play. **OPTIONS = Start**, **touchpad click = Back**.

You need your own legally obtained copy of the supported game. Original game
files are **not included**. See the [setup guide](docs/PS4-SETUP.md) if you need help.

## What works

- Campaign gameplay with sound and native controller support.
- Death, respawn and checkpoint progression tested in a 30-minute session.
- No play timer in Alpha 1. Close the app through the PS4 home screen.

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
