# OpenPhantom: Star Wars Episode I, The Phantom Menace PC fixes and modding tools

[![Latest Release](https://img.shields.io/github/v/release/OpenPhantom/OpenPhantom?style=for-the-badge&label=Latest-Release)](https://github.com/OpenPhantom/OpenPhantom/releases/latest)
[![All Downloads](https://img.shields.io/github/downloads/OpenPhantom/OpenPhantom/total?style=for-the-badge&label=Downloads)](https://github.com/OpenPhantom/OpenPhantom/releases)
[![GitHub Stars](https://img.shields.io/github/stars/OpenPhantom/OpenPhantom?style=for-the-badge&label=Stars)](https://github.com/OpenPhantom/OpenPhantom/stargazers)
[![License](https://img.shields.io/github/license/OpenPhantom/OpenPhantom?style=for-the-badge)](https://github.com/OpenPhantom/OpenPhantom/blob/main/LICENSE)

> **OpenPhantom 2.0.3 is out!** It fixes two crashes that stopped the game from starting on some PCs. It also has everything from 2.0.2: skies for the levels, characters that were cut from the game, quick load and a long list of fixes. If you already have the game installed, you don't need the disc to update. **[Get the latest release](https://github.com/OpenPhantom/OpenPhantom/releases/latest)**
>
> **What comes next:** this is likely the last patch update, or one of the last. We're working on a beta of our new engine and a beta of our editor, so that you can start playing with both.

OpenPhantom is a PC fix and modding project for Star Wars Episode I: The Phantom Menace (1999). It gets the original PC game running on Windows 10 and Windows 11, and on Linux and Steam Deck through Proton, with a modern installer that works from your original CD, widescreen and ultrawide resolutions, uncapped FPS, a corrected field of view, mouse look, and working music and video. Alongside the fixes, OpenPhantom is building a new engine for the game, with tools for modding, editing and extending it.

**[Download the latest release](https://github.com/OpenPhantom/OpenPhantom/releases/latest)** · [Installation guide](https://github.com/OpenPhantom/OpenPhantom/wiki/Installation-Guide) · [Multiplayer guide](https://github.com/OpenPhantom/OpenPhantom/wiki/Multiplayer-Guide) · [Discord](https://discord.gg/73UbZN2y7x) · [Website](https://swopenphantom.org/)

The project has two parts. The legacy patches are useful today: they modify the retail executable in memory so the game you already own runs with modern fixes. The new engine is the long-term work: a modern engine of our own that plays the game from your own copy, built for deeper modding and new features.

<img width="1920" height="400" alt="Star Wars Episode I: The Phantom Menace running at ultrawide resolution with OpenPhantom." src="https://github.com/user-attachments/assets/ad9cd6fb-8bcd-4b25-8d0a-65e221888bfc" />

*Ultrawide support with OpenPhantom.*

<img width="1920" height="1080" alt="Star Wars Episode I: The Phantom Menace running in 4K with expanded draw distance using OpenPhantom" src="https://github.com/user-attachments/assets/8ffa0c2f-d9a4-439c-a880-6eb123f29090" />

*4K rendering with expanded draw distance.*

<img width="1920" height="1080" alt="Star Wars Episode 1 The Phantom Menace Screenshot 2026 09 14 - 11 16 27 84" src="https://github.com/user-attachments/assets/59fd4625-e932-47fa-ad1a-18be13ede3e0" />

*Free camera, no clip and photo mode.*

<img width="1920" height="1080" alt="Star Wars  Episode 1 The Phantom Menace Screenshot 2026 10 01 - 21 21 52 11" src="https://github.com/user-attachments/assets/02f6c873-99b4-40aa-b792-3855fdf21075" />

*Multiplayer Mode*

<img width="1920" height="1080" alt="Star Wars Episode I: The Phantom Menace with snow, Santa hats, a snowman and candy cane lightsabers in OpenPhantom" src="https://github.com/user-attachments/assets/2c0d3404-0c75-46a9-95fe-80b8d39979c5" />

*Snow, Santa hats, usable snowballs and candy cane lightsabers, all off until you turn them on.*

**Want to play?** Download the [latest release](https://github.com/OpenPhantom/OpenPhantom/releases/latest) and run the OpenPhantom installer. It installs the original game from your own disc and applies the available patches and fixes for modern Windows PCs. You don't need to build anything from source.

## What's Included

| | |
|---|---|
| [`installer/`](installer/) | **Working** A wizard that installs the game from your own disc and then the parts of the patch you tick. It carries no game data; the disc is read on your machine. Everything it installs is inside the installer and nothing is downloaded. See its [README](installer/README.md) |
| [`legacy/`](legacy/) | **Working** Fixes that patch the original 1999 executable in memory: field of view, resolutions, frame rate, mouse look, music, decals and more. A loader and one DLL per feature, built with CMake. See its [README](legacy/README.md) |
| `engine/` | The new engine. In development, not released yet |
| `editor/` | Tools for maps, assets and game content. In development, not released yet |

## Version numbers

The patch and the installer have **two separate version numbers**. They always did, apart from one
release.

| | numbering | tags |
|---|---|---|
| the patch, `legacy/` | `1.0.x` | `v1.0.0`, `v1.0.1`, `v1.0.2`, `v1.0.3` |
| the installer that carries it | `2.0.x` | `i2.0.0`, `i2.0.1`, `i2.0.2`, `i2.0.3` |

The installer's first number is always one higher than the patch's, and the other two are the
same. The DLLs carry the **patch** number, so a DLL's properties and the first line of
`engine_fixes.log` say `1.0.3` while the installer that delivered them says `2.0.3`. Before
1.0.0, which brought the multiplayer, the patch ran from `v0.2.0` to `v0.4.3` and the installer
from `i1.0` to `i1.4.3`.

**One release merged the two into a single number**, published as `v1.5.0` and `i1.5.0`. That's
been undone. On GitHub that release is now **`v0.4.1` and `i1.4.1`**, and the one after it is
`v0.4.2` and `i1.4.2`.

**Only the release name changed; nothing was rebuilt.** The installer in that release still reports
`1.5.0` in its properties and in Add and Remove Programs, because it's the same file. If you have it
installed, that's why the number doesn't match the release name.

The installer doesn't compare version numbers. It finds an existing installation by its
application id and asks what you want to do with it.

## Documentation

Full guides for installation, usage and configuration are in the
[wiki](https://github.com/OpenPhantom/OpenPhantom/wiki):

* [Installation Guide](https://github.com/OpenPhantom/OpenPhantom/wiki/Installation-Guide)
* [Multiplayer Guide](https://github.com/OpenPhantom/OpenPhantom/wiki/Multiplayer-Guide)
* [Currently working on, with spoilers](https://github.com/OpenPhantom/OpenPhantom/wiki/Currently-Working-On-Spoilers)
* [Known Issues](https://github.com/OpenPhantom/OpenPhantom/wiki/Known-Issues)
* [Reporting Issues with the OpenPhantom Patches](https://github.com/OpenPhantom/OpenPhantom/wiki/Issues)

## Goals

* Build a new engine of our own that plays The Phantom Menace from your own copy of the game. It ships no game data, and it will be open source once it is far enough along.
* Keep the original gameplay. If the 1999 look or feel was intended, it stays.
* Run natively on Windows and Linux, with the Steam Deck as a first-class target: 64-bit, Direct3D 11, Direct3D 12 and Vulkan, and every kind of controller.
* Use modern hardware properly, several cores included, so large levels and long draw distances run smoothly.
* Build an editor for maps, models, dialogue and the game's content, from a single pickup to a whole level.
* Support community modding, and stay open to contributions.
* Keep the legacy patches working for the game as it is today, until the new engine replaces them.

## Getting involved

This is a community project. Code, documentation, tests, tooling, research notes and good bug
reports are all welcome, and you don't need to know the engine to start.

[`CONTRIBUTING.md`](CONTRIBUTING.md) has how we work: how to report something usefully, what a
pull request needs, and the ground rules for working against a binary you do not have the source
to. Each component adds its own rules on top: `legacy/CONTRIBUTING.md` for the engine fixes and
`installer/CONTRIBUTING.md` for the installer.

The most useful thing right now is testing. Every fix has been played in a full installation, and
each one's README says what was checked. But a couple of machines isn't everywhere, so a report of
what happened on yours, with `engine_fixes.log` attached, helps a lot. The log names the build each
fix came from, which is usually the first thing we need to know.

## Discord

The Phantom Discord is where the community talks: players, modders and developers sharing videos,
mods and ideas. As OpenPhantom grows it is also where development updates, custom content and
tools land.

**https://discord.gg/73UbZN2y7x**

## You need your own copy of the game

OpenPhantom ships no game data. No assets, no executables, no extracted files, nothing
proprietary, in the repository or in a release. Everything here operates on files you already own,
and you need a legally obtained copy of *Star Wars Episode I: The Phantom Menace* for PC to use
any of it.

## Legal

An independent fan project. Not affiliated with, endorsed by or sponsored by LucasArts, Lucasfilm
Ltd or Disney. All trademarks, game titles and related intellectual property belong to their
respective owners. OpenPhantom claims no ownership of any original game content and redistributes
none of it.

## Licence

OpenPhantom is made of separate programs, and they do not all have the same licence:

| Part | Licence | Source code |
|---|---|---|
| The patches, `legacy/` | [MIT](LICENSE) | here |
| The installer, `installer/` | [MIT](LICENSE) | here |
| OpenPhantom Engine | its own terms for now, GPLv3 once the source is out | closed for now |
| OpenPhantom Editor | its own terms for now, GPLv3 once the source is out | closed for now |
| OpenPhantom Mod-Loader | its own terms for now, GPLv3 once the source is out | closed for now |

**MIT, for the patches and the installer:** free to use, modify and distribute, provided the licence
notice travels with it. The MIT licence that GitHub shows for this repository means these two.

**The Engine, the Editor and the Mod-Loader** stay closed while we are still building the main
parts, so that nobody spends time on something we are already working on. Once they are far enough
along, all three will be open source under the GPLv3, with an added rule that protects our names.

The MIT licence covers our own source code only. It grants nothing regarding the original game, its
assets, or anything else its rights holders own, and it does not cover the third-party code the
project carries: the HACL* sources in `legacy/src/third_party/hacl/`, which are MIT, with KaRaMeL
headers under Apache 2.0 and MIT; Mbed TLS, which the build downloads and links into
`multiplayer.dll` under Apache 2.0; and the third-party binaries the installer carries in
`installer/dist/`, which are each under their own terms and include GPL and proprietary
components. [legacy/dist/THIRD-PARTY-NOTICES.txt](legacy/dist/THIRD-PARTY-NOTICES.txt) names
what the patch carries, and [installer/THIRD-PARTY-NOTICES.md](installer/THIRD-PARTY-NOTICES.md)
names the rest and records what a release has to ship alongside the installer to satisfy them.

## Contact

General enquiries and feedback: **openphantom@proton.me**

For anything technical, open an issue here; more people will see it and it stays searchable.
