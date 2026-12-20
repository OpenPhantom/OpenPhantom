# candy_canes

Lightsabers are candy canes. Every blade, the player's, a companion's, Darth Maul's two and a far
player's, is a white stick with stripes winding round it and a hook at its end. Only the blade
changes: the hilt, the swing, the reach, the sounds and the damage are the game's own. The cane is
built in code, with no model files and no game data. One switch turns it on, off unless the settings
file says otherwise. It needs none of the other Festive DLLs.

In a multiplayer session each player turns it on for themselves. A player with it on sees
everybody's blade as a candy cane, and a player with it off sees lightsabers. Nothing of it travels
to the other machines.

With the switch off, every hook this DLL places only forwards to the engine.

## Settings

`[candy_canes]` in `engine_fixes.ini`, read again about once a second, so an edit or the rows under
`Candy cane lightsabers`, under the developer menu's **Festive** heading, take effect while the game
runs. The code defaults and the shipped values are the same.

| Key | Default | Range | Meaning |
|---|---|---|---|
| `CandyCanes` | `0` | | `1` makes lightsabers candy canes. |
| `StraightEnd` | `0` | | `0` bends the end over into a hook, `1` leaves the stick straight. |
| `OwnColours` | `0` | | `0` gives every cane red stripes and a red glow. `1` gives each the colour of its blade: blue for Obi-Wan, green for Qui-Gon, red for Maul and everybody else. |
| `Stripes` | `8` | 4 to 14 | How many stripes wind round it. |
| `Thickness` | `1.0` | 0.5 to 2 | Times a radius of 0.015 units, about as wide as the engine's blade. |

## How it works

**The cane.** Every mesh of every model goes through `rdMesh_draw`, and that routine is detoured. A
blade is a flat strip of four corners whose mesh name starts with `sabreblad`, on every model that
has a lightsaber, so no list of characters is kept. When one comes by, the cane is drawn in its
place, in the same matrix and between the same corners. The engine makes a blade longer and shorter
by moving those corners, so the cane grows out of the hilt and goes back into it with the blade. A
blade that is switched off gives no cane. multiplayer.dll gives the engine the corners of a far
player's blade for the length of the call, so that cane has the far blade's length.

Each stripe is made of triangles of its own, ten sides round, so its edge is sharp. With the hook
the straight part ends at 85% of the blade and the rest bends over, its highest point where the
blade ends. The cane is opaque, at full brightness as the engine's blade is, with its sides a little
darker so it looks round, depth tested and written, and fogged as the world is.

**The glow and the light.** The glow round a blade and the light it throws on the floor are the
engine's own, in the colour of the blade. `halo_draw` is detoured and the one call that puts a
blade's light into the world is redirected. With red stripes the colour is changed for the length of
the call and put back after it. With `OwnColours=1` neither is touched.

The shared code is `common/model_mesh.c`, `common/solid_draw.c`, `common/model_view.c`,
`common/model_frame.c`, `common/world_draw.c` and `common/world_project.c`.

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its operands
are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `rdMesh_draw` | `0x0040F1E0` | detour, six bytes |
| the model being drawn | `0x005B8E68` (from `0x0040F1B0`) | read |
| `halo_draw` | `0x00439AB6` | detour, nine bytes |
| the pool of glows | `0x006C4E88` (from `0x00439AC7`) | a colour written for one call |
| the blade light's call to `baplight_applyLight` | `0x00449C62` | redirected |

Records read: the thing, model and mesh records of `common/model_records.h`. Two colours are written
and put back: a glow's (+0x18 of its record) and the light's (+0x3C of the light in the player's
record).

## Limitations

* The hook bends inside the blade's length, so the cane does not reach further than the blade, and
  the part that hangs down hits nothing.
* A body that is fading out or coming apart has the engine's blade, which fades with it.
* `sithmrc2`, whose blade is a mesh of eight corners, keeps it.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `candy_canes`:

* A `site` line for each pattern, the name and the address it resolved to.
* `rdMesh_draw at 0040F1E0 goes through candy_canes (...)` The detour stands.
* `installed: the cane yes, its own glow and light yes. ...`
* `CandyCanes=1: lightsabers are candy canes from the next frame` The switch was read as on.
* `the first candy cane: on ..., N triangles (...)` A cane was drawn, once per switch on.

## Testing

Built and unit tested (`cane_shape`: the cane fits the blade, keeps its thickness, faces out, has as
much stripe as white, has no piece missing, stays in its buffer, and a blade in its hilt or a corner
that is no number gives none; `cane_colour`: the stripes and the glow by the model's name;
`candy_canes_row`: the menu's clamps and its reset). Played on 2026-12-19.
