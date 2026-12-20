# presents

The things to pick up are wrapped presents. Each has a box with a lid, a ribbon both ways round it
and a bow on top, in the colours of what is inside. Only the picture changes: what a present gives,
where it lies and how it is taken are the game's own. The box is built in code, with no model files
and no game data. One switch turns it on, off unless the settings file says otherwise. It needs none
of the other Festive DLLs.

In a multiplayer session each player turns it on for themselves, and nothing of it travels to the
other machines.

With the switch off, every hook this DLL places only forwards to the engine.

## Settings

`[presents]` in `engine_fixes.ini`, read again about once a second, so an edit or the row
`Presents for pickups`, under the developer menu's **Festive** heading, takes effect while the game
runs. The code default and the shipped value are the same.

| Key | Default | Meaning |
|---|---|---|
| `Presents` | `0` | `1` wraps the pickups below. |

## What is wrapped

| Pickup | Model | Paper and ribbon |
|---|---|---|
| the small health | `pwrbacta` | white and red |
| the full health | `pwraid1` | red and white |
| the shield | `pwrshld1` | blue and silver |
| the blaster, the gatling, the rocket launcher, Captain Panaka's gun | `pwrblst1`, `pwrrckt`, `pwrbaz1`, `pwrbiggn` | green and gold |

## How it works

Every mesh of every model goes through `rdMesh_draw`, and that routine is detoured. When the mesh
of a pickup comes by, the engine draws it first and works out the light on it. The box is then drawn
round it in the same matrix and in that light, a little larger than the mesh and never smaller than
a present needs to be, so it covers the thing whole. It stands where the thing stood and turns as
the thing turns. A second mesh of the same model is left out, since it would be inside the box.

The box is opaque, depth tested and written, and fogged as the world is. The shared code is
`common/model_mesh.c`, `common/solid_shape.c` and `common/solid_draw.c`.

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its operands
are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `rdMesh_draw` | `0x0040F1E0` | detour, six bytes |
| the model being drawn | `0x005B8E68` (from `0x0040F1B0`) | read |

Records read: the thing, model and mesh records of `common/model_records.h`. Nothing is written.

## Limitations

* Keys, tools and the other things a level's story asks for are not wrapped, because a player has to
  know them when they see them.
* Three things in the game that only stand there wear the small health's model, so they are wrapped
  as well.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `presents`:

* A `site` line for each pattern, the name and the address it resolved to.
* `installed: rdMesh_draw at 0040F1E0 goes through presents (...)` The detour stands.
* `Presents=1: pickups are presents from the next frame` The switch was read as on.
* `the first present: round ..., N triangles` A box was drawn, once per switch on.

## Testing

Built and unit tested (`present_shape`: the box covers the mesh on every side, stands where it
stood, stays in its buffer, and goes round the seven models and no other; `solid_shape`: the bodies
it is made of). Not yet played.
