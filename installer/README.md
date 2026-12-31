# Installer

A Windows installer for the retail game, written for Inno Setup. It installs the 1999 game from the
player's own disc and then whichever parts of the OpenPhantom patch were ticked.

|  |  |
|---|---|
| Form | Inno Setup script plus one small C helper, `is3_extract` |
| Input | the original PC disc, or a mounted image of it. An update of an installed game needs neither |
| Output | `output/OpenPhantom_Installer.exe` |
| Carries | everything it installs: the extractor, the patch, libVLC, FFmpeg, DSOAL, dxwrapper and the saved games. No game data |
| Fetches | nothing, during installation or afterwards. In the game, `update_notice` reads one small text file a day to see whether there is a newer version, and the multiplayer talks to its relay in a public session |

**You need your own copy of the game.** No game data, no executable and no patched binary is included
here or distributed with this project.

## What it installs

From the disc: the launcher, the program and the runtimes beside it, the music and cutscene audio,
the localisation archive and the data tree. The C helper unpacks `big.lab` from
`GAMEDATA\GOBS\BIG.Z` while the wizard runs.

`BIG.Z` and `MENACE.DAT` are left behind, about 747 MB between them. `BIG.Z` is 711 MB on the
pressing although its archive is only the first 81 MB, and `MENACE.DAT` starts out byte identical to
it and stops short of the archive's end, so nothing can read it.

The registry entry the game reads for its CD path is pointed at the installation folder, which
removes the need for the disc in the drive.

Everything else ships inside the installer, in `dist/`. Nothing is downloaded at any point, so an
installation is reproducible years from now, with no dependence on somebody else's hosting.

## Components

Three tiers. Part of the patch and not unpickable: the graphics wrapper, the two crash repairs, the
crash reporter and the three audio repairs. Recommended, so a full installation takes them:
resolution, frame rate, field of view, HUD scaling, decals, view distance, the ground clip repair,
the conversation animation repair, the camera handback repair, the skies and the Christmas set. The
last two each bring the developer overlay with them. Offered but not ticked: large
textures, input, sound, the movie player, dismemberment, the developer overlay, the diagnostics,
the multiplayer, and a set of finished saved games.
The tiers are the `Types:` column of each row in `src/openphantom_patch.iss`, which is the list to
trust over this paragraph.

What each fix does is in [`legacy/README.md`](../legacy/README.md), and each has a `README.md` beside
its own source. This directory does not repeat those.

The wizard asks three questions of its own and writes the answers into the settings files: how the
cutscenes are scaled (`[fmv_player] Scaling`), the frame rate cap (`[framerate_fix] TargetFps`,
`MatchDisplayRefresh` and `RefreshDivisor`, where the default answer is the screen's own rate with
the fraction left automatic), and the starting resolution, one pair of keys in the game's own
`obi.ini`, whenever the resolution patch is installed. A folder whose game already has a resolution
of the player's starts that page on "Leave the setting as it is", so a reinstall keeps it.

**The player's controls are theirs.** The installer never writes a key or pad binding on Windows. Up
to `2.0.1` a component ticked in a full installation wrote a PlayStation controller layout into
`obi.ini`, and every update put it over the bindings a player had made. The layout is a row of the
dev menu now, `PS1 controller layout` under Controls, off until somebody turns it on. Under Wine one
binding is written, once: up to `2.0.1` the installer set D-pad up to none there, because the game
read it as held down. `enhanced_input` repairs that now, so an update binds it to walking again, and
a player who sets it to none afterwards keeps that.

## A folder that already holds the game

The wizard asks what to do with it, after the folder page and before the disc page:

| choice | disc | what happens |
|---|---|---|
| Update, preselected | not needed | the patches are replaced and everything else is left alone |
| Delete it first | needed | a fresh installation, with the saved games, films and controls carried over |
| Install over it | needed | the disc is copied over what is there |
| A different folder | | back to the folder page |

The update row is greyed out when `WMAIN.EXE`, `big.lab`, `LOCALIZE.LAB` or `GAMEDATA` is missing,
because a folder like that can only be repaired from the disc.

**An update keeps every setting.** The new `engine_fixes.ini` and `dxwrapper.ini` are installed and
the values of the old files are then written into them, so a new setting arrives with its standard
value and a choice the player made stays. `src/kept_settings.iss` holds the two exceptions: a
setting no DLL reads any more is left behind, and in a file older than `1.0.0` a value that is still
the old standard takes the new one. The questions about the films, the frame rate and the resolution
are not asked again. A part the player left out last time starts unticked, and a new part starts
ticked.

**The two choices that use the disc keep the controls.** They start from the new `engine_fixes.ini`
and carry over the settings named in `KeptControlSettings`: free look, strafe, the camera follow,
the air steer, the mouse speed, the pad's tuning, and the keys for the dev menu, the spawner and the
chat. The picture, frame rate and fog settings start again.

Either way the old file is beside the new one as `engine_fixes.ini.previous`.

## Version numbers

The installer and the patch it carries have a number each, and the installer's follows the
patch's: its first number is one higher and the other two are the same. Patch `1.0.0` ships in
installer `2.0.0`, and patch `1.0.1` would ship in installer `2.0.1`. Both are set by hand:

| where | what it holds |
|---|---|
| `AppVer` in `openphantom_installer.iss` | the installer's own number |
| `src/is3_extract/version.rc` | the same number, stamped into the extractor's version resource |
| `PatchVersion` in `src/openphantom_patch.iss` | which patch release `dist/patch` was taken from |
| `OPENPHANTOM_VERSION` in `legacy/CMakeLists.txt` | the patch's number: every DLL's version resource, and the log header |

The values are in those files and not repeated here, where a copy went stale twice. The script
checks the rule when it is compiled and stops when `AppVer` and `PatchVersion` break it.

**The binaries carry the patch's number.** The DLLs are the patch, so their version resources and
the first line of `engine_fixes.log` read the patch's number, while the installer that delivered
them reads its own. Two numbers on one machine is the cost of two lines, so both are written down
here.

**Earlier releases were numbered on two lines of their own**, `1.4.x` for the installer and
`0.4.x` for the patch, and one was published with the two merged, as `v1.5.0` and `i1.5.0`. That
release is renamed on GitHub to `v0.4.1` and `i1.4.1`. The rename is presentational: the installer
in that release was not rebuilt and still reports `1.5.0` in its own properties, because re-cutting
it would change every hash and the file is already referenced from ModDB and PCGW. `2.0.0` sits
above all of them in Add/Remove Programs.

Nothing in the installer compares versions. An existing installation is found by `AppId` and the player
is asked what to do with it, so no number decides whether an install is allowed, and the renumbering
cannot block anybody.

## Building

```sh
cmake -S src/is3_extract -B src/is3_extract/build -A Win32
cmake --build src/is3_extract/build --config Release
ISCC openphantom_installer.iss
```

`-A Win32` is not optional; the game is 32 bit and so is everything this project ships. The result is
`output/OpenPhantom_Installer.exe`, and no build output is tracked here.

Installer 2.0.0 and 2.0.1 are signed. The Christmas Beta is not, and releases are unsigned for now.
For a signed build, with the signing service connected, so the certificate is in the personal store
with its key, this replaces the last line above:

```sh
powershell -ExecutionPolicy Bypass -File sign_installer.ps1 -Certificate <file.cer or thumbprint>
```

Inno then signs the uninstaller before embedding it, and Setup after that, and the script refuses to
finish unless the result verifies, was signed by that certificate and carries a timestamp. A plain
`ISCC` build still works and says in its output that it is not signed.

A test build handed out between two releases gets a name behind its number, and its patch files can
come from a folder of their own, so `dist/patch` stays as the last release had it:

```sh
ISCC "/DAppLabel=Christmas Beta" "/DPatchSrc=<folder>" openphantom_installer.iss
```

The DLLs in that folder are built with `-DOPENPHANTOM_LABEL="Christmas Beta"`, so they say the same.

Built with Inno Setup 7.0. Nothing here needs a recent feature any more now that the download
and archive-extraction flags are gone, but that is the version it is compiled and tested with.

## Structure

```
openphantom_installer.iss  the entry point: the disc, the registry, the shortcuts, the wizard
sign_installer.ps1         builds the same script signed, and checks the signature
dist/                      everything the installer carries; nothing is downloaded at install time
  patch/                   the OpenPhantom patch, unpacked from its release archive
  dxwrapper/               DirectDraw-to-Direct3D translation (ini edited, see the notices)
  vlc/                     33 files of libVLC, for the cutscene player
  ffmpeg/                  FFmpeg, for converting the cutscenes; installed beside libVLC
  dsoal/                   DSOAL and OpenAL Soft, for 3D sound
  saves/                   a save at the start of each chapter
source/                    corresponding source for the GPL and LGPL parts of dist/, pinned to
                           the revisions they were built from; ships with every release
THIRD-PARTY-NOTICES.md     what is in dist/, under what licence, and what a release must ship
src/
  openphantom_patch.iss    the patch and the libVLC runtime
  dsoal.iss                the audio wrapper
  complete_saves.iss       the optional saved games
  is3_extract/             the extractor, a small C project of its own
output/                    the built installer, ignored
```

One subject per file, so a new patch release touches one of them and a new carried component
touches one of them.

## Updating a carried component

Replace its folder under `dist/`, then update its row in `THIRD-PARTY-NOTICES.md` and in
`dist/THIRD-PARTY-NOTICES-Installer.txt` with the new version, and refresh the corresponding source
archive under `source/` where the licence asks for it.

`dist/patch/` is refreshed wholesale from a build of `legacy/`, so anything else kept in that folder
is destroyed on the next refresh; that is why dxwrapper has a folder of its own.

Three things do not survive a refresh on their own and have to be re-applied: the settings in
`dxwrapper.ini` that differ from the file upstream ships and the two bytes changed in
`dxwrapper.dll`, both described in `THIRD-PARTY-NOTICES.md`, and any component whose destination
folders are derived and not written out, currently the libVLC plugins. Diff the shipped ini against
the one inside the release archive; do not work from a list, upstream adds settings between
releases, and a new one arrives with its own default only if the file is rebuilt from theirs.

## Testing status

Checked without installing anything: the script compiles with no warnings under Inno Setup 7.0,
every component named by a file row is declared, every file row has a file and every file in
`dist/patch/mods` has a row, and both languages carry every message. The extractor is verified
against a retail pressing, where `BIG.Z` produces a `big.lab` of 120,859,357 bytes, byte identical
to a known good copy, and it imports nothing but `KERNEL32.dll`, so it runs on a machine that has
no Visual C++ runtime installed.

**Installed from and played.** A pre-release build, one without the multiplayer, was installed in
full into a fresh folder and the game played from it: the log shows every DLL loading and arming,
the subtitles resolving all twelve of their sites, the music heartbeat never stalling, and the panel
opening. Earlier builds of this same script were also installed with the network disconnected, on
a different target folder, and completed without pausing for anything; that is the claim the
offline form exists to support and nothing in the script has since touched a network.

**The bundled saved games never overwrite a slot the player already has.** They used to: the copy
went through the same helper the carry-over restore uses, which overwrites because that is what
restoring somebody's own files back needs, and a returning player updating a patch lost slots 1 to
11 while the error text on that very copy promised their saved games were not touched. A second
run over a folder that already held all eleven slots now reports `complete_saves: 11 carried, 0
written, 11 slots left alone because the player already had a save there`, and the saves loaded
in the game afterwards were the player's own progress, not the bundled chapter starts.

**A saved game carries the level it was made in, so the bundled saves open the shipped levels and
no others.** A modded level file cannot be entered from a save of the unmodded game, the bundled
ones included; it has to be entered from a new game, and the developer menu's Level selection
group is how a new game gets there. That is a property of the game's save format, not of these files.
`SetupLogging` is on because of this: the first installation to exercise the skip produced nothing
to read the decision in.

**The update was run on made-up game folders.** A copy of this script with its own `AppId`, no
administrator rights and a stand-in for the extractor updated a folder from `1.0.1` with settings
changed by hand, one from `0.4.1`, one from `0.4.3` as it shipped, a second time over its own result,
an installation with parts left out, and a game that never had the patches. The game's files, saved
games and films were unchanged each time and the settings came out as described above. A folder with
parts of the game missing was refused without a disc, with nothing deleted, and installed fresh with
one, its saved game and film carried out and back. The page was looked at in both languages.

**And on a real installation.** On 2026-12-29 the installer updated a game with the Christmas Beta,
`1.0.1`, without the disc. All 36 modules were the new ones, every setting the old file had was
kept, `obi.ini` was unchanged, the saved games were there, and the game started.

**Still not watched.** A run that succeeds does not exercise a branch it never reached, and these
were not reached: detecting a graphics wrapper that belongs to somebody else, the confirmation
before a folder is deleted, and retiring a
controller wrapper an older version of this installer left under the name `winmm.dll`. Each of them
stops, but a branch nobody has taken is a branch nobody has watched.

If you exercise one, say which, and say what the folder looked like beforehand.

## Legal

An independent fan project, not affiliated with, endorsed by or sponsored by LucasArts, Lucasfilm or
Disney. All trademarks belong to their owners. No game content is included or redistributed.
