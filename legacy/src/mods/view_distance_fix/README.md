# view_distance_fix

**Produces:** `view_distance_fix.dll` -> `mods\`

Draw distance, fog, NPC activation and two-sided severed bodies, with a watchdog on the two walls
they run into.

## Supported executables

Retail `WMAIN.EXE` (EN/DE) and the Fix Pack build. `obiold.exe` is rejected by the append-block
match count (four instead of three) and `netobi.exe` by the table/bucket cross-check; that is
deliberate, and both gates are needed.

## Changing the scale while the game runs

`ViewRangeScale` is re-read once a second and adopted when it changes, which is how the developer
overlay's draw distance row reaches a running game. Adopting it resets the effective scale as well
as the configured one: the watchdog only ever lowers the effective value, so a raise that did not
reset it would be ignored, and a lowering that did not would leave the watchdog braked from a scale
no longer set.

The cost is one profile read a second, a file the operating system has cached, which amortises to
well under a microsecond a frame. Worth stating, given this project has been
caught once by a cheap looking call inside a per-frame path, but a once-a-second read is a different
order of thing from a per-object syscall.

## Configuration: `[view_distance_fix]`

| Key | Default | Range | Meaning |
|---|---|---|---|
| `Enabled` | `1` | | |
| `ViewRangeScale` | `1.0` | 1.0-2.5 | either watchdog may lower this; see the cost below. In a multiplayer session a client uses the host's value, and the host's `FogBandScale` and `AuthoredFogBand`, from memory (`common/host_settings_note`); the ini is not written and its own values apply again after the session |
| `FrameBackoff` | `1` | | lower the view distance when it costs too much frame time, and give it back when it does not. Does nothing at scale 1.0 |
| `StrictViewRange` | `0` | | hold the draw distance at exactly `ViewRangeScale` and let nothing move it: the governor, the two raises and the cell watchdog are all declined. The watchdog keeps measuring and warning, it just cannot act. See the key's comment in the ini before leaving it on |
| `BackoffFps` | `0` | | the rate below which it backs off; `0` = 50 while `framerate_fix` follows the display (its cap steps by itself, so there is no fixed number to take a fraction of), otherwise three quarters of `TargetFps`, or 50 uncapped |
| `FogFollowFov` | `1` | | scale each level's band with the cut edge and the field of view; no effect while `AuthoredFogBand` is `1`, and overwritten by the shipped `FogInsideCut=2` |
| `FogInsideCut` | `2` | 0-2 | where the band may end: `0` unbounded, `1` capped to the no-pop-in limit, `2` assigned from the draw distance. See the three rules below |
| `FogSettleSeconds` | `1.5` | 0-10 | how long a fog change takes; `0` steps immediately |
| `FogScale` | `0.0` | 0 or 1.0-4.0 | 0 follows `ViewRangeScale` |
| `FogBandScale` | `1.00` | 0.25-1.0 | how near the band sits as a share of where every term above put it; the only one that can bring the fog in. 1.0 is the computed limit, where the fog is guaranteed to hide the edge; anything below is taste inside it. Polled while running |
| `FogStart` | `1.00` | 0-2.0 | where the fog begins, its end left alone: 0 at the camera, 1 where the terms above put it, 2 just short of the end. The very last term. 1 on every machine in a multiplayer session. Polled while running |
| `LevelOpenSeconds` | `0` | 0-30 | how long a level opens with the fog off and the draw distance raised; `0`, the default, leaves the engine's own behaviour alone |
| `EffectiveViewRange` | | | written by the game, never read: the draw distance actually in force after the governor and the watchdog have had their say. The dev menu's note reads it. Not written on a client in a multiplayer session while the host decides the draw distance; the number then goes to the multiplayer in the acknowledgement `host_taken_view_distance_fix`, and the first value after the session goes to the ini |
| `LevelOpenViewRange` | `2.5` | 1.0-2.5 | the draw distance held during that window; it only ever raises |
| `LevelOpenFogStart` | `0.0` | 0-4000 | the fog band to hold during that window, in world units. Both `0` leave the window using its own numbers. Read only while `LevelOpenSeconds` is non zero |
| `LevelOpenFogEnd` | `0.0` | 0-4000 | the other end of it. Must be past the start, or the engine paints the whole world in the fog colour instead of showing less of it |
| `CutsceneViewRange` | `0.0` | 0 or 1.0-2.5 | hold this draw distance while a scripted camera runs, because a camera placed for the shot looks at ground that stops in front of it. `0` ships and turns it off. It only ever raises, the cell watchdog can still refuse it, and `StrictViewRange` declines it |
| `FogImplementation` | `2` | 0-2 | which half of the engine draws the fog: `2` the device per pixel, `1` the engine's own per-vertex ramp, `0` neither. Read once at startup; see below |
| `AuthoredFogBand` | `0` | | use each level's band untouched, ignoring every scaling term above |
| `FogMinEndFraction` | `1.0` | 0-1 | least the fog end may be as a share of the draw distance; `0` disables the floor. Applies under `FogInsideCut` `0` and `1` only, and is skipped entirely under the shipped `2` |
| `LevelFadeSeconds` | `0.4` | 0-10 | how long a level takes to fade in from black; `4.0` is the engine's own value and patches nothing |
| `NpcRangeScale` | `1.0` | 1.0-2.0 | the one setting here that touches GAME BEHAVIOUR, so it ships at the engine's own value |
| `TwoSidedSevered` | `0` | | draw severed pieces two-sided. Off by default; see the limitations |
| `TwoSidedMax` | `8` | 1-64 | at most N per frame |
| `RelocateDrawTable` | `1` | | move the cell table, raise its limit to 32768 (raised again from 16384; see `draw_table.c` section 2) |
| `LowerCellLimit` | `1` | | lower it to 7168 instead; skipped when the relocation is active |
| `RelocateVertexCache` | `1` | | move the vertex cache, raise its limit to 32768 |
| `Dither` | `0` | | set Direct3D render state 26 on the device. The frame buffer is 5/6/5, so a level fade slides a multiplier across it and a flat fogged region crosses a channel boundary everywhere at once, which reads as a band stepping in blocks. The engine never asks for dithering, so setting it once cannot be undone |
| `PolyDepthBias` | `1` | | `1` is the engine's own behaviour and patches nothing. `0` zeroes the per-polygon depth bias scale at the operand behind `0x00419DBB`. A DIAGNOSTIC: the fog alpha is baked into a shared vertex from whichever polygon reached it first, so two polygons with different bias bytes give that vertex two different fogs depending on gather order. Zeroing the scale also removes the depth sorting the bias exists for, so coplanar surfaces may fight |
| `TranslucentFog` | `0` | | `1` turns the fog-enable clear in the deferred face submit into a no-op, so an alpha-blended face keeps the fog every other face gets. A DIAGNOSTIC: the level-of-detail cross-fade makes geometry translucent while it crosses, so a surface loses its fog for the length of the transition |
| `LogFogBand` | `0` | | capture what the band was computed from, one sample a frame after a level load, and write the whole run out once when the band settles or the array fills. It captures rather than logging as it goes, because a file write per frame would stall the easing under suspicion. Nothing is captured at `0` |
| `LogPlayerPosition` | `0` | | log the player's position, and the camera yaw and pitch where that site resolves, every ten frames, with a dump of the level placements within 15 units every fifth sample. Written to identify a specific placement live rather than by name, because a placement name is a reused archetype label. A measurement switch; it ships off |

One more switch lives in the `[diagnostics]` section and not this one, because that is where
every measurement in the shipped ini lives:

| Key | Default | Meaning |
|---|---|---|
| `[diagnostics] Spawns` | `0` | count the NPC spawns the engine refuses because its actor or thing pool is full. It also logs every successful spawn by name and position, and detours the actor-destroy function to log every teardown with its reason |

## Engine locations

| Site | Retail VA | What |
|---|---|---|
| `bapmat_viewDistance` | `0x40E42A` | detoured; only the return value is scaled |
| `baplight_applyLevelFog` | `0x41F14A` | detoured; `world+0x218` and `+0x21C` are written |
| its four calls into std3D | `0x41F1A8`, `0x41F1C4`, `0x41F1DC`, `0x41F1E4` | read only, behind the detour's six bytes: the targets `std3D_setFogColor`, `std3D_setFogRange`, `std3D_getRenderFlags` and `std3D_setRenderFlags` are each proved by their own bytes; the colour cells and the band cells are read, the last three are called for the band push |
| the substep counter increment | `0x4757DB` | read only; `g_tickCounter` from the operand, for the fog's one substep of grace |
| `bapdraw_setFrameState` | `0x401DFE` | read only; `g_level` taken from two operands, cross-checked |
| table-fog capability query | `0x487B30` | 3 bytes -> `xor eax,eax ; ret` |
| `FOGTABLEMODE` (state machine) | `0x4884B8` | `push 3` -> `push 0` (`D3DFOG_NONE`) |
| `FOGTABLEMODE` (state commit) | `0x489B5B` | `push 3` -> `push 0` (`D3DFOG_NONE`) |
| `enemy_activationScan` | `0x4371E4 + 0x18` | one call site redirected, and only when `NpcRangeScale` is above 1 |
| `enemy_activationScan` spawn call | `0x4371E4 + 0x4A` | one call site redirected, **only** when `[diagnostics] Spawns=1`; the opcode and the three-argument cleanup behind it are checked first |
| actor destroy (`FUN_00437850`) | `0x437850` | detoured over a 6-byte prologue, **only** when `[diagnostics] Spawns=1`; observation only, the original runs and nothing is refused |
| `Plr_RunPhases` | `0x448297` | read only, **only** when `LogPlayerPosition=1`; `&pPlayer` taken from the operand at `+0x27` and never detoured |
| the camera object pointer | address read from the operand | read only, **only** when `LogPlayerPosition=1`; euler pitch `+0x34` and yaw `+0x38`, nothing written. The pattern is the one `enhanced_input/camera_sites.c` resolves for its own free look |
| the world pointer | `0x406BE3 + 0x07` | read only, resolved whenever the DLL installs and used **only** when `LogPlayerPosition=1`; the placement dump reads the cell to reach the placement table and writes nothing. The pattern is twenty bytes with the operand masked and the opcodes in front of it checked, so a build that moved the global leaves the dump switched off instead of reading a cell it guessed at |
| `rdMesh_draw` cull word | `0x40F3F7 - 4` | address read from the operand |
| `rdThing_Draw` | `0x40FE70` | detoured; the cull word is always restored |
| `rdCamera_BuildProjection` | `0x475FFA` | observed only, for the radius cap and the fog |
| `bapdraw_gatherCell` limit | `0x4064B8` | the whole dword, never one byte |
| `bapdraw_gatherCell` append | `0x4067CF` | table, bucket and counter read and cross-checked |
| `bapvrt_transformWorld` gate | `0x41A0DF` | the vertex-cache counter |
| the nine cell-table relocation words | 4 append blocks + the limit | all-or-nothing, with rollback |
| vertex cache, 3 producer/consumer functions | `0x4199B0`, `0x41B070`, `0x41BAF0` | 12 address operands, byte-confirmed against the running image |
| vertex cache, 3 capacity gates | `0x41A0DF`, `0x41B6CC`, `0x41C0D5` | all three abort clean (no unchecked overshoot), see `vertex_table.c` |
| the fifteen vertex-cache relocation words | 12 address operands + 3 gates | all-or-nothing, with rollback |

## The two things you must know before turning a number here

**Draw distance and fog are two numbers no engine code connects**, and `graphics_clearFrame` clears
the picture to the **fog colour**. Geometry beyond `fogEnd` is exactly background-coloured, so
raising the range alone costs fill rate without a single extra pixel. The two are coupled here on
purpose, in `fog_regime.c`.

**Field of view and range multiply.** The cell count goes like `(hFOV/360) * pi * r^2`. From 63 degrees to 106 degrees
that is a factor of 1.68 from the field of view alone. Hence the radius cap `64 * sqrt(63 * budget/hFOV)`, which is
exactly 64 at the authored 63 degrees, retail-identical, and only shortens the range once *we* widen the
picture.

## Why the fog follows the field of view, and by how much

**The cut edge is a circle of cell centres, in world units.** `bapdraw_drawWorld` builds a cell
rectangle from the four frustum corners and then rejects every cell in it with one test at
`0x004054B0`: `dx^2 + dz^2 < range^2`, where `dx`/`dz` are the horizontal distances from the camera to
the **cell centre**. The grid step is one world unit; every world-to-cell conversion in that
function is `floor(coordinate + 0.5)` with no scale factor. The emitter cull at `0x004221FA`
confirms it independently: it takes the *same* number and compares it against a real
`sqrt(dx^2 + dz^2)` in world units. So `range` and `fogEnd` are the same unit and comparable directly.

**The circle is radial; the fog is not.** The per-vertex ramp at `0x0040206C` walks
`z = 1 / rhw`, the view **depth**, not the radius. A cell centre sitting on the cut circle at
radius `R` has depth `R * cos(theta)`, where `theta` is its horizontal angle off the view axis. Dead centre
that is `R`; at the left or right edge of the screen it is `R * cos(hFOV/2)`. The nearest place a
newly collected cell can appear is therefore the **screen edge**, and it comes nearer as the
picture opens:

```
no pop-in anywhere on screen  if and only if  fogEnd <= (R - sqrt(2)/2) * cos(hFOV/2)
```

The `sqrt(2)/2` is half the diagonal of the one-unit cell the test measures to: a cell dropped because
its *centre* is outside the circle can hold geometry that much nearer.

The engine ships at **60 degrees** (`push 0x42700000` at `0x00417F79`, the first argument of the one and
only `rdCamera_new` call), where `cos(hFOV/2)` is 0.866. At 87 degrees it is 0.724.

**Capping the fog that way costs nothing visible.** Everything past the cut edge is already exactly
fog-coloured, because that is what the frame was cleared to. Pulling the fog inside the edge does
not hide anything that was on screen; it replaces a hard silhouette with a gradient into a colour
that is there either way.

### The two clamps, and what each is for

`FogFollowFov` is **relative**: it multiplies each level's authored band by

```
min(1, edge_limit(hFOV, R_live) / edge_limit(60 degrees, R_engine))
```

where `R_engine` is where the cut edge would have been and `R_live` is where we actually put it,
both read out of the draw-distance detour, which is the only place the two exist at once. At 60
degrees with an unmoved cut edge that factor is **exactly `1.0f`**, so every level keeps its shipped
numbers bit-for-bit. The fog follows the FOV slider, the radius cap *and* the cell watchdog
lowering the range mid-level.

`FogInsideCut` is **absolute**, and it takes three values, not two.

`0` leaves the band wherever the relative coupling put it, which at the shipped `FogScale` and
`FogFollowFov` is where the level authored it. BIGCITY and FEDSHIP then keep the cut-edge
wall they ship with, their fog ending 30 and 38 units *behind* their own geometry.

`1` caps the band at `edge_limit(hFOV, R_live)`, the depth of a cell at the **corner** of the
frustum, so a cell arriving at the boundary is hidden before it appears. The flaw is that a
correction computed for the corner is applied to the whole screen, and straight ahead the forward
distance is the radial distance: on a 22 unit draw distance the end lands at 83 per cent of it at
60 degrees, 65 at 94 and 48 at 120. A wide picture is fogged solid at half the distance the engine
is still drawing, which reads as a washed-out level and as characters below a cliff being drawn but
invisible. It also ties the look of the fog to the field of view slider.

`2` **ships.** The end is assigned from `R_live` plus one cell, not capped, so the fog
reaches full opacity where the world stops and never inside it. There is no cosine in this
rule, so the field of view does not move the fog, and the assignment overwrites `FogScale` and
`FogFollowFov` instead of combining with them. The corner may still pop, which costs a few pixels
at the edge of the picture and not half of everything in front of you.

### The whole band moves: a correctness rule

`bapdraw_setFrameState` forms `end - start` at `0x00401E8B` and, when the result is **negative**,
clears the "compute the fog yourself" flag at `0x00401EAA`. With that flag clear the emitter writes
a **constant zero** into every world vertex's specular (`0x00402459`), and zero means *fully
fogged*, while `FOGENABLE` was already set nine instructions earlier. An end pulled below the
level's own start therefore does not remove the fog; it paints the entire world in the fog colour.

Two shipped levels sit inside that trap: **BIGCITY** authors `start 20.0` with a draw distance of
20, and **FEDSHIP** authors `start 16.0` with a draw distance of 18. Any cap that moves the end
alone crosses their start. So the band is multiplied by **one ratio**: `end - start` keeps its sign
for every positive ratio, and the authored profile survives exactly, an object at depth `d * k` gets
precisely the fog the level's author gave depth `d`.

### The authored bands, and what they become

Read out of the level files at the offsets the loader uses (`hdr+0x90`, `hdr+0x94`, `hdr+0x854`).
`FogFollowFov=1`, `ViewRangeScale=1.0`. Rule 0 is the authored column exactly, so it is not
repeated:

| Level | draw | authored | rule 2, ships | rule 1 at 60 degrees | rule 1 at 120 degrees |
|---|---|---|---|---|---|
| GUNGA | 16 | 6.0-14.0 | 7.2-16.7 | 5.7-13.2 | 3.3-7.6 |
| GARDEN | 22 | 4.0-26.0 | 3.5-22.7 | 2.8-18.4 | 1.6-10.6 |
| SWAMP | 22 | 6.0-30.0 | 4.5-22.7 | 3.7-18.4 | 2.1-10.6 |
| ESPA | 22 | 8.0-32.0 | 5.7-22.7 | 4.6-18.4 | 2.7-10.6 |
| RACE | 22 | 10.0-32.0 | 7.1-22.7 | 5.8-18.4 | 3.3-10.6 |
| MAUL | 28 | 8.0-32.0 | 7.2-28.7 | 5.9-23.6 | 3.4-13.6 |
| FINAL | 24 | 12.0-30.0 | 9.9-24.7 | 8.1-20.2 | 4.7-11.6 |
| ASSAULT | 23 | 12.0-38.0 | 7.5-23.7 | 6.1-19.3 | 3.5-11.1 |
| QUEEN | 26 | 12.0-38.0 | 8.4-26.7 | 6.9-21.9 | 4.0-12.6 |
| BIGCITY | 20 | 20.0-50.0 | 8.3-20.7 | 6.7-16.7 | 3.9-9.6 |
| FEDSHIP | 18 | 16.0-56.0 | 5.3-18.7 | 4.3-15.0 | 2.5-8.6 |

**This is a real change from retail for ten of the eleven levels**, and it is `FogInsideCut`'s
doing, not the FOV coupling's. Under the shipped rule 2 it costs less than the numbers suggest:
everything past the draw edge is the fog colour anyway, so moving the end to that edge hides
nothing that was visible, and GUNGA is the one level whose band is pushed **out**, not in,
because its authored fog already ended inside its own draw distance. Set `FogInsideCut=0` to get
the authored numbers back exactly and keep the FOV following, or `AuthoredFogBand=1` to bypass
every term here.

### Nothing changes abruptly

Every change, the FOV slider moved, the watchdog lowering the range, the level's fog re-applied, is
eased, not stepped. The exponent comes from the engine's own `g_frameDelta`, read out of
`render_frameEnd`'s first operand, so a given amount of *real* time produces the same result at 30
and at 144 fps. A level **load** snaps instead: there is nothing on screen to ease away from.

## Why the distance fog does not render, and what `FogImplementation` does about it

The engine carries **two fog regimes** and chooses between them once per frame, from a single
device capability bit.

`0x00487B30` reads `deviceRecord+0x1A4` and masks it with `0x100`. The record holds a
**0xFC-byte `D3DDEVICEDESC` copy at +0x138**, 0xFC is `sizeof(D3DDEVICEDESC)` in DirectX 6, and
every other field the device enumerator derives lands on the matching member of that struct
(`dcmColorModel` +0x08, `dpcTriCaps.dwZCmpCaps` +0x70, `dwShadeCaps` +0x80, `dwTextureCaps` +0x84,
`dwDeviceRenderBitDepth` +0x9C, `dwDeviceZBufferBitDepth` +0xA0, `dwMaxBufferSize` +0xA4,
`dwMaxVertexCount` +0xA8). So `+0x1A4` is `+0x138 + 0x6C` = **`dpcTriCaps.dwRasterCaps`**, and
`0x100` is **`D3DPRASTERCAPS_FOGTABLE`**.

Its only two callers, `0x00401E31` (world frame setup) and `0x00419894` (vertex-cache frame setup),
treat the answer like this:

* **zero, no table fog.** The engine arms its own per-vertex ramp. It walks the authored band in
  world units and writes the D3D fog factor into each vertex's **specular alpha** (`0xFF` clear,
  `0x00` fully fogged). That is the ordinary way a pre-transformed vertex carries fog.
* **non-zero, table fog available.** The engine leaves fog to the device: `FOGTABLEMODE` =
  `D3DFOG_LINEAR` plus `FOGSTART`/`FOGEND` handed over **unconverted, in world units**.

Every level ships with fog on (`world+0x210` bit 0, from B3D `hdr+0x88`) and a band of 4-20 near /
14-56 far. Every polygon in this game is submitted **pre-transformed**: the vertex format literal
in every draw call is `0x1C4` = `XYZRHW|DIFFUSE|SPECULAR|TEX1`, a 32-byte vertex. A modern
D3D-backed wrapper reports `D3DPRASTERCAPS_FOGTABLE`, so the second branch is taken, and the
device measures that world-unit band against a **device-space** depth confined to `[0,1]`. Every
pixel lands before `FOGSTART`, the fog factor clamps to "clear", and nothing reports a problem:
all five fog render states are issued as the engine intends and are accepted.

`FogImplementation=1` answers the capability question with "no table fog" and sets `FOGTABLEMODE` to
`D3DFOG_NONE` at **both** writers, so the specular alpha the ramp produces is what the device
blends with.

### The band was never the wrong thing to hand over

This section used to say the engine passes its band in the wrong units. It does not, and the
distinction matters because it is the difference between a workaround and a fix.

Direct3D chooses between **w-based** and **z-based** fog by inspecting the fourth column of the
**projection matrix**: an affine one selects device depth, a non-affine one selects the reciprocal
of `rhw`. In this engine `rhw` is `1 / cam.y`, so `w` is a distance in world units, the same
units the authored band is written in. The engine's table-fog branch is a **correct w-fog
configuration**.

What is missing is the matrix. Cross-referencing every use of the device pointer shows vtable slot
`+0x64`, `SetTransform`, is **never called anywhere in the image**, and `rdCamera_updateProjection`
builds frustum plane constants and no `D3DMATRIX`. With none set the runtime sees the
identity, decides it is affine, measures device depth in `[0,1]`, and a world-unit band against it
fogs nothing. On period hardware without `D3DPRASTERCAPS_FOGTABLE` this never mattered, because the
software ramp ran instead, which is presumably why it shipped.

`FogImplementation=2` supplies that matrix and hands the branch back. It reads the device's own caps first
and requires both `D3DPRASTERCAPS_FOGTABLE` (`0x100`) and `D3DPRASTERCAPS_WFOG` (`0x00100000`),
which live in the same dword the engine already tests; if either is missing, or `SetTransform` is
refused, nothing changes and the ramp above stays in charge. The matrix is only ever a fog
configuration channel, since the geometry is pre-transformed and is never multiplied by it: the
fourth column is what selects the w path, and the near and far values behind it do not reach the
fog factor.

Two things it buys. The fog factor is computed **per pixel** and not as an 8-bit value at each
vertex interpolated across polygons, so large sparsely tessellated surfaces stop shimmering as the
camera moves. And the band needs **no conversion at all**, so everything below that reasons in
world units keeps doing so.

**It is chosen once, at startup, and this was learned the hard way.** `1` and `2` differ in device
state, and a switch made while a level is up left nothing fogged every time it was tried. Three
fixes were tried in the game and none worked: reverting the writes alone, also handing back an
identity projection, and on top of that calling `applyLevelFog`'s original by hand to reprogram the
device. Tested by a person each time, no fog each time. Why is not known. It is not that the device
only hears the fog at a level load: every render state commit re-issues `FOGTABLEMODE` and the band,
and every `std3D_setRenderFlags` runs one, from the level's fog apply, from the effects' fog and
from a display-mode change; the per-face switch does the same whenever a face turns the fog bit back
on. The honest reading is that something else in the device or wrapper state is one-way, and it was
not worth more attempts to find out. So the setting waits for a restart, and the dev menu carries
only the band terms, which are arithmetic.

One thing it costs: with the ramp the engine re-read `world+0x218/+0x21C` every frame, so writing
those two floats was enough for anyone. On the device path the record's band reaches the device's
two band cells only through `applyLevelFog`, and `FOGSTART`/`FOGEND` go out from those cells, so
every writer of the record has to be pushed. There are two: this file, and the developer overlay's
no-fog cheat, which holds the band out past everything drawn. The frame tick pushes **their** value
when it sees one that is not ours, and treats "settled" as meaning both that our band has not moved
and that the device's band cells show it. Without that second half the fog could be switched off
and never back on. The cells are read rather than a copy of what was last pushed: a savegame puts
its own band back into them, and a copy would never hear of it.

### Whose fog it is: the effects' colour, and the band push

A third writer does not go through the record at all. The engine's effects write the device's fog
directly: the gas room in the Federation ship sets a pale green colour (`fx_rampFog`, the director's
command 11), moves the band's start substep by substep while its ramp runs, and at the end calls
`applyLevelFog` through its restore. Pushing through `applyLevelFog` writes the level's colour as
well as the band, so every push while the room was green put the level's colour back, and the green
was gone in the first frame this file's band moved. The field of view and the cut edge move it, so
this happened on every machine sooner or later, single player included.

**The owner is the colour.** Only `std3D_setFogColor` writes the device's three colour cells, and no
shipped level has the room's green as its own colour, so while the device's colour is not the
level's (`world+0x214`) the effects hold the fog and this file pushes nothing. The eased band keeps
running and keeps being written into the record, so the room's restore, which runs `applyLevelFog`,
puts this file's current band on the device with the level's colour and nothing has to catch up.

**One substep of grace.** The room sets its band (commands 6 and 7) one substep before its colour,
and the band's end has no copy anywhere to be restored from. So a band in the device's cells that is
neither this file's last push nor the one `applyLevelFog` last gave it is left alone for one engine
substep, counted on the engine's own substep counter. If no colour follows, this file's band goes
over it as before. The scripts that open GUNGA and RACE set only a band; it now survives exactly
that one substep, where before it survived until this file's own band next moved.

**The push is the band alone.** `std3D_setFogRange` only writes the two cells, so the push brackets
it the way the engine's own ramp does: the render flags without the fog bit, committed, the band,
then the flags as they were, committed again. The colour is never written. Where those three
functions do not bind, the push falls back to `applyLevelFog`'s original, and then only while the
device's colour is the level's.

**The no-fog cheat does nothing inside a green room.** Letting it through would lose the room's
band, whose end the effects keep no copy of, and the background, which is cleared to the fog colour,
would stay green. Once the room's restore has run, the cheat's band is on the device with the
level's colour and the cheat works as before.

### What a level opens with, and what the band follows

Two behaviours, both from chasing a reported flicker in the first seconds of a level.

**A level opens on its own authored band.** At a load nothing has walked the new world yet, so
there is no cut edge to reason from. The fallback used to substitute the level's authored view
distance for the cut and compute a band from it, which is a guess, and with `ViewRangeScale` above
1 it is wrong in the direction that shows: one level authors 22 while the real cut at 2.5 turned
out to be 39, so the band sat far nearer the camera than it belonged and stayed there until the
first frame that walked the world. The authored band is the one value known to be right for that
level, so it is what a level gets until the renderer says otherwise, and the move to ours is eased,
not snapped.

**The band follows a settled draw distance, not the instantaneous one.** The cut edge is not
steady: the frame governor moves the view scale whenever a scene costs too much, in steps of its
own every half second, and every step changes the distance the band is computed from. Measured
during one level's opening, where the governor works hardest because the frame rate is worst:

```
fov 120.0  cut ref 22  live 39  -> band 6.0..19.2   (band was at 3.3..10.7)
fov 120.0  cut ref 22  live 34  -> band 5.2..16.7   (band was at 3.7..11.9)
fov 120.0  cut ref 22  live 33  -> band 5.0..16.2   (band was at 4.6..14.6)
fov 120.0  cut ref 22  live 32  -> band 4.9..15.7   (band was at 5.0..16.2)
```

The field of view never moved and neither did the reference. The live cut fell, and the band spent
the whole sequence chasing a target that had already moved again. Easing the **cut** and not
only the band fixes it: a step becomes a slope, several steps inside one settle become one
slope, and the fog ends where the draw distance ended without visiting every value on the way. It
is deliberately slower than the band's own settle, because smoothing an input faster than its
consumer only moves the problem.

**The three writes are all-or-nothing, not out of tidiness.** With the ramp disarmed, the
world pass writes a **constant zero** into the specular of every world vertex (`0x00402459`), and
zero means *fully fogged*. Clearing `FOGTABLEMODE` without arming the ramp would not lose the fog,
it would paint the entire world in the fog colour. The install validates all three sites before it
writes any of them and rolls the earlier writes back if a later one fails.

The 2-D layer is unaffected: sprites and lines are drawn with render-state words that do not carry
the fog bit `0x40`, so the state machine writes `FOGENABLE = 0` before them and their specular
alpha is never read.

### What was ruled out

A stale render-state shadow after a display-mode change was the first hypothesis, and a whole-image
byte sweep killed it. `[0x855964]` has exactly **three** writers in the image, `0x004884EA` and
`0x00488503` in the per-primitive state machine, and `0x00489D1C` at the tail of the whole-state
commit, which syncs it from `[0x855960]`. There is no fourth writer, and none is needed: the commit
re-issues all thirty-four render states, the five fog states among them, **unconditionally**, and
it runs from `std3D_open`, from `graphics_setMode` itself (`0x0046BD8B`: `getRenderFlags` ->
`setRenderFlags` -> commit) and from every level load through `baplight_applyLevelFog`
(`0x0041F200`). Fog cannot be lost to a stale shadow.

## What the range costs, and the governor that watches it

Issue #35 was reported as "the tank at the beginning of the gardens of theed makes the fps drop
considerably". It is not the tank. Measured on the reporter's machine in GARDEN, across the
cutscene the tank drives out of, with a 100 fps cap:

| | `ViewRangeScale` 2.50 | `ViewRangeScale` 1.00 |
|---|---|---|
| frame time | 14.5-15.4 ms | 10.00 ms |
| frame rate | 64-69 fps | 100.0, flat |
| CPU per frame | 21-26 ms | 12-13 ms |
| GPU | 15-27 % | unchanged |

**The graphics card did not move.** This engine transforms world geometry on the CPU, so a longer
view is more work per frame for the processor and none at all for the card. Frame time is the only
instrument that can see this: a card sitting at 20 % busy at both settings says nothing.

Neither watchdog below fired during that run. Peak cell usage never came near the alarm, nothing
overflowed, nothing was in danger. Those two guard against corruption, and a scale that is merely
expensive walks straight past them. `FrameBackoff` is for that.

It measures the median frame of each window, a median so that one 250 ms level load cannot move
it, and sizes each step by how far off target that window was: a 3 % miss only nudges, a 40 %
miss moves four times as far. Recovery is deliberately slower than backing off, the first step
back needing thirty consecutive healthy seconds and the rest coming every ten. It never goes below
1.0 and never above what is configured, and it yields to the cell watchdog wherever the two
disagree, because that one is a correctness guard and this one is only a comfort guard.

**It decides twice a second, on the window just finished.** The first version decided once a
second against a ring it never emptied, so its median covered the last 256 frames, two and a half
seconds at 100 fps, and lagged the scene by over a second. Between that and steps sized for a
gentler cost curve than this setting actually has, it took **fourteen seconds** to walk 2.50 down
to 1.00 in a cutscene that is about thirteen seconds long: it arrived after the thing it was
reacting to had finished. A field run reported that as "better but still drops". The
window is now emptied after each decision and a decision is every half second, once the window
holds at least eight frames: a level load that was the only frame in its window used to be its
own median and cost a step at every load.

**An attribution test was tried here and removed.** The first run walked 2.50 down to 1.15 in nine
consecutive seconds, and its log shows the first three steps made the frame time *worse*:

```
2.50 -> 2.35   16.1 ms       2.05 -> 1.90   16.8 ms
2.35 -> 2.20   16.6 ms       1.90 -> 1.75   16.1 ms
2.20 -> 2.05   16.9 ms       ... on down to 1.15
```

so a version was tried that refused to step again until a step had measurably helped. It made
things worse, and its own log says how:

```
14.7 ms (68 fps)  View scale 2.05 -> 1.90.
15.7 ms (64 fps)  ... the last step to 1.90 did not improve it (14.7 ms then)
18.9 ms (53 fps)  ... the last step to 1.90 did not improve it (14.7 ms then)
19.1 ms (52 fps)  ... the last step to 1.90 did not improve it (14.7 ms then)
```

It held at 52 fps for seven consecutive seconds. The comparison is against the frame time at the
moment of the step, and in a scene whose own cost is rising that measures **the scene, not the
step**, so it blames the step for the scene and refuses to act when it is needed most.
The confound has no fix: there is no way to hold a moving scene still while attributing a quarter
of a millisecond to one step. The test is gone and the size of the step does its job instead.

It is worth keeping written down, because the reasoning behind it is appealing and somebody will
think of it again. Note also what the same log disproves: the first run walking to 1.15 was **not**
over-correction. That scene measured 13.8 ms even at 1.15, so the target was not reachable at any
scale and there was no setting it could have stopped at and been right. `unittests/frame_governor.c`
replays both runs.

The two thresholds are deliberately apart, backing off below `BackoffFps` and recovering only
above it plus 15 %. The band between them is a dead zone it settles into and does not cross; with
the thresholds touching, a scale landing between them would be lowered, recover, be raised and be
lowered again for as long as the level lasted. `unittests/frame_governor.c` pins that band down,
including both edges and the inverted-threshold case that would have no band at all.

To check in game: set `ViewRangeScale=2.5`, play the GARDEN tank cutscene, and read the log.

```
[view_distance_fix] frame governor active: the view distance backs off below 75 fps (13.3 ms a frame) ...
[view_distance_fix] frame governor: 15.2 ms a frame (66 fps), past the 13.3 ms this is allowed to cost. View scale 2.50 -> 2.35.
```

## The two walls

* **The cell table.** `bapdraw_gatherCell` checks its 8192-entry limit exactly once, on entry. The
  face loop afterwards is unchecked and `bapdraw_gatherCellMovers` has no limit at all. The end of
  the table **is** the start of the bucket list heads, and an overflow was proven in the field:
  entry 8193 landed on `g_bucket[3]`, and the values the renderer then read as a pointer are
  byte-exactly the corner indices of GARDEN cell 7406, slots 5 and 7; each of which occurs exactly
  **once** in all 334,396 faces of the game.
* **The vertex cache.** 16384 slots of 0x40 bytes, retail. It aborts *cleanly* but leaves torn
  geometry **until the level reloads**, because gate 2 jumps behind the `touched` reset loop. It is
  therefore braked earlier and harder than the cells. Unlike the cell table, all three of its own
  gates check BEFORE writing, so there is no unchecked-overshoot reserve to size against; a plain
  capacity increase is safe on its own terms. `RelocateVertexCache=1` (default) moves it to a
  32768-slot buffer with a guard page behind it, exactly the shape `draw_table.c` already gave the
  cell table, in `vertex_table.c`. Both relocations are independent and either can be turned off
  without the other.

Both counters are watched per frame, and the watchdog adopts whichever limit is actually in force,
16384 or 32768, matching whether `RelocateVertexCache` ran. The effective scale is only ever
lowered, never raised again: better a permanently shorter view than a crash ten minutes later.

### `ViewRangeScale` was raised to 4.0 once. Field testing put it back at 2.0, and the reasoning why is worth keeping.

The argument for raising it: the original 2.0 cap was set against the **retail** cell table, 8192
entries. With `RelocateDrawTable=1` (the default) that table is 16384 entries with an
arithmetically proven 1.93x reserve over the worst possible single-frame overshoot, and
`cell_watchdog_budget()` already folds that doubled budget into the radius cap on its own. The wall
left once relocated is the vertex cache above, which this file's own watchdog already backs off
from *earlier* than the cells (75% against 90%), because its failure is a frame of torn geometry,
not the cell table's proven crash. All of that is true, and it was raised to 4.0 on the
strength of it, matching `FogScale`'s own existing range.

**Field testing at 3.0 and 4.0 showed exactly the failure the watchdog was supposed to prevent**:
torn, stretched geometry that did not correct itself, matching this file's own description of a
vertex-cache overshoot to the letter. What the argument above missed is that these counters do not
climb, they **jump**. The cell watchdog's own comments already document a jump from under 7680 to
8189 in ONE frame, "the gentle back-off never got its turn, only the emergency brake", and the
same is true of the vertex cache on entering open geometry. The watchdog's backoff protects the
*next* frame; it cannot undo the frame that already overshot, and unlike the cell table, a
vertex-cache overshoot does not clear itself. A larger `ViewRangeScale` does not make that jump
safer. It makes the jump bigger, which is the opposite of what real-time coverage needed.

Reverted to 2.0, the value that is actually field-confirmed. `NpcRangeScale` was never raised: the
128-actor pool it presses against has no relocation fix behind it at all, and it is the one number
in this file that changes how the game plays and not only how far it is drawn.

**The vertex cache itself was relocated afterwards** (`vertex_table.c`, `RelocateVertexCache=1`),
doubling it to 32768 slots the same way the cell table was already doubled, a straight capacity
increase and not a reserve against overshoot, because all three of the vertex cache's own gates check
before every write. That removes the specific wall the 4.0 field test hit. `ViewRangeScale`'s
ceiling was deliberately left at 2.0 regardless: raising it again on the strength of a code-level
argument is exactly the mistake this section exists to remember. If it is revisited, it needs its
own field test against a build that actually carries this relocation, not a reasoned guess.

**That field test happened, and it raised a different wall.** With the vertex cache relocated,
`ViewRangeScale` was stepped to 2.5 (not back to 4.0) and field-tested: no torn geometry, but the
**cell** watchdog braked hard in a dense scene (QUEEN palace gardens, 120 degree FOV): peak 13616
of the cell table's 16384-slot limit, and the effective scale was walked all the way down to 1.00
for the rest of the session, as designed ("better a permanently shorter view than a crash
ten minutes later"). That is not the vertex-cache failure mode; it is the watchdog correctly
protecting a table that is, again, too small for what this configuration asks of it. The cell
table was therefore doubled a second time, 16384 -> 32768 (`draw_table.c` section 2), leaving that
measured peak at 41% of the new limit instead of 83% of the old one. `ViewRangeScale`'s ceiling
moved to 2.5 to match. **Neither raise moves `MAX_DRAW_RANGE` (64 world units, view_range.c);
both are about the watchdog reliably delivering the range the formula already allows in a dense
scene, not about seeing further than that ceiling.**

## Known limitations

* `NpcRangeScale` stops short of each placement's removal radius (0.89 of it, never below the
  authored activation radius); past that radius the engine would make and remove the actor on every
  substep. At 1.5 that caps 1364 of 2250 placements.
* `NpcRangeScale` changes gameplay: an actor created earlier thinks earlier. 1127 of 1315 scannable
  placements activate inside the visible picture already, so this is the knob that removes pop-in,
  and the reason its cap is 2.0 against a 128-slot character pool.
* Two-sided drawing **softens** the see-through look; it does not close the hole. A severed limb is
  not a cut mesh, `bapobj_detachNode` only hides a node, there is no cap and no cut geometry.
* **`TwoSidedSevered` ships off, and it has never been on in a released build.** `dev_overlay` hooks
  `rdThing_Draw` as well and loads first, so until the site was declared in the detour form the
  pattern found nothing and the feature switched itself off with a warning nobody read. The first
  session in which it did run drew a bright sliver out of the player's hand across the whole level:
  the predicate counted any hidden node as a cut, and `Plr_RebindWeaponModel` hides the children of
  the weapon mount, which is the hand, on every spawn and every weapon change. It now tests
  `pMeshHidden` alone, which only `bapobj_hideMeshesBelow` writes, so a holstered blaster can no
  longer be mistaken for a severed limb. That narrowing costs the corpse: `bapobj_detachNode` marks
  the piece through `+0x2C` and the body it came off through `+0x28`, so the piece is drawn two-sided
  and the body is not. Tested in game to the extent that the sliver is gone with the fix and returns
  without it; the cut itself has not been re-examined since.
* Without the per-frame hook there is no watchdog, and the range is then **held at 1.0**, not
  trusted.
* Both relocated buffers are never freed, not even at detach: the cell table's bucket heads and any
  frame already under way for the vertex cache can still hold pointers into them, and a stale
  pointer into valid memory is harmless where one into freed address space is not.
* The no-pop-in limit uses the **horizontal** field of view only. The cut test is two-dimensional
  (`dx^2 + dz^2`), so a camera with a lot of pitch sees geometry at a depth this does not model.
* The cut edge is taken from **the cell the player is standing in**, not the one the camera is in.
  `bapmat_viewDistance` reads `level+0xA30`, which the ground-contact routine at `0x0044CC40`
  writes from `player+0x2CC`, so a detached camera can be somewhere with a different
  `bapCell+0x03` override entirely and the draw distance will not follow it. That is the engine's
  own behaviour and it matters most during a cutscene, where the camera routinely leaves the
  player behind. The fog eases towards the new value when the **player** walks into it.
* **The no-fog cheat does nothing while the effects hold the fog**, in the Federation ship's gas
  room above all, and acts again once the room's restore has run. See "Whose fog it is" above.
* **`fx_rampFog` no longer draws anything in this regime, and that predates this change.** The
  cutscene tint and the fade to black (`0x0043906E`) walk the **device's** fog start `[0x866FA8]`,
  which only table fog reads. With `FogImplementation=1` the fog is computed from `world+0x218/+0x21C`
  instead, so those effects are inert. Nothing here made that worse and nothing here fixes it; it
  is a consequence of the regime switch and belongs in its own change.

## A measurement: `ThingDrawTrace`

`[view_distance_fix] ThingDrawTrace=1` samples the x87 status word on the way into and out of
every `rdThing_Draw`, through the two-sided detour, which is placed for the measurement alone
when `TwoSidedSevered` is off, and names a model whose draw moves the stack pointer; a model
whose file starts with `ThingDrawTraceModel` is named every frame either way. It exists for the
blade drawn out of a hand, framerate_fix's README under that heading, and it answered that the
pointer never moves inside the model draw. Off as shipped.

## Fallback behaviour

Each patch installs independently and says so. If `gather_append` does not match, the watchdog is
off and the scale is pinned to 1.0. If the camera cannot be observed, the radius cap assumes the
authored 63 degrees and the fog assumes 60 degrees, giving exactly the authored band. Both say so.

The pin holds for the whole run, in single player as well. While the cell watchdog is missing, the
poll that adopts a changed `ViewRangeScale` once a second takes no other value: not the one in the
ini, not one the developer menu's row writes later, and not a multiplayer host's. Nothing could
catch a draw table overflow, so a longer draw distance is not taken from anybody. It says so once,
the first time the ini asks for more or a host names a draw distance:

```
[view_distance_fix] the draw distance stays at 1.00, because no cell watchdog is installed to catch an overflow: this machine's own 2.50 is not taken, and neither is a host's
```

If `level_pointer` does not resolve, or there is no per-frame hook, there is **no fog tick**: the
band is still computed and written once per level, so a field-of-view change taken mid-session
reaches the fog at the next level load, not at once. Logged as such.

The tick also yields. It writes only while the record still holds what
it last put there; anything that deliberately changes `world+0x218`/`+0x21C` keeps its value until
`baplight_applyLevelFog` runs again. A whole-image sweep for those two displacements finds four
writers and no more, `0x0041CC47`/`0x0041CC54` (the world defaults 10.0/22.0) and
`0x0041D0A3`/`0x0041D0B5` (the B3D header copy), so today that clause only ever fires on a level
load. It keeps the coupling safe next to a future one.

The fog regime is the one all-or-nothing part: a single transaction over three sites. If any of the
three does not resolve or does not carry the expected bytes, **none** of them is written and the log
says the regime is unchanged, because half of that change would either do nothing or paint the
world in the fog colour.

## Testing status

Built and linked, `/W4 /WX` clean. `fog_regime_test` covers the arithmetic: the eleven shipped
bands come back bit-exact at the authored field of view, no band inverts over 30-170 degrees and every cut
edge 2-64, the authored profile survives every ratio, the easing agrees between 30 and 120 fps, and
repeated evaluation is bit-identical. Offline verification passes on both retail builds,
including the table/bucket cross-check and the three-hit count on the ecx append blocks.

**The fade after the opening window starts somewhere else in the 1.0.1 Christmas Beta, and that is not yet
played.** When `LevelOpenSeconds` ends, the fog used to fade in from twice the level's authored
band. With the field of view coupling the band a level heads for can be far nearer than that: the
race faded from 20..64 to 6.65..21.29 over about eight seconds at every start, which
`LevelOpenSeconds=5` in an older ini still switches on. The fade now starts from the band the
window held when `LevelOpenFogStart` and `LevelOpenFogEnd` set one, and otherwise from twice the
band the level is heading for, read after the cut is marked unobserved so it is the predicted one
and not the raised cut. `fog_open_fade_test` checks the start point
(`fog_regime_open_fade_from`); the change has been built and unit tested only.

**Accepted in game**, in the v0.4.1 build, which was played through by hand.

The fog regime in particular was settled by running it, not by reading it: the vertex
format, the capability bit, the two `FOGTABLEMODE` writers and the constant-zero specular fallback
are all read out of the image, but whether the fog is then visible on screen is only answerable in
play, and it is. The band reported in a real log matches the arithmetic exactly; the same
comparison proved the field-of-view cosine had stopped being applied.

`FogBandScale` is newer than that session and has been played since. It shipped at 0.60 for a
while, a value chosen by looking at it in the running game by two people, and went back to 1.0,
the computed limit, once more of the levels had been looked at: the nearer band hid more of an
opening shot than it improved. At 0.60 a launch with no `FogBandScale` line present logged `fog
band: scaled to 0.60 of where the terms above it put it`, and a level authoring 8.0 to 32.0 came
out as 3.4 to 13.6 at a draw distance of 22 and 75.2 degrees. Dragging the developer menu's fog row through 0.55, 0.32 and
0.61 and back was picked up within the second each time and left the key at 0.60 in the file, so
the row round-trips. That session also had the device answering `table fog YES, w fog YES`, so it
ran on the per-pixel path, not the per-vertex ramp.

The lines to look for are:

```
[view_distance_fix] distance fog runs on the engine's own per-vertex ramp: ...
[view_distance_fix] fog tick active, g_level ........, g_frameDelta ........, settle 1.50 s
[view_distance_fix] fog band coupled at 0041F14A: ...
[view_distance_fix] level fog 6.0..14.0 -> 5.7..13.2 (draw distance 16, 60.0 degrees)
```

The last one appears once per level load and is the one to read the numbers off. Its absence, or a
"the fog regime is NOT changed" / "no per-frame fog tick" warning next to it, means that part
declined.

### The fog's owner, added later

Built and linked, `/W4 /WX` clean, and played: in a session of four in the Federation ship's gas
room every player's game kept the room's green, and the level's line read
`the colour differed across this module's own push 0 time(s)`. `fog_owner_test` covers the rule
and the push:
the gas room's green is the own colour of none of the eleven levels; a band the effects set without
their colour is honoured for exactly one substep and again each time it comes back; the band push
calls get, set without the fog bit, the band, set as before, and never the colour; and the gas room
is played frame by frame, a wandering band against the room's 6, 7, 11, the twenty second ramp, 12
and the restore, once with the tick as it was, which pushes on green and loses the colour and the
room's band end, and once as it is now, which pushes nothing until the restore and keeps both. The
lines to look for:

```
[view_distance_fix] the fog's substep of grace counts the engine's substeps at 004B8860, read out of the increment at 004757DB
[view_distance_fix] the fog's device writes are bound: std3D_setFogRange at 00487AC0, std3D_getRenderFlags at 00487A10 and std3D_setRenderFlags at 00487A20, read out of applyLevelFog's own calls at 0041F1C4, 0041F1DC and 0041F1E4; the device colour is read at 006FC988, 00854E50 and 006FC980
[view_distance_fix] the fog belongs to the effects now: the device colour AAFFAA is not this level's 000000, so the band they set (start 10.00 end 16.00) is left on the device
[view_distance_fix] the fog is this level's again after N frame(s): the engine applied it, and the band ....
[view_distance_fix]   the fog's owner (view_distance_fix): F frame(s) with the effects' fog, H band push(es) held back for them, G band(s) they set without their colour honoured for a substep, M band push(es) made, O of them over a band the effects had written; the colour differed across this module's own push 0 time(s) (must be 0)
```

The last is written for every level left and when the game closes. A warning in place of the second
names why the push fell back to `applyLevelFog`; a warning that the device colour is NOT read means
the old behaviour, green lost included.

### A multiplayer host's values, added later

Built and linked, `/W4 /WX` clean; **not yet played**. In a session a client runs the host's
`ViewRangeScale`, `FogBandScale` and `AuthoredFogBand` in place of its own, from memory, and its
own ini is not written (see the table above). `view_host_value_test` covers the choice: the host's
value while the host names one inside this DLL's clamp and this machine's own otherwise, a host's
value past the clamp or not a number refused, the draw distance held at 1.0 without a cell
watchdog whoever asks, and `EffectiveViewRange` left unwritten while the host's draw distance is in
force, the first value after the session written whatever it is. It also holds the table the
multiplayer checks a host's values against to this DLL's clamps and defaults and to the developer
menu's rows. The lines to look for on a client:

```
[view_distance_fix] the host's draw distance 1.75 is used for this session; this machine's own 2.50 stays in engine_fixes.ini
[view_distance_fix] the host's draw distance no longer applies: back to this machine's own 2.50 from engine_fixes.ini
```

The fog band has lines of the same shape, and the authored band names its two states `on` and
`off`.

### `RelocateVertexCache`, added later

Built and linked, `/W4 /WX` clean, full solution and the whole unit test suite still passes.
The twelve address operands and the three gate immediates were confirmed byte-for-byte against
the running retail image, not assumed from a disassembly view's mnemonics (the
`ADD EAX,imm32` short-form encoding in particular would have been guessed wrong). It has run in
the game since: the `ViewRangeScale` 2.5 field test above was made on a build carrying it and saw
no torn geometry. The line to look for:

```
[view_distance_fix] vertex table relocated to ........ (32768 slots of 64 B = 2097152 B), guard page ........ (PAGE_NOACCESS), gates 16384 -> 32768, 15/15 operands written.
```

Its absence, or a "not one byte patched" / "unexpected match count, unknown image" warning next to
it, means the relocation declined and the vertex cache stays at its retail 16384-slot limit.
Everything else in this DLL keeps working as it did before this feature existed.
