# holiday_bolts

Blaster bolts are red and green in turn, whoever fires them. Each is a round streak with a pale
middle, as long as the game's own. Only the picture changes: the speed, the aim, the damage and the
sounds are the game's own. The streak is built in code, with no model files and no game data. One
switch turns it on, off unless the settings file says otherwise. It needs none of the other Festive
DLLs.

In a multiplayer session each player turns it on for themselves, and nothing of it travels to the
other machines.

With the switch off, every hook this DLL places only forwards to the engine.

## Settings

`[holiday_bolts]` in `engine_fixes.ini`, read again about once a second, so an edit or the row
`Red and green blaster bolts`, under the developer menu's **Festive** heading, takes effect while
the game runs. The code default and the shipped value are the same.

| Key | Default | Meaning |
|---|---|---|
| `HolidayBolts` | `0` | `1` draws the bolts red and green in turn. |

## How it works

Every mesh goes through `rdMesh_draw`, bolts included, and that routine is detoured. A bolt is a
flat streak whose mesh name starts with `shot`, on one of eight models. In its place a round streak
is drawn between the same two ends, pointed at both, in the same matrix.

A bolt keeps its colour for as long as it flies, and the next one has the other colour. Where two
streaks fly side by side in one shot they have one colour each. A bolt is known by its place in
memory, and a place that was not drawn for a tenth of a second is taken to hold a new one.

The streak is opaque, at full brightness, depth tested and written, and fogged as the world is. The
shared code is `common/model_mesh.c`, `common/solid_shape.c` and `common/solid_draw.c`.

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its operands
are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `rdMesh_draw` | `0x0040F1E0` | detour, six bytes |
| the model being drawn | `0x005B8E68` (from `0x0040F1B0`) | read |

Records read: the thing, model and mesh records of `common/model_records.h`. Nothing is written.

## Limitations

* Friend and foe can no longer be told apart by the colour of a bolt.
* Missiles, thrown things, sparks and the flash where a bolt hits keep the game's look.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `holiday_bolts`:

* A `site` line for each pattern, the name and the address it resolved to.
* `installed: rdMesh_draw at 0040F1E0 goes through holiday_bolts (...)` The detour stands.
* `HolidayBolts=1: bolts are red and green from the next frame` The switch was read as on.
* `the first bolt: ..., N triangles` A bolt was drawn, once per switch on.

## Testing

Built and unit tested (`holiday_bolt`: the streak lies where the game's lies, a bolt keeps its
colour while it flies, the next one has the other, and only bolts are drawn; `solid_shape`: the
bodies it is made of). Not yet played.
