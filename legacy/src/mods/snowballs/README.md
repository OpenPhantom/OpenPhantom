# snowballs

Grenades, thermal detonators and Gungan energy balls are snowballs wherever they are seen: lying in
a level, in the hand, on the status bar and in flight. They go off in a burst of snow with the sound of one. Only what is
seen and heard changes: the throw, the bounce, the fuse and the damage are the game's own, so a
snowball hurts as much as a grenade. The ball, the burst and the sound are built in code, with no
model files, no recordings and no game data. One switch turns it on, off unless the settings file
says otherwise. It needs neither snow_mode.dll nor santa_hats.dll.

In a multiplayer session each player turns it on for themselves. A player with it on sees
everybody's grenades as snowballs, and a player with it off sees ordinary grenades. Nothing of it
travels to the other machines.

With the switch off, every hook this DLL places only forwards to the engine.

## Settings

`[snowballs]` in `engine_fixes.ini`, read again about once a second, so an edit or the
`Snowball grenades` row under the developer menu's **Festive** heading takes effect while the game
runs.

| Key | Default | Meaning |
|---|---|---|
| `Snowballs` | `0` | `1` makes all three snowballs. The code default and the shipped value are the same. |

## What changes and what does not

| | With the switch on |
|---|---|
| The grenade (`pwrgrend.baf`, shot kind 5), the thermal detonator (`pwrthrm1.baf`, kind 10) and the Gungan energy ball (`pwrgball.baf`, kind 12), in flight and lying in a level | a white ball over the model |
| The one in a hero's hand | the same ball |
| Their pictures on the status bar | a snowball, with the count written over it |
| Where one goes off | a cloud of snow in place of the fire, the sparks, the detonator's fireball and the scorch mark |
| An energy ball's sphere and the lightning on whoever it hits | a cloud twice the size of a grenade's |
| The orange light of the hit | white |
| The explosion's sound | a burst of snow, deeper for the detonator and the energy ball |
| The clank of a detonator that bounces | a soft thud |
| The detonator's white screen flash, the damage | as the game makes them |
| Every other weapon | as the game draws it |

## How it works

**The ball.** `fx_thingDraw` runs straight after the engine has drawn each object, and is detoured.
A model is looked through once for a grenade. `pwrgrend.3do`, `pwrthrm1.3do` and `pwrgball.3do` are
worn by the shots and by the pickups alike. A hero's model carries every weapon as a node and hides
all but the one in the hand, and its nodes `gun04`, `gun05` and `gun07` hold the three. Where one shows, the ball
goes to the device then and there. It is fitted to the mesh that was just drawn: the middle of its
vertices, through its node's matrix, and the furthest vertex as the radius. The ball is uneven
and nowhere thinner than that radius, so all of the grenade is inside it. It is opaque, depth tested
and written, fogged as the world is, and takes the light the engine put on the grenade. 86 vertices
and 168 triangles.

**The burst.** `shot_ends` decides every shot's end, and everything an explosion looks like is
started inside it. It is detoured too. While it runs for a snowball:

* a particle effect asked for at exactly the shot's own position is not started;
* a scorch mark within 1.5 units of it is not burned;
* the orange light is asked for in white.

An effect asked for there is also the sign that the grenade went off. A cloud of snow then starts
at the position: ten soft puffs that swell and fade, and forty eight lumps that fly out and fall,
over 1.4 seconds. A thermal detonator's is half as big again. The fireball a detonator leaves is a
shot of its own, and it carries the damage, so it stays and is only made unseen: its meshes are
hidden with the engine's own flags and the flames round it are not drawn.

What a victim does while the explosion runs is left alone, since its effects start at the victim's
own position.

The energy ball goes off in a routine of its own, `shot_energyBallDetonate`, detoured as well. It
makes a growing sphere, hangs two arcs of lightning on everyone within 4 units and plays its sound,
and the ball stays for half a second to fade. The ball and the sphere are hidden the same way, the
two calls that make the arcs are redirected and make none, and the cloud starts where the ball is.
Whom it hurts and how much stays in the original.

**The sounds.** An explosion plays one wave, by its file name, and that one call is redirected. So
are the energy ball's one and the one call the detonator's handler plays its clank with. The engine keeps a record for each
name with the loaded file in it, and a record that already holds one is played without a file being
looked for. So nine sounds are made in memory, three each for the two sizes of burst and for the
bounce, taken in turn, and each gets a record under a name of its own (`openphantom_snow1.wav` to
`9`). The engine then plays it as it plays any other, with the distance and the volume sliders
applied. If it has no record to give, the game's own sound is heard.

**The status bar.** The weapon picture is drawn by one call to `texture_drawSprite`, and that
routine ends in one call to the polygon draw. Both calls are redirected. While the weapon in the
hand is one of the three, the ball is drawn in the rectangle the picture was about to fill,
so a DLL that resizes the status bar resizes the ball as well.

**The clouds in the air.** Up to eight, stepped and drawn once a frame after the world and before
the HUD, blended, depth tested and without depth writes, so a wall hides them. They stand still in
the pause. A piece closer than 0.6 units to the eye is left out.

The shared code is `common/model_view.c`, `common/model_frame.c`, `common/world_draw.c`,
`common/world_project.c`, `common/level_clock.c` and `common/made_wave.c`.

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its
operands are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `fx_thingDraw` | `0x00438E78` | detour, seven bytes |
| `shot_ends` | `0x004535AF` | detour, six bytes |
| `emitter_spawnBuiltin` | `0x0042457D` | detour, six bytes |
| `fx_scorch` | `0x00456E8B` | detour, six bytes; decal_fix.dll's edits are further in |
| `shot_streak` | `0x00453256` | detour, eleven bytes |
| the head of the active shot list | `0x00872FB8` (from `0x004524E7`) | read |
| the sound call of `shot_impact` | `0x00453CB0` | redirected |
| the sound call of the detonator's handler | `0x00455E83` | redirected |
| `shot_energyBallDetonate` | `0x004560CB` | detour, six bytes |
| its sound call | `0x00456348` | redirected |
| its two calls to `fxzappo_create` | `0x0045621F`, `0x00456246` | redirected |
| `bapsound_findRef`, `bapsound_addExtraRef` | `0x00417043`, `0x0041705B` | called |
| the weapon picture's call | `0x0045980E` | redirected |
| the polygon call of `texture_drawSprite` | `0x00429853` | redirected |
| the status record | `0x0086D57C` (from `0x004597FE`) | read |

Records read: the shot's link, position, kind, flags and body (+0x00, +0x20, +0x80, +0x84, +0xA0),
the body's
thing and its link back to the shot (+0x9C, +0xA0), and the thing, model, node and mesh records of
`common/model_records.h`. Two things are written. The hidden flag of the
meshes of the fireball, the sphere and the spent energy ball goes with each when the engine frees
it. The wave pointer of our own nine
sound records (+0x38) is written before each play, since a level that ends takes the records with
it.

## Limitations

* The bubble weapon is held as a grenade by the game's own models, so it is a snowball in the
  hand too. Its picture on the status bar is the game's.
* A grenade seen in a mirror is a grenade.
* A fireball already in the air when the switch is turned on loses its flames and keeps its ball of
  fire until it burns out.
* A ninth burst within 1.4 seconds takes the place of the oldest.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `snowballs`:

* A `site` line for each pattern, the name and the address it resolved to.
* `fx_thingDraw at 00438E78 goes through snowballs (...)` and the same for `emitter_spawnBuiltin`,
  `fx_scorch`, `shot_streak`, `shot_ends` and `shot_energyBallDetonate`. The detours stand.
* `installed: the ball yes, its picture on the status bar yes, the burst of snow yes. ...`
* `Snowballs=1: grenades are snowballs from the next frame` The switch was read as on.
* `model ...: a snowball on node ..., radius ...` A model that shows a grenade, once when it is
  first drawn.
* `the first snowball: radius ..., N triangles (...)` A ball was drawn, once per switch on.
* `the first burst: a grenade at (...), end code ...` or `a thermal detonator`, once per switch on.

## Testing

Built and unit tested (`ball_shape`: the ball is closed, faces out, is uneven and is nowhere thinner
than what it covers, and the measure refuses vertices it cannot use; `ball_burst`: its life, the
pause, the light, a full pool, its buffer, and what is left out; `ball_models`: the names and the
hand of a made up hero; `ball_icon`: its place, shape and colours; `ball_sound`: its level, its ends
and its header). The grenade and the detonator have been played: in flight, on the ground, in the
hand, on the status bar, and the burst with its sounds. The energy ball has not yet.
