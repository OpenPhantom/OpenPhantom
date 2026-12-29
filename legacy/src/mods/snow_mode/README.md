# snow_mode

Christmas snow. Flakes fall around the camera and a white layer lies on every floor that faces
upwards. One switch turns both on and it is off unless the settings file says otherwise. In a
multiplayer session each player turns it on for themselves: it is drawn on that player's screen
alone, nothing of it travels to the other machines, and another player sees snow only if they
turn it on too.

With the switch off, every hook this DLL places forwards to the engine and returns its result,
and nothing on screen changes.

## Settings

`[snow_mode]` in `engine_fixes.ini`. All seven are read again about once a second, so an edit or
a row under the developer menu's **Festive** heading takes effect while the game runs. That
heading holds the `Snow` switch, a number with a slider for each of the four numbers, and the
`Footprints` and `Settle` switches.

| Key | Default | Meaning |
|---|---|---|
| `Snow` | `0` | `1` draws the snow. The code default and the shipped value are both `0`. |
| `Flakes` | `700` | How many flakes fall around the camera, `0` to `2000`. `0` keeps the snow on the floors and stops it falling. |
| `FlakeSize` | `1.0` | How big the flakes are drawn, `0.5` to `3`. |
| `FallSpeed` | `1.0` | How fast the flakes fall and drift, `0.25` to `3`: it scales the time they step by, so `1` is gentle snow and `3` a blizzard. |
| `FloorCover` | `0.7` | How white the ground turns, `0` to `1`. A slope is as white as a floor up to about 66 degrees and gets less from there, and one steeper than about 78 degrees gets none. `0` keeps the floors as they are. |
| `Footprints` | `0` | `1` leaves the player's footprints in the snow while `Snow=1` and the floor snow is thick enough: `FloorCover` times the settling at least `0.35`. |
| `Settle` | `0` | `1` lets the snow settle while `Snow=1`: floors start bare and are white after about 90 seconds, the flakes thicken over about 30. |

## How it works

**The world frame.** `bapdraw_submitGathered` makes one call to `bapvrt_submitWorld` at
`0x0040684A`. That call is redirected. It runs only in a frame that draws a level, so menu frames
never get snow. In a live frame the hook copies the camera's twelve float transform the world is
drawn with and works out the eye from it, then calls the engine.

**Snow on the floors.** `bapvrt_submitWorld` draws each opaque world face at once, through one
call to the face routine `drawNGon` (`0x00487260`) at `0x0041B99D`. That call is redirected to a
small thunk that also passes the face record held in `ebx`. The engine's own draw goes first and
is untouched. A face then gets snow when its normal, as seen from the eye, points up: none at
78 degrees from flat, all of `FloorCover` from 66 degrees, a straight ramp between. Water, faces
drawn unlit, faces whose texture scrolls, faces on movers and faces the engine exempts from its
facing test are skipped. The face's transformed vertices are copied with their depth, their fog
word and their light, the light raised by a quarter, and the copy is drawn over the world with no
texture, alpha blended, without depth writes, and with the depth compare relaxed to let an equal
depth through, the rule the engine's own deferred flush uses for decals. Decals, models,
see-through faces and the HUD are drawn later and land on top. The faces are collected in two
lists, with fog and without, and drawn as triangle lists after the world, or between two faces
when a list fills.

**Falling snow.** A callback at the head of `render_frameEnd` (common/frame_hook) draws the flakes
after the sorted see-through faces and before the HUD. The flakes live in a box ten units across
and seven high around the eye; every axis wraps, so the density stays the same and nothing piles
up. They fall 0.35 to 0.6 units a second with a slow drift, stop while the level is frozen or a
menu is over it, and fade out at the box's edge and close to the camera. Each is projected with
the engine's own projection and fog word, drawn as a small diamond, depth tested against the
world, and fogged as the world is. A flake is 0.008 to 0.016 units across and shrinks with
distance like the world does; the largest is held to 4 pixels on a picture 1080 lines high and
grows with the picture's height. `FlakeSize` multiplies both.

**Footprints.** The engine already prints the player's steps: the dark wet print a body leaves
for eight seconds after it walked through water. Its print pass compares the age of the last
wet step with the float 8.0 at `0x004A84BC`, an operand no other instruction reads. That
operand is repointed once at install to a float of this DLL's, which holds 8.0 while the prints
are off and 3.0e38 while they are on, so every step on a floor that is not water prints. They
are on while snow is live, the switch is on, and the floor snow is thick enough: `FloorCover`
times the settling floor factor at least 0.35, since prints on bare or barely white ground
looked odd in game. With `Settle=1` at the default cover the prints start about 45 seconds into a
level, and with `FloorCover` under 0.35 there are none. This is decided each frame after the level
has been judged, and a level start puts the prints out, because the player takes steps before the
first frame is drawn. The Christmas Beta decided it earlier, and an indoor level could get one wet
print at its start. Under a roof the window is 8.0 again, so no step prints on a floor without
snow. With the prints on, the print's life (the immediate 4.0 at `0x004385F1`) becomes 14 seconds
and the number of prints one polygon keeps (the `push 2` at `0x0043AA99`) becomes 6; each is
checked for its expected value before it is written, and both go back when the switch does.
The print pool also leaks: `fxprint_tick` (`0x0043A44E`) never frees a static print slot that
was projected within its own short life, so after about 256 prints in a level no print of
any kind appears until the next. While the switch is on, once a frame, every slot that is in
use, static and already projected has its in use word cleared, the store the tick itself
makes when it frees a slot. The sweep is `common/print_pool.c`, and decal_fix's
`PrintPoolRepair` runs the same one for everyone; with both loaded, whichever sweeps second in a
frame finds nothing left to free. The print keeps the game's own dark blue colour.

**Settling.** The engine tells every module a level has begun with `module_broadcast`
(`0x0046F3C3`) and message 5, from `campaign_run` (`0x0043ED1C`: a new game, the next level, a
restart, the level selection) and from every save load (`0x0043FA8D`). Both calls are
redirected to count level starts and call the original. A clock counts the seconds of a level
played with snow live, stepping with the flakes' own step so a pause stops it, and starts again
at a level start and when Snow goes on. With `Settle=1` the
floor cover is multiplied by the clock's share of 90 seconds, and only the first part of the
flakes is drawn, its share of 30 seconds rounded up, so the field thickens without being
scattered again.

**Leaves and invisible floors.** Colour 0 of a level's texture pages is see-through. Bushes, railings
and grilles are drawn that way, and so are floors that cannot be seen and only stop a body, as the
one over the first Coruscant dock. Snow would fill the holes, so each floor picture's share of such
texels is counted once a level, and a face with more than 6 in 100 gets no snow. The count reads the
page the engine keeps in memory. It is in `snow_cutout.c`.

**Where it snows.** Not at all in three levels: the Trade Federation ship and the final level,
both indoors throughout, and Otoh Gunga, under water. Everywhere else a floor with a roof over it stays bare
and a flake under a roof is not drawn. This is how snow behaves and has no switch. The level is
told by its own file name: the campaign index and the level table (read out of `0x0043EC52`)
name the row being played, and a save load and dev_overlay's start level both set that index
before they load. When the name cannot be read the three levels are told by their grids, 232 by
170, 145 by 94 and 190 by 114 cells.

The level data has no indoor marker, so a roof is geometry: a world face that is not within a
tenth of upright, not on a mover, drawn, not water and not see-through, lying over the point
and at most 8 units above it (`SNOW_ROOF_REACH`). The world is a grid of one unit cells and a
face is listed in every cell it covers, so on the first frames a level is drawn with snow on
the grid is read once, four milliseconds a frame until done, through guarded copies into this
DLL's own arrays: each cell's roofs, the highest of them for a quick refusal, and the set of
floor faces with a roof between 0.3 and 8 units over their middle. Nothing reads engine memory
for this after that. A drawn floor face costs one probe of that set, a flake a cell lookup and
at most a few point in polygon tests. No snow is drawn while the index is being built.

The camera floats above a room's roof, so flakes between it and the roof would fall over the
room. So while the player is indoors no flake is drawn at all: they fade out over half a
second as the player goes in and back in as the player comes out, so a door is not a hard
cut. The player is the view's anchor, the point the camera follows (the current view state,
read out of `0x0043E9FB`, holds it at +0x14; `bapview_buildEye` adds the camera's offset to
it at `0x00418239`). Indoors means a roof 0.3 to 8 units above that point, the test the floors
use, or a painted cell. If the view does not resolve the log says so once and each flake
answers for itself as before.

Some interiors have no ceiling in the level data, the palace corridors of the Queen level
among them, so `snow_indoor_table.c` holds interiors marked by hand: runs of grid cells, `{
level, y, x0, x1 }`, made with a local painting tool and pasted in. It ships empty. When a
level's index is built its runs become one bit a grid cell, so a lookup is one bit test: a
floor whose middle is painted stays bare, a flake in a painted cell is not drawn, and the player
in one turns the flakes off. The table is used only when the level's name read; the log says
how many painted cells apply, once per level.

If the index cannot be built, floors are not masked and the flakes fade out while a roof is
over the player, read one cell a frame (over the eye when the view did not resolve either).

Both halves draw through the engine's own state applier and texture binder, so the engine's
record of what the device holds stays true, and call `IDirect3DDevice3::DrawPrimitive` through the
device's table as `drawNGon` does. The flags never include ZBIAS. That draw layer and the
projection are shared code, `common/world_draw.c` and `common/world_project.c`, which
santa_hats.dll links as well; each DLL finds its own copy of the locations, and their lines in the
log come after this DLL's own three sites.

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its
operands are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `bapvrt_submitWorld` call in `bapdraw_submitGathered` | `0x0040684A` | redirected |
| opaque world face call in `bapvrt_submitWorld` | `0x0041B99D` | redirected |
| world state word | `0x005BF9E0` (from `0x0041B09F`) | read |
| state shadow, last texture, state applier, texture binder | from `0x00487275` | read, called |
| gamma switch and table | from `0x004872B4` | read |
| device cell and the DrawPrimitive slot `0x70` | from `0x0048731B` | read |
| in a scene | from `0x00487BBB` | read |
| largest draw | from `0x00487716` | read |
| projection, fog and clip cells, depth compare cell | from `0x0041AF4E` and `0x0041AFD3` | read; the compare cell is changed during the floor draw and put back |
| level frozen, not in gameplay | from `0x0043EA13` | read |
| `render_frameEnd` | `0x0046C139` | detour through common/frame_hook |
| print pass wet test | `0x004385C9`, window operand `0x004385DC` | repointed to this DLL's float |
| print life immediate | `0x004385F1` (from `0x004385EE`) | 4.0 or 14.0 |
| per polygon print cap | `0x0043AA9A` (from `0x0043AA99`) | 2 or 6 |
| print pool, 0x100 slots of 0x48 bytes | from `0x0043A454` in `fxprint_tick` | in use words cleared |
| level start broadcasts | `0x0043ED1C` and `0x0043FA8D` | redirected |
| campaign index and level table | from `0x0043EC52` | read once per level |
| current view state, its anchor at +0x14 | from `0x0043E9FB` (`bapview_buildEye` `0x004181B9`) | read once a frame |
| world grid: width, height, cells, vertices | world `+0x70`, `+0x74`, `+0x90`, `+0x9C` (`bapmap_cellAt` `0x0040D8CB`) | read once per level |
| a cell's slots and face lists | `0x0040D595` | read once per level |

Both redirects are written through one journal: either both stand or neither does. If the face
call does not resolve, falling snow stands alone, and the log says which halves are installed.
The two level start redirects have a journal of their own, both or neither, and so does the
wet test's operand; either refusing takes back only itself and its switch has no effect. Both
switches need the falling snow's frame hook and are placed only once it stands.

## Limitations

* Inside versus outside is geometry, not knowledge, and not perfect. An interior without a
  ceiling over it, as in parts of the palace and the hangars, still gets snow until it is
  painted in `snow_indoor_table.c`, which ships empty. A grate or
  foliage overhead counts as a roof. A mover or a door is never a roof. A roof more than 8 units
  up does not count.
* A flake at the edge of a roof is drawn or not as a whole, so flakes stop at the roof's edge.
* Under a roof, or on a balcony with one overhead, the player sees no flakes anywhere, even
  falling outside the window.
* Flakes are not lit: they stay white in a dark room, dimmed only by fog.
* Flakes behind a window or other see-through face are drawn over it, since such faces do not
  write depth.
* Floors drawn through the engine's sorted path get no snow: see-through faces, the colour-only
  group, and textures marked see-through while that path takes them (the material flag tested at
  `0x0041B277`). A floor drawn on the opaque path with holes in its texture gets a film of snow
  over the holes.
* Moving platforms, water and floors with scrolling textures stay clear.
* Without a depth buffer, the world state word `0x8033`, nothing is drawn and the log says so once.
* In a multiplayer session it is each player's own picture, as above. Snow in a session has not
  been seen yet.
* Footprints are the player's only: the engine prints no other body's steps. They are the wet
  print's dark blue, not a hollow in the snow, and they show under dxwrapper only with
  decal_fix.dll, which the log warns about once.
* Settling starts again at every save load, since a load is a level start to the engine.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `snow_mode`:

* `installed: falling snow yes, snow on floors yes.` Both halves stand.
* `snow on floors installed: the opaque world face call at 0041B99D ...` and
  `the world submission call at 0040684A goes through snow_mode ...` The redirects.
* `Snow=1: snow is drawn from the next frame of a level (Flakes=700, FlakeSize=1.00,
  FallSpeed=1.00, FloorCover=0.70)` The switch was read as on, with the four numbers in force.
* `snow on the floors: the first frame laid it on N faces ...` The floors drew, once per switch on.
* `falling snow: the first frame drew N of 700 flakes ...` The flakes drew, once per switch on.
* `footprints installed: the wet test's window at 004385DC reads ...` and
  `settle installed: the level start calls at 0043ED1C and 0043FA8D go through snow_mode ...`
  The two switches' writes stand.
* `Footprints=1, Settle=1 (each draws only while snow does)` A switch was read.
* `footprints waiting: the floor snow is thinner than 0.35 (FloorCover 0.70 times settling
  0.12)` The switch is on and the prints wait for the snow, said once each time they start
  waiting.
* `footprints on: every step on a floor that is not water prints ...` and `footprints off: ...`
  The print pass changed state. `footprints: freed N print pool slots ...` The pool sweep ran,
  once per switch on; with decal_fix sweeping too it may never be said, as decal_fix frees the
  slots first.
* `Settle=1 has no effect: ...` The clock cannot run; the snow is drawn settled.
* `level gunga: no snow here, Otoh Gunga is under water (told by its name)` and the same for
  fedship and final. The gate, once per level.
* `level swamp: snow falls; indexing the roofs of its WxH cells`, then
  `level swamp: roof index built from N slots, F faces, R roofs; C of U upward floors are
  covered, P of them by painted cells; T ms over K frames` The index stands.
* `snow on the floors: the first frame laid it on N faces ...; M faces under a roof and H with
  holes in their picture stayed bare` The bare floors at work.
* `level ...: the roof index could not be built ...` The fallback is in use.
* `level queen: N painted indoor cells apply, from R runs; C cut to the grid, X refused` or
  `level ...: painted indoor areas are not used, the level's name did not read` Once per level.
* `cover: the view state did not resolve, so the flakes do not stop while the player is under
  a roof` Once, at install, only when it did not resolve.

## Testing

Built and unit tested (`snow_field`: the wrap, the box, the floor ramp, the flake quad;
`world_project`, in common: the eye from the transform, the projection under both depth
compares, the fog word; `snow_rules`: which print slots the sweep frees and the settling ramp;
`snow_roof`: a roof made from a face, inside it seen from above, its height, a synthetic grid
with one ceiling, the address set; `snow_cutout`: the patch of a page a floor shows, and the share
of it that is see-through).
Not yet run in the game.
