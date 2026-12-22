# editor_b3d_compatibility

**Produces:** `editor_b3d_compatibility.dll` -> `mods\`

What a level built in the OpenPhantom editor can carry that this engine has no path for. The first
of those is a sky. The developer panel can also put a sky made here behind any level, the game's
own included, for a player who wants to try one.

**A player of the unmodified game sees nothing.** The game's own levels carry no sky, and the
panel's Sky row starts on **Level's own**, so nothing is ever drawn until a player picks a sky. The
one thing that is there from the start is the module's hook on the world pass, which then calls the
engine and does nothing else.

## What stands behind a level today

Nothing is drawn. The background is the frame buffer cleared to a colour, and the colour is the
level's own fog colour, authored in the world header beside the fog band. The engine's clear is one
line: ask for the packed fog colour, clear the viewport to it. The fog band then blends the level's
geometry into that same colour as it recedes, so the background reads as air and not as a hole: it
is the far end of the fog, chosen by the level author.

So a sky is not a gap to be filled. It has to be drawn where the level is drawn, behind everything
it draws, and it has to stay out of the fog, or the engine paints it the colour it was meant to
replace.

## How a level carries one

A level file is a run of records, each an eight character tag and a four byte size. The obvious
place for the editor's own data is one more record, and two measurements rule that out.

**The engine's walk stops on a tag it does not know.** It looks the tag up in its table of twenty
three, and an unknown one resolves to the index one past the last, which fails the walk's own
bound. The block is stepped over once and the walk ends, so every record after it would never load.

**And a level's records are compressed.** The file opens with one plain record whose body is the
2200 byte header; that header carries a packed flag, and every level the game ships has it set, so
everything after it is a stream the engine reads through its own decompressor. Walking records from
the front would mean decompressing the level to reach the end of it.

So the editor appends a **trailer** instead, after everything the engine reads. The last twelve
bytes of the file are a footer, a four byte payload size then an eight character magic, and the
payload sits immediately before them:

```
 ... the level exactly as the engine writes it ...
 payload
 uint32  payload size
 char[8] "OPX_EXT1"
```

The engine never reaches it, so a level carrying one loads in the unmodified game byte for byte as
it did before. The module finds it from the end of the file, so the compression in front of it does
not matter.

Inside the payload is a run of blocks, each an eight character tag and a four byte size. That walk
is this module's own, so **a tag it does not know is stepped over properly**. The editor can add a
second kind of block later and an older build of this module still loads the level.

### The sky block, `OPX_SKY `

```
 uint16  version        1
 uint16  faces          how many face records follow
 per face:
   uint16 width
   uint16 height
   uint8  format        0: three bytes a pixel, blue green red, rows from the top
   uint8  reserved[3]
   width * height * 3 bytes
```

The faces are in the order north, east, south, west, up, down. A face whose width or height is zero
is one the author did not paint, and it is left out of the sky; nothing is invented for it. A
version this build does not know is refused whole and said so once, since a sky drawn from a layout
that has moved is worse than no sky.

No file format inside the block, because a decoder is a dependency and the editor is already holding
the pixels when it writes the level.

## The shape of the sky

Six faces around the eye, each cut into a grid of quads, built once as directions in the world's own
frame. It is at no distance, so only the direction of each corner matters: walking moves nothing and
turning moves everything.

A cube rather than a wrapped picture, because the camera can be pointed anywhere. A wrapped picture
has nothing straight up, an equirectangular one pinches to a point there, and both spend most of
their pixels near the horizon. A cube has no special direction and no pole to come apart. Every quad
also belongs to exactly one face, so its texture coordinates are its own place on that face.

Both halves of putting it on the screen come from the engine, not from arithmetic here:

| What | Where it comes from |
|---|---|
| the turn | the current camera's view matrix, whose three vectors the engine's own transform reads as the columns of the rotation. The whole matrix, so a camera that rolls carries the sky with it |
| the projection | the three cells the world refreshes when a view is set up: the focal length in pixels and the centre of the picture |

So a changed field of view, a changed resolution and a changed aspect all reach the sky without this
module being told about any of them.

Three pieces are where a sky goes wrong, and each has tests:

* **The near plane.** A quad with one corner behind the eye cannot be projected corner by corner,
  and dropping such a quad leaves a hole at the edge of the picture. Each quad is cut against the
  plane in front of the eye first, and a corner made by the cut carries its share of the position
  and of the place on its face.
* **Which way each face points.** A face built backwards shows its picture mirrored and no other
  check would say so, so each face's direction and its own up are checked against its neighbours.
* **The seam.** Filtering at the edge of a face reaches for texels that are not in that face's
  picture, and what comes back is drawn as a hairline down the sky. The corners are pulled in by
  half a texel, to where the outermost texel's own centre is.

## Skies made here

The developer panel's **Sky** heading offers eight styles: Clear day, Golden hour, Sunset, Starry
night, Overcast, Storm clouds, Twin suns and Alien dusk, and a variation number from 1 to 100 that
moves the clouds, the stars and the sun. `sky_procedural.c` works out every texel of the six faces
from the direction it stands for, so the clouds run on across the edges of the cube with no seam;
the same style and number give the same sky every time.

**How far down it comes is a choice.** The engine fades a level's distant geometry into its fog
colour, and until now the background behind it was that same colour. A sky that meets the fog at
eye level hides the outline of every far wall, but the camera mostly looks down at the player, and
in play such a sky showed only at the very top of the screen. So the sky goes on below eye level for
`SkyReach` degrees and fades into the fog under that (`sky_reach.c`). Below eye level its colours
and its haze are those of the same height above, as the editor's own skies do, so the two halves
meet without a line; the clouds there are clouds of their own rather than a reflection, and suns,
moons and planets stay where they are. The default, 90, goes all the way round; 0 meets the fog at
eye level. The fog colour is asked of the engine's own getter when the sky is made, at the first
frame of a level, so a flash that tints the fog for a moment is not baked into it.

A style picked in the panel is shown over a sky the level carries, because the player picked it on
purpose; **Level's own** gives the level its sky back. The panel writes its choice to the settings
file and this module reads it about once a second, so a change shows while the game runs. Making a
sky takes a moment, and it happens when the choice changes and when a level loads, never in an
ordinary frame.

The device is 16 bits a texel, so a smooth gradient would come out in bands; the made faces carry a
fine ordered dither that hides them.

## Where it draws

The world submit opens a scene, clears the picture when it was the one that opened it, returns early
when there is no world, and then applies the world's own render state as the last thing before its
first face is submitted. **That last call is the seam.** It is reached on every world submit, only
on a frame that draws a world, and only from the world's own pass, so nothing here can appear over a
menu, a briefing screen or a movie.

The sky is drawn first and the engine's state call runs after it, so the world takes its render
state from the engine rather than from whatever the pass left behind.

The clear was tried first and is the wrong site, for three reasons, each measured:

| | |
|---|---|
| it runs only when the world submit opened the scene | five routines can open one, text drawing among them, so anything drawn earlier in a frame took the sky away with nothing in the log to say so |
| it runs before the "no world" return | so it fired in frames with no level at all |
| it reads as "the clear is also the sky" | which the next reader has to un-learn |

**The redirect stays for the whole session.** It used to be written only while a level carried a
sky, and put back for the next level that did not. The panel's Sky row can ask for a sky in the
middle of a level, though, and something has to run every frame to notice, so the hook now stays
and, with no sky to draw, calls the engine and does nothing else. No other module redirects this
call.

One consequence, and it is a change, not a repair: on a frame where the engine skipped
its own clear, the sky is drawn anyway, where the unmodified game would leave the previous picture
standing. A sky covers every direction, so this is the better answer, but it is not what the engine
did.

## How a picture reaches the device

The engine has one texture creation path and everything in the game goes through it: a source buffer
in, a cache record out. Taking that path, and not making Direct3D surfaces by hand, keeps this out
of the graphics layer's way: every texture the game already draws was made by the same calls. It
asks two things of a picture:

* **Sixteen bits a texel in the device's own layout.** The pixels are packed here through the shifts
  in the format record the device chose, so a device that picks 565 and one that picks 555 are both
  correct and neither is guessed at. The palettised path the engine also offers is not used: 256
  colours is what a sky can least afford, and index 0 is the engine's colour key besides.
* **A size it will accept.** The engine clamps a texture to 256 on each axis and **crops** what is
  past that; it does not scale. `large_textures` raises that clamp when it is installed; nothing
  here asks it to and nothing here depends on it, so a face larger than the clamp is cropped by the
  engine and the log says what was uploaded.

The upload happens on the first frame a level draws, not when it loads, because the colour format a
picture is packed into belongs to the device and a module is installed long before a device is
opened. The engine's bind remembers the last record it was given, so the pass puts that memory back
at the end of it; without that the level's first face would be drawn wearing the sky.

**Giving a picture back.** The creation path links every record into the engine's own cache list,
so a sky's record is never simply freed: the engine would walk freed memory the next time it walked
the list. It is handed to the engine's own cache drop first, which unlinks it and releases its
surfaces, and only then freed. Before the panel could change skies at will this did not matter, and
each sky's pictures were kept until the game closed.

**A device that closes.** A change of resolution or of window mode closes the device, and the
engine lets go of every picture it holds, the sky's among them; a face whose picture is gone is
drawn plain white. The pixels of the sky being shown are therefore kept, and a face the engine let
go of is uploaded again on the next frame.

## Engine locations touched

| Site | What it is | What is done to it |
|---|---|---|
| the world pass's render-state call | inside the world submit, the last call before its first face | its displacement is redirected for the whole session; with no sky to draw the hook only calls the engine |
| the level load's one call | the campaign's call into the world loader, which has exactly one caller in the image | redirected, to learn which file was opened and whether it loaded |
| the engine's texture path | creation, bind, the bind cache invalidated, and one record dropped from the cache | called, never patched |
| the fog colour getter | the engine's own, the one its effects use to save the fog | called, never patched |
| the filled-shape drawer | the engine's own screen-space triangles | called through `common/screen_fill.c`, never patched |
| the current camera, the world's projection cells, the device's colour format | | read, never written |

Every one is found by a unique byte pattern and a pattern that fails disables that part and logs it.
The two redirects are the only writes.

## Configuration: `[editor_b3d_compatibility]`

| Key | Default | Meaning |
|---|---|---|
| `Enabled` | `1` | Whether the module installs at all. `0` reads no level's authored data, ignores the panel's Sky row and patches nothing. |
| `Sky` | `0` | `0` is **Level's own**: the sky a level carries, and for the game's own levels none. `1` to `8` is a made sky, in the order the panel lists them. A number past the last style reads as `0`. |
| `SkyVariation` | `1` | `1` to `100`, where a made sky's clouds, stars and sun fall. Outside that range it is brought into it. |
| `SkyReach` | `90` | `0` to `90`, the degrees below eye level a made sky comes down before the fog takes over. `90` is all the way round; `0` meets the fog at eye level. A level's own sky is drawn as its author painted it. |
| `SkyPerLevel` | `0` | `1` reads the three keys above from the level's own ones first, `Sky.coruscnt` beside `Sky`, and falls back to the shared ones for a level that has none (`common/sky_setting.c`). |

`Sky`, `SkyVariation` and `SkyReach` are written by the developer panel's Sky rows and read again
about once a second.

## Tests

`unittests/b3d_trailer.c` writes files of its own and reads them back: an ordinary file with nothing
of ours on the end, a footer claiming more than the file holds, a payload cut short inside a block,
and a block whose tag the reader does not know being stepped over.
`unittests/sky_data.c` covers the sky block, including a version it does not know, a face larger
than it reads, a face format it cannot unpack and a sky with nothing painted in it.
`unittests/sky_procedural.c` covers the made skies: every face filled, the same request giving the
same pixels, the twelve edges of the cube giving both faces the same colours, the horizon and
everything below it taking the fog colour in every style at a reach of 0, and at 45 and 90 the sky
coming down as far as the reach says and no further, still without a seam.
`unittests/sky_cube.c` covers which way each face points and that neighbouring faces meet along the
edge they share, the cut against the near plane, the half texel inset, and the turn and the
projection against a camera written by hand.

## What has been tested

Played on 2026-09-22 against the retail executable, with a Coruscant carrying a sky trailer written
by hand and the game's own levels either side of it.

* The level with a trailer drew its sky, and the log named all six faces at 256 square through the
  engine's texture path.
* The game's own levels loaded before and after it drew no sky, three times over. That build took
  its hook out again for them; this one leaves it in for the session and forwards.

The sky itself was built and played before the module read it from a level: behind the world in
Theed and on Coruscant, in a cutscene, seamless overhead, with the world drawn over it.

A level the editor itself wrote, carrying a sky it made, was drawn in the retail game on
2026-09-23, by the editor's own account.

Played on 2026-12-21 and 2026-12-22 in the retail game: all eight made skies picked from the panel
while a level ran, the variation changed, a switch to Level's own and back, and a second level with
another fog colour. A first build met the fog at eye level only and showed little but fog under the
tilted camera, which is why `SkyReach` exists; at 90 the sky was seen all round.

Not yet played: `SkyReach` below 90 in this build, the upload again after a change of resolution or
window mode, and a level carrying its own sky since the hook became permanent. Those are built and
unit tested only.
