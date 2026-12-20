# snowmen

Snowmen stand about in the levels that have snow: three balls of snow, coal eyes, mouth and buttons,
a carrot for a nose, stick arms, a scarf and a top hat. There are twenty to forty in a level, in the
open with a wall behind them. They are built in code, with no model files and no game data. One
switch turns them on, off unless the settings file says otherwise. They need none of the other
Festive DLLs and do not need the snow to be on.

They are a picture only. Nobody can walk into one or hide behind one, and shots go through them.

In a multiplayer session each player turns them on for themselves. The spots are the same for
everybody, and nothing of them travels to the other machines.

With the switch off, the hook this DLL places only forwards to the engine.

## Settings

`[snowmen]` in `engine_fixes.ini`, read again about once a second, so an edit or the row `Snowmen`,
under the developer menu's **Festive** heading, takes effect while the game runs. The code default
and the shipped value are the same.

| Key | Default | Meaning |
|---|---|---|
| `Snowmen` | `0` | `1` puts snowmen in the levels that have snow. |

## How it works

**Where they stand.** The spots are a table in `snowman_spots.c`, picked once for each level out of
its floors and walls: under the open sky, on a flat dry floor, near a wall, clear of every route a
character walks and of everything that moves, and nine units at least from the next one on the same
floor.

| Level | Snowmen |
|---|---|
| `swamp` | 35 |
| `queen` | 40 |
| `espa` | 40 |
| `race` | 40 |
| `maul` | 21 |
| `bigcity` | 20 |
| `garden` | 32 |
| `assault` | 40 |

Each spot names a corner of the floor beside it. Before one is drawn that corner is read from the
level being played, and if it lies somewhere else the snowman is left out. A modded level with other
floors has none in the wrong place.

**The light.** The engine's own routine gives the light on that floor corner, and half of its colour
is taken out, so a snowman is white in a yellow street and dark at night.

**The drawing.** `fx_thingDraw` runs once for every object of the frame. The snowmen are drawn at
its first call, before smoke and glass, so those are seen in front of them. One that is behind the
camera, outside the picture, further than 60 units away or wholly in the fog is left out. Past 13
units a simpler one is drawn. They are opaque, depth tested and written, and fogged as the world is.

The shared code is `common/solid_shape.c`, `common/solid_draw.c`, `common/model_view.c` and
`common/level_place.c`.

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its operands
are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `fx_thingDraw` | `0x00438E78` | detour, seven bytes |
| `baplight_resolveVertexColour` | `0x004075C6` | called |
| the level being played | `0x008A0060` (from `0x00449C53`) | read |

Read from the level's record: the ambient light (+0x60) and the floor corners (+0x9C). Nothing is
written.

## Limitations

* The spots are for the retail levels. A level of another name has none.
* They throw no shadow.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `snowmen`:

* A `site` line for each pattern, the name and the address it resolved to.
* `installed: fx_thingDraw at 00438E78 goes through snowmen (...)` The detour stands.
* `Snowmen=1: snowmen from the next frame` The switch was read as on.
* `the first snowmen: espa, 3 of its 40 in sight` Some were drawn, once per switch on.

## Testing

Built and unit tested (`snowman`: he stands on the floor, fits his buffer near and far, and wears
every part; every level with snow has its spots, none close to another; a floor corner that lies
somewhere else is refused; `solid_shape`: the bodies he is made of). Not yet played.
