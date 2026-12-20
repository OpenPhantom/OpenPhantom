# santa_hats

A Santa hat on the head of every character, droid and animal: a white brim, a red tube that folds
over above the head and hangs out behind it, and a white bobble at its end. The hats are built in
code from each model's own head, with no model files and no game data, and drawn on the head every
frame, so they follow every animation and cutscene. One switch turns them on, it is off unless the
settings file says otherwise. In a multiplayer session each player turns them on for themselves:
they are drawn on that player's screen alone, nothing of them travels to the other machines, and
another player sees hats only if they turn them on too. The hats do not need snow_mode.dll or its
snow.

With the switch off, the one hook this DLL places forwards to the engine and nothing on screen
changes.

## Settings

`[santa_hats]` in `engine_fixes.ini`, read again about once a second, so an edit or a row under
the developer menu's **Festive** heading takes effect while the game runs: the `Santa hats`
switch, and under it a number with a slider for each of the other four and `Reset hat to
defaults`, which writes the four standards back and leaves the switch alone. A change to any of
the four builds every hat again, once, the next time its model is drawn; the head is not measured
again. The code default and the shipped value are the same for every key, and the four standards
are the hat as it was first played.

| Key | Default | Meaning |
|---|---|---|
| `Hats` | `0` | `1` puts the hats on. |
| `HatSize` | `1.0` | The whole hat times this, `0.5` to `2`, about the point it sits on. Below 1 the brim and the tube's base keep the head's fitted radius, so the brim still goes round the head; the rest shrinks. |
| `HatFold` | `140` | The degrees the tube turns over, `0` to `180`. `0` is an upright cone, `180` hangs straight down. The bend keeps its length at every angle, so a larger fold curls the same tube tighter. |
| `HatFlop` | `0.5` | How far the tube runs on past the fold, `0` to `1`: the run is HatFlop over 0.5 times the standard run, the one that brings the tip of the standard 140 degree fold to 0.4 R over the brim's top (1.068 R). `0` ends the tube at the fold, `1` runs twice as far. |
| `BobbleSize` | `0.28` | The bobble's radius, `0.1` to `0.6` of the hat's radius. |

A value outside its range is held to the nearer end and one that is not a number falls back to
its standard. Where a setting would bring the tip or the bobble down into the head, the tube
rises that much further off the brim before it folds.

## Who wears one

Every model with a node named exactly `head`, the name the engine itself looks up: 158 of the 303
models in the retail archive. That covers the player, every NPC, the droids that are characters
(C-3PO, R2 units, pit droids, battle droids, droidekas) and the animals, the riding ones included
(kaadu, eopie, ronto, the swamp lizard, the fish).

These models have a head node and wear no hat, compared by the model's own 3DO name without regard
to case. The list is `SKIPPED` at the top of `hat_shape.c`:

| Model | What it is |
|---|---|
| `popgun.3do` | the turret |
| `statue1.3do` | a statue |
| `stap.3do` | the STAP, its battle droid rider part of the model |
| `sebulpod.3do` | Sebulba in his podracer |
| `anakpod.3do` | Anakin in his podracer |
| `corbus.3do` | the Coruscant bus with its driver |
| `cortaxi.3do` | the Coruscant taxi with its driver |

## How it works

**Where the hat goes.** The first time a model is drawn with the switch on, its head mesh is
measured in the head node's own frame. Up is world z carried back through the rest pose of every
node from the root to the head, since a few heads lean at rest, by up to 34 degrees (`21b.3do`,
`sithrace.3do`, `wookband.3do` and `njgsit1.3do` the most). The top is the highest vertex along up;
the hat's axis runs through the middle of the vertices in the top 35% of the head; its radius is the
widest a vertex stands from that axis in the top 45%, grown by 8%. Twelve of the 122 distinct head
models have no vertex in the band 25 to 45% below the top at all, and the pit droid's top 45% is a
single point, so half the widest in the top 60% is the least the radius can be. The hat sinks into
the head by 30% of the head's height, never by more than 0.8 of its own radius, so a head that runs
down a long neck still wears it on top.

**The hat.** In units of the hat's radius R: a brim reaching 10% past the tube; a red tube that
rises 0.8 R off it, folds over through 140 degrees on a bend of 0.65 R above the head, and hangs
on behind the head, turned 25 degrees toward the character's left, until its tip is 0.4 R over the
brim's top and about 1.8 R out from the head's axis, so a camera high above and behind the player
sees the fold and the bobble; the tube tapers from R to 0.2 R and the underside of the fold is
shaded darker than its top; a cap closes the tip; and a white bobble of 0.28 R hangs just past
it. That is the standard style; the four keys above change it, and the fixed numbers are named
constants at the top of `hat_spine.c` and `hat_mesh.c`. 127 vertices and 192 triangles in every
style, one draw call, built once per model and kept by the model record's address with the head's
measure. Every frame the record is checked against what it held when the hat was built, so
another model loaded at the same address is measured again.

**Drawing it.** `bapobj_drawAll` draws every character once a frame and calls `fx_thingDraw` for
each straight after the model draw. That function is detoured. Once the original has returned,
the head node's matrix is the one the head was just drawn with, so the hat goes to the device then
and there, through the same camera (`rdCamera_pCurCamera` + 8, the product `rdMesh_draw` forms at
`0x0040F210`) and the same projection and depth the model pipeline uses
(`rdMesh_cacheViewport`, `rdMesh_transformVerts`). It is opaque, depth tested and depth written,
fogged as the world is, and lands in the frame with the rest of the opaque world: before the
see-through faces, before falling snow and before the HUD, so a window, water or a snowflake in
front of a hat is drawn over it as it is over the head. The colour is the light the engine put
on the head this frame, averaged over its vertices, times a little shading by how far each part
of the hat faces away from the eye. A head the engine writes no light for gets three quarters.

No hat is drawn on a reflection (`bapobj_drawMirrored` calls with mode 1), on a thing the engine
culled, on a thing fading below half its opacity or dissolving, or on a body whose head, or any
node between the head and the root, is hidden: a severed head keeps its hat and a headless body
has none. A hat triangle nearer than 0.5 units to the eye is left out, so a first person camera or
a close cutscene shot is not filled with hat.

The draw goes through the engine's own state applier, texture binder and DrawPrimitive, the shared
code in `common/world_draw.c` and `common/world_project.c` that snow_mode.dll uses as well; the
hook and the model arithmetic are shared with snowballs.dll (`common/model_view.c`,
`common/model_frame.c`).

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its
operands are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `fx_thingDraw` | `0x00438E78` | detour, seven bytes |
| current camera cell and its transform at +8 | `0x006F83E4` (from `0x0040F210`) | read |
| model projection: centre, focal length, depth scale | from `0x0040EF45` in `rdMesh_cacheViewport` | read |
| depth compare cell, and the depth scale again | from `0x0040F0F3` in `rdMesh_transformVerts` | read |
| world state word, state shadow, applier, binder, gamma, device, scene, largest draw | from `0x0041B09F`, `0x00487275`, `0x004872B4`, `0x0048731B`, `0x00487BBB`, `0x00487716` | read, called |
| vertex fog cells | from `0x0041AF4E` and `0x0041AFD3` | read |

Records read, each offset checked in the bytes: the object's thing at +0x9C; the thing's type,
model, node matrices, hidden node and mesh lists, lit colours, opacity and dissolve; the model's
name, geosets, node count and nodes; the node's name, matrix slot, mesh, parent and rest matrix;
the mesh's colour slot, geometry mode, vertices and vertex count. `common/model_records.h` names each with
an instruction that reads it, and `common/model_view.c` holds the patterns.

## Limitations

* No hats in reflections.
* A character fading in or out loses its hat while it is under half its opacity, and a
  dissolving one has none.
* The hat is round and fitted to the head's widest point near the top, so on a long or flat head
  (a hammerhead, a battle droid) it is as wide as that point and a snout or horn lower down can
  show through or stand out of it.
* A model with no node named exactly `head` wears no hat.
* In a session the far players' bodies should wear hats on this screen as well: multiplayer.dll
  builds each one as an object in this machine's own object pool (`mp_body_spawn.c`), and the
  object draw at `0x00411028` draws every object with an actor and the present bit, with no class
  filter, through the same `bapthing_dispatch` and `fx_thingDraw` calls as any character.
  multiplayer.dll's own hooks there (on the head of the object draw, on `bapthing_dispatch` and
  on `halo_drawForThing`) call the engine for every object and pass its answer on, and it does not
  hook `fx_thingDraw`. That is read from the code; hats on far bodies have not been seen in a
  session yet.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `santa_hats`:

* A `site` line for each pattern, the name and the address it resolved to: `fx_thingDraw`,
  `model camera`, `model viewport`, `model depth`, and the shared draw layer's and projection's.
* `fx_thingDraw 00438E78, camera cell 006F83E4 (+8), centre ..., focal ..., depth scale ...,
  depth compare ...` The cells read.
* `fx_thingDraw at 00438E78 goes through santa_hats (the first hook on it)`, or `(in front of a
  hook already there)` when another DLL detoured it first. The detour stands.
* `installed. This machine's own picture, in a session too; off unless [santa_hats] Hats=1, read
  again about once a second`
* `Hats=1: every character wears a hat from the next frame of a level` The switch was read as on.
* `model obiwan2.3do at ...: a hat on node 5 (mesh 4, 67 vertices, ... nodes to the root), head
  height ..., hat radius ..., up (...)` A model was measured, once per model; `on the skip list,
  no hat` and `the head could not be measured, no hat` are the other two answers.
* `the hats are built with HatSize=1.00, HatFold=140, HatFlop=0.50, BobbleSize=0.28` The four
  numbers as first read; `the hats are built again with ...` when one changes.
* `the first hat: model at ..., N of 192 triangles (state ..., depth scale ... for models and ...
  for the world)` A hat was drawn, once per switch on.

## Testing

Built and unit tested (`hat_shape`: the head node and the skip list, the up axis through the rest
chain, where the hat sits on a head including leaned, empty, flat and degenerate ones, and the
per frame matrices, light, colour and near drop; `hat_mesh`: the brim, the fold's reach and
height, its clearance from the head, the taper, the bobble, the shading and the triangle budget;
`hat_style`: the four numbers' clamps, every slider at its ends and one step past them, all 81
mixes of the ends and the standards, the standard as first played and the upright fold of 0).
Played on 2026-12-19 with the first, upright shape: the hats sat on every head, droids included.
The folded shape was played on 2026-12-19. The four tuning keys and their rows are built and
unit tested and not yet played.
