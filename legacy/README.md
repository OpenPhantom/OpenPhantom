# Legacy engine fixes

Fixes for the original 1999 engine of *Star Wars Episode I: The Phantom Menace*, so the retail game
runs properly on a current machine. This is not the new OpenPhantom engine and it does not
replace it: it is a loader and a set of small DLLs that patch the retail executable in memory.

Nothing on disk is modified. Drop the loader next to `WMAIN.EXE`, put the fixes you want in
`mods\`, and each one patches the image as the game starts. Delete a DLL and its fix is gone.
Delete the loader and the game is as it shipped.

|  |  |
|---|---|
| Target | `WMAIN.EXE`, 829,952 bytes, MD5 `7c5af8428c19b17cca09ae3a49bd10ef` |
| Form | a 32 bit `dinput.dll` loader plus one DLL per feature. No launcher, no injector, no admin rights |
| Build | CMake and the MSVC x86 toolset |
| Tests | console programs under `unittests/`, none of which needs the game |

The English and German retail releases are byte identical, so that one MD5 covers both.

**You need your own copy of the game.** No game data, no executable and no patched binary is
included here or distributed with this project.

## What the fixes do

| DLL | What it does |
|---|---|
| `variable_fov` | A field of view you can set, corrected for your aspect ratio, with a real slider in the game's own video options screen |
| `enhanced_resolution` | Modern resolutions in the options screen, and a mouse pointer that stays in the window |
| `framerate_fix` | A free render rate that does not change how the game plays |
| `hud_ratio_scaling` | One size knob for the HUD, and text that is not stretched on a wide screen |
| `view_distance_fix` | Draw distance and fog, coupled so that raising one is not wasted, with a watchdog on the limits they run into |
| `enhanced_input` | Mouse look, sideways walking and free look, faster turning while running, and a key to hold for the original movement |
| `dismemberment` | Lightsaber dismemberment: the limb the blade actually hit, and only on the killing blow |
| `imuse_fix` | Pauses the music when the game loses focus, and stops the music thread locking itself up |
| `sfx_volume_save_fix` | Keeps the SFX volume you set, which the original wrote back wrongly and then never applied on load |
| `decal_fix` | Restores blast marks, scorch marks and blob shadows, which a Direct3D 9 translation layer drops, and stops the wet footprints a body left for the first eight seconds after launch |
| `controller_input` | Right stick looks around, Start pauses, the triggers roll, reading the pad directly with no wrapper DLL of any kind. Rumble can be switched on |
| `fmv_player` | Plays the pre-rendered movies through a modern decoder in a window over the game, for any movie you have converted yourself |
| `dialogue_anim_fix` | Stops a character's talking animation carrying on after their line, in the two scenes where the script leaves it parked |
| `dialogue_menu_fix` | Keeps a conversation open while the character's first line is still being spoken, instead of releasing you and starting the line again. The blaster traded for the krayt dragon tooth can be collected |
| `crt_copy_fix` | Repairs an inlined copy loop that reads four bytes before its source, in 40 places |
| `ground_clip_fix` | Stops a character the engine never collision tests from being pushed down through the floor it stands on, which is how a seated character can be walked under the level a fraction at a time. Also keeps a swimmer in the level when the pool drains, and a droid behind the railing in the first level's hangar |
| `render_guard` | Bounds two unbounded writes in the deferred face path, repairs an undefined depth comparison answer, draws the engine's flat screen quads with vertices Intel's driver accepts, balances the x87 stack the halo draw left one short, and culls the halo the engine built from stale stack, the beam out of Obi-Wan's hand. Shows the loading picture between two levels, which the wrapper refused to put on the screen |
| `effect_clock` | Puts three effects that re-roll once per rendered frame back on the rate they were authored for |
| `large_textures` | Lifts the 256 pixel ceiling on texture pages, so replacement artwork can be larger than 1999 hardware allowed |
| `dev_overlay` | A panel over the running game, opened with F6 or the key below Escape: the game's own cheat codes, the ten this project adds, every OpenPhantom setting on a row, a free camera, a level to start a new game at, quick load, the characters and models the game never shows, saved controls and a support file |
| `editor_b3d_compatibility` | Draws a sky behind a level: the one a level saved by the editor carries, or one of eight made here, picked in the developer menu. Off until one of the two is there, so the game's own levels look as they shipped |
| `multiplayer` | Co-operative play for up to four players, over the LAN or through a relay, with a lobby in the game's own menu. See its README |
| `update_notice` | A box at the start when a newer version is out, with a button for the download page. Reads one text file from GitHub once a day; it installs nothing and can be switched off |
| `crash_report` | On a crash: exception code, address, module, registers and the engine frames from the stack |
| `sound_lifetime_fix` | Stops a pinned voice keeping the address of a local whose function has returned, which crashed a load made with blaster bolts in flight. Background sounds that lack their loop setting no longer stop and start again |
| `camera_handback_fix` | Gives the camera back after a conversation that took it and never returned it |
| `snow_mode` | Christmas snow, falling around the camera and lying on the floors, behind one switch that is off by default; in multiplayer each player turns it on for themselves |
| `santa_hats` | A Santa hat on every character's head, built in code and following animation and cutscenes, behind one switch that is off by default; in multiplayer each player turns it on for themselves |
| `snowballs` | Grenades, thermal detonators and Gungan energy balls are snowballs on the ground, in the hand, on the status bar and in flight, and burst into snow with sounds to match, behind one switch that is off by default; they hurt as much as grenades, and in multiplayer each player turns it on to see it |
| `candy_canes` | Lightsaber blades are candy canes, striped and with a hooked end, behind one switch that is off by default; the reach and the damage are unchanged, and in multiplayer each player turns it on to see it |
| `presents` | The pickups are wrapped presents, in the colours of what is inside, behind one switch that is off by default; what they give is unchanged, and in multiplayer each player turns it on to see it |
| `holiday_bolts` | Blaster bolts are red and green in turn, behind one switch that is off by default; the aim and the damage are unchanged, and in multiplayer each player turns it on to see it |
| `jingle_bells` | Sleigh bells on a lightsaber's swing and on a pickup, made in code and played along with the game's own sounds, behind one switch that is off by default; in multiplayer each player turns it on to hear it |
| `snowmen` | Snowmen at fixed spots outdoors in the eight levels that have snow, lit as the floor is, behind one switch that is off by default; they are a picture only and stop nobody |
| `santa_sleighs` | STAPs, tanks, MTTs and the Coruscant taxi look like Santa's sleighs, and the player can fly one parked nearby, from a controller or the keyboard; two switches, both off by default. In multiplayer each player turns the look on to see it, and the one to fly is single player only |
| `diagnostics` | Observation only, per subsystem, off by default |

Each directory under `src/mods` has a `README.md` with its settings, the engine locations it
touches, and what has and has not been tested.

## Building

You need **CMake 3.15 or newer** and **Visual Studio 2019 16.8 or newer** with the **x86** (32 bit)
C++ toolset. That compiler version is the floor because the compile time layout checks need C11.

The game is 32 bit, so the DLLs must be too. `-A Win32` is not optional, and CMake stops with an
explanatory error if you leave it out.

```sh
cmake -S . -B build -A Win32
cmake --build build --config Release
ctest --test-dir build -C Release
```

That produces `build/dist/`, laid out the way an installation is: `dinput.dll` at the top, one DLL
per feature in `mods/`, and the standalone scripts in `tools/`. Nothing is installed for you, and no
build output is tracked in this repository.

The first configure downloads one library: Mbed TLS 4.1.1, the release archive from
`github.com/Mbed-TLS/mbedtls`, for the TLS client in `multiplayer.dll` that fetches the relay's
key. The configure refuses the archive unless its SHA-256 is the one
`src/third_party/CMakeLists.txt` names. To configure without the network, unpack that same release
and name its folder:

```sh
cmake -S . -B build -A Win32 -DFETCHCONTENT_SOURCE_DIR_MBEDTLS=<folder>
```

CMake then uses the folder as it is and checks no hash.

## Installing

1. Copy `build/dist/dinput.dll` next to `WMAIN.EXE`.
   **If a `dinput.dll` is already there, rename it to `dinput_orig.dll` first; do not overwrite
   it.** Graphics wrappers and ASI loaders want the same slot, and the loader forwards
   every DirectInput export to whatever it finds under that name, so the previous occupant keeps
   working.
2. Copy the DLLs you want from `build/dist/mods/` into `<game>\mods\`.
3. Copy `dist/engine_fixes.ini` and `dist/characters.ini` next to `WMAIN.EXE`.
4. Start the game.

`build/dist/tools/` is only needed for `fmv_player`, which is the one fix that does nothing until
you have converted something. Copy it to `<game>\tools\` and read that fix's own README.

## Configuration

`engine_fixes.ini` sits beside `WMAIN.EXE`, one section per DLL, named after that DLL. The copy in
`dist/` is meant to be playable as it stands: every repair on, every measurement off. Each key
carries a short comment, so the file is also the reference.

The file is optional. A missing ini behaves like the shipped one, with one class of exception.

**Anything that changes how the game plays ships off**, because it is a different game rather
than a repaired one: free look, sideways walking, the camera that follows your heading and the
air steer (`[enhanced_input] FreeLook`, `Strafe`, `CameraFollow`, `AirControl`) and lightsaber
dismemberment (`[dismemberment] Mode`). Each has a row in the developer menu, and the first two
have a check box on the game's own controls screen when `MenuWidgets=1`. Mouse look is the one
setting that changes play and ships on (`MouseLook=1`), because a fresh install is asking for a
game that can be played with a mouse; its code default is off, so an ini that predates the key
leaves the game as it shipped, and the comment above the key says so.

**Little writes to disk while you play.** Every measurement is off. Each DLL logs its install to
`engine_fixes.log` and then writes only on an event worth a line: a level opening, a cutscene, the
frame cap stepping, a dialogue the animation fix acted on, a halo it culled. That is enough for a
bug report and costs nothing during play. `[crash_report]` is on for the same reason: it does
nothing at all until the process dies.

`fmv_player` writes one line per cutscene naming either the file it played or the file it looked
for and did not find, on purpose: this is the one fix whose most likely failure is to install
correctly and then quietly do nothing, and a log that goes silent after installing is what that
failure looks like. A handful of lines per playthrough is the cost of being able to tell the
two apart.

When you upgrade, keep your own ini and copy across any keys the new version added. Nothing
rewrites your file for you.

## If a fix does not take

Read `engine_fixes.log`. Every DLL logs the branch it took as well as the result, so a fix that
did nothing says which site failed to resolve. A byte pattern that does not match exactly once
disables that one patch and leaves the engine untouched; the other fixes carry on. That is the
designed behaviour on an executable these patterns were not cut from.

## Project structure

The tree is laid out the way the artefacts are installed, so a path tells you where its output
goes:

```
CMakeLists.txt         project settings and compiler flags, nothing else
README.md
CONTRIBUTING.md        the coding rules, and why each one exists
dist/
  engine_fixes.ini     the configuration that ships with a release
  characters.ini       what each actor's animation ordinals mean, read by the character roster
                       in common; an actor missing from it falls back to the convention
src/
  common/              static library, linked into every DLL and every test
  loader/              builds dinput.dll, installed next to WMAIN.EXE
  mods/
    variable_fov/      builds mods\variable_fov.dll
    enhanced_input/    builds mods\enhanced_input.dll
    ...                one directory per feature DLL
  third_party/         code that is not this project's own, for multiplayer.dll and its tests
unittests/             pure logic, runs without the game
```

### Three layers, and why

**`src/common` is the shared layer.** It is a *static* library, so each DLL links its own copy.
That is deliberate: there is no runtime library that everything else needs, no version to keep in
step, and deleting one fix cannot break another. Small modules, one job each:

| Module | Job |
|---|---|
| `host_image` | Where the game is: base address, code section, its directory |
| `signature` | Find engine code by what it looks like, never by where it used to be |
| `memory` | Range checks and page protection |
| `patch` | Every write into engine memory goes through here, with a journal for a feature that writes several places and has to put them all back |
| `detour` | Inline hooks that several DLLs may place on one function |
| `frame_hook` | Call me once per rendered frame |
| `logging` | One log file, one prefix per DLL |
| `ini` | One ini file, one section per DLL |
| `menu_patcher` | Append widgets to one of the game's own menu screens |
| `platform` | Whether this is Wine, so a fix for a Wine defect applies there and nowhere else, and whose window is in front |
| `import_patch` | Replace one entry in another module's import table |
| `cinematic_gate` | Whether a script holds the camera right now |
| `stick` | The gamepad's radial deadzone, shared so two DLLs cannot drift apart |
| `text` | One bounded formatter that always terminates, for every label, path and log line |
| `numeric.h` | The float clamp and the finite test, inline because two of their callers are on the draw path |
| `engine_types.h` | Binary structures more than one fix needs |
| `shared_note` | A named record one DLL publishes and another reads through a mapping, with no call between them |
| `appearance_note` | The model name the local player wears, filed through a shared note for whoever describes the player to another machine |
| `character_profile` | What each actor's animation ordinals mean, read out of `characters.ini` beside the game, which ships as `dist/characters.ini`, and the fallback chain for a role an actor lacks |
| `session_note` | Whether a multiplayer session is running in this process and whether it holds the player's input, published by the multiplayer for the DLLs that behave differently then |
| `npc_spawn_note` | What the developer menu's entity spawner and the multiplayer tell each other, so that a copy one player spawns stands on every machine of a session |
| `model_wear_note` | Which borrowed model a far player's body wears, asked for by the multiplayer and answered by the developer menu's model swap |
| `movie_note` | What the movie player and the multiplayer tell each other about a movie, so that in a session the host's movie decides when everybody's ends |
| `host_settings_note` | The host's draw distance, fog and dismemberment settings, in force on a client's feature DLLs for the length of a session without a byte of its ini changing |
| `mod_identity` | Whether a DLL in `mods\` is one of this release's own mods and which build of it, read from its version resource and its file header |
| `language` | Which of the game's five languages a mod draws its own text in: a `Language` key that names one, else the Windows UI language, else English |
| `memory_guard` | The copy behind `memory`'s trying reads, which refuses a read that faults although Windows runs the game with a compatibility fix that resumes every read fault |

**`src/loader` builds `dinput.dll`**, which sits next to the executable and patches nothing itself.
Its only job is to load the fixes at the right moment and get out of the way.

**`src/mods` holds the fixes**, one directory per DLL. They never call each other. A fix can be
deleted from `mods\` without anything else noticing. That is also how you bisect a problem.

### Inside a fix

A small one is three files:

```
src/mods/decal_fix/
  dll_main.c       the DllMain and the engine_fix_install export, a few lines
  decal_fix.c      the feature
  decal_fix.h
  README.md        settings, engine locations touched, testing status
```

A larger one splits by responsibility. `enhanced_input` has separate files for
the mouse, sideways walking, free look, the camera it steers, the byte patterns that find the
engine sites, and the menu widgets it adds. The rule of thumb is that a new file earns its place
when it has a job you can name in one sentence.

**One word names everything.** The directory, the DLL, the ini section and the log prefix are the
same word for every fix, so a line in the log tells you which file produced it with no lookup
table:

```
src/mods/variable_fov/  ->  mods\variable_fov.dll  ->  [variable_fov]  ->  [variable_fov] slider ...
```

### How a new fix is added

1. Create `src/mods/your_fix/` with `dll_main.c`, `your_fix.c` and `your_fix.h`.
2. Add one `add_engine_fix(your_fix dll_main.c your_fix.c)` call to `src/mods/CMakeLists.txt`.
3. Add a section to `dist/engine_fixes.ini` and a `README.md` to the directory.

There is no registry to update and no list to keep in step. The loader finds the DLL because it is
in `mods\`, and calls it because it exports `engine_fix_install`.

### Includes

`src` is the include root, so the shared layer is always reached the same way from anywhere in the
tree:

```c
#include "common/logging.h"     /* from a fix, from the loader, from a test */
```

No file counts directory levels to find a header, and moving a fix does not change a single
include.

### Tests

`unittests/` holds one file per module under test, built against the real module; a stub would
prove only itself. `unittest.c` is a small shared harness: `ut_check`, `ut_near`, `ut_section` and a summary.
Adding a suite is one line in `unittests/CMakeLists.txt`.

They cover the arithmetic, which is where the mistakes that are invisible at run time live: field
of view maths, the HUD layout, the mouse and movement dampers, the fog band, the instruction
encoder, the menu patcher, the pattern matcher and the detour chain. None of them needs the game
or a graphics device, so `ctest` runs the lot in well under a minute.

## How it works

**The loader.** `dinput.dll` is a static import of `WMAIN.EXE`, so its `DllMain` runs before the
game does anything. It loads nothing there, because calling `LoadLibrary` under the loader lock is
how deadlocks are made. Instead it writes five bytes: a jump over the host's entry point. The stub
puts the original bytes back, loads every DLL in `mods\` in sorted order, calls each one's
`engine_fix_install` export, and jumps to the entry point, which then runs from its first byte.

The obvious trigger, the game's own call to `DirectInputCreateA`, is too late: graphics startup
runs before input startup, so several patches would arrive after the thing they patch has already
been used. It is kept as a fallback and whichever fires first wins.

A DLL in `mods\` without an `engine_fix_install` export is loaded anyway and noted in the log, so
an ordinary third party mod works too.

**Signatures, not addresses.** Three builds of this engine exist at 829,952 bytes each, and one of
them is a recompile in which most of the code section differs and the frame limiter has moved. An
address table would have written silently into a different function. So every site is found by a
byte pattern that has to match an expected number of times, usually exactly once. Anything else
disables that one patch and says so in the log.

**Chained detours.** Several of these DLLs want the same engine function, the one that ends a
rendered frame. A conventional trampoline hook placed on an already hooked target copies the first
hook's jump into its own trampoline and builds an infinite loop that reports success.
`src/common/detour.c` instead detects the existing branch, keeps its destination as the caller's
`original`, and points the branch at itself. The chain unwinds correctly whatever order the DLLs
loaded in, so load order encodes no dependencies. `unittests/detour.c` builds a chain of
three hooks and calls through it.

**Validate, then write.** Every patch reads back what it is about to overwrite and refuses when it
is not what it expected. That habit is also what makes the patches idempotent: a second run finds
the new bytes where it expected the old ones, and declines.

## Status

* Builds clean with MSVC x86 at `/W4 /WX`, no warnings.
* Every test program passes, and none of them needs the game.
* Every byte pattern resolves with its expected match count against the retail `WMAIN.EXE` and the
  shipped `IMUSE.DLL`, checked offline without running the game.

What has and has not been tried in the running game is a per fix question, so each feature's own
`README.md` answers it.

## Contributing

`CONTRIBUTING.md` has the coding rules. They are short, and most of them exist because breaking one
cost somebody a day. Patches are welcome; if a rule gets in your way, say so in the pull request.
Working around it quietly helps nobody.

## Legal

An independent fan project, not affiliated with, endorsed by or sponsored by LucasArts, Lucasfilm
or Disney. All trademarks belong to their owners. No game content is included or redistributed.
