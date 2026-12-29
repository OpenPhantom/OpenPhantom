# santa_sleighs

The game's vehicles are Santa's sleighs, and the player has one to fly. A sleigh is red with gold
runners and bells, and it is built in code, with no model files and no game data. There are two
switches, both off unless the settings file says otherwise, and neither needs the other. The DLL
needs none of the other Festive DLLs.

**The vehicles** only look different. They move, shoot, are hit and come apart as they always did.
In a multiplayer session each player turns them on for themselves, and nothing of it travels to the
other machines.

**The sleigh to fly** is parked beside the player when its switch goes on, and in each level after
that. A press of `B`, or of `Y` on a controller, next to it gets the player in. It flies like a
starfighter, the way its nose points, and leans into its turns with the player standing in it. The
camera follows behind. The next press brings it down to the floor below, and the player gets out
there. It is the only one that can be flown, and it is for single player only.

| | Controller | Keyboard |
|---|---|---|
| Get in, or land and get out | `Y` | `B` |
| Turn, dive and climb | left stick | the keys the player walks with |
| Set off, and go faster while held | right trigger | the run key |
| Slow down, and stop when held | left trigger | the jump key |

Once it has set off it goes on by itself. Stopped, it hangs in the air, and the stick moves it
straight up and down and turns it on the spot. Pushing the stick forward dives, as in an aircraft,
and `FlipUpDown` turns that round. The weapon fires as it does on foot, apart from the lightsaber.

With both switches off, every hook this DLL places only forwards to the engine.

## Settings

`[santa_sleighs]` in `engine_fixes.ini`, read again about once a second, so an edit or the rows
under the developer menu's **Festive** heading take effect while the game runs. The code defaults
and the shipped values are the same.

| Key | Default | Meaning |
|---|---|---|
| `Vehicles` | `0` | `1` draws the vehicles below as sleighs. The row is `Vehicles as Santa sleighs`. |
| `Ride` | `0` | `1` parks a sleigh beside the player. The row is `A sleigh to fly`. |
| `RideKey` | `66` | The key that gets the player in and out, as a virtual key code. 66 is `B`. |
| `RideButton` | `Y` | The button that does the same on a controller, by the name on an Xbox pad. Empty leaves it to the key. |
| `RideSpeed` | `2.0` | How fast the sleigh goes, in times a run, from 1 to 3. The row is `Sleigh speed`. |
| `FlipUpDown` | `0` | `1` climbs when the stick is pushed forward. The row is `Stick forward climbs`. |

The controller is the one in the slot `[controller_input]` `ControllerIndex` names, with the
`Deadzone` of that section.

## Which vehicles

| Vehicle | Model | What stays in sight |
|---|---|---|
| the STAP | `stap` | its rider, with reins in both hands |
| the tank | `tank`, `tanklow` | the turret and the gun, over a load of presents |
| the Coruscant taxi | `cortaxi` | its driver, with reins |
| the MTT | `mtt`, `mttlow` | nothing, it is one large sleigh full of presents |

Starfighters and the animals people ride keep their look.

## How it works

**The vehicles.** Every mesh of every model goes through `rdMesh_draw`, and that routine is
detoured. The body of a vehicle is left out, and the sleigh is drawn in the same matrix, so it
turns and leans as the vehicle does. The parts the sleigh would cut through are left out as well. The
light is the one the engine has put on a part that stays. A vehicle that is coming apart is drawn as
the game draws it. A body of another size than the game's, as in a mod, is left as it is.

**Parking it.** The engine's own floor probe is asked about eight spots around the player, two units
off, ahead first. The sleigh goes on the first one with the player's own floor under it and half way
to it. With none free it is parked where the player stands. The player can get in from 2.6 units
away, and the sleigh then slides to the player's feet. Parked, it keeps the light the player had
there. After a landing the player stands in it, so the button only gets them back in once they
have walked out of that reach. Before that change every press there got them in or out again, and
a jump or a Force push on the same button became a ride that ended on the spot.

**Flying it.** The engine walks the player through thirteen steps, 32 times a second, and each of
its modes may put a routine of its own in the place of any step. Flying is such a mode. The DLL has
routines for the timers, the steering, the pose, the move and the walls, and leaves out the pull to
the floor, the slopes and the ground actions. The engine still does the damage, the weapon, the
people in the way, the triggers on the floor and the camera. The mode is in the player's record only
while `Plr_RunPhases` runs, so everything else in the game meets a player who stands.

Two things the flight writes would outlast it. On foot the engine sets only the flat part of the
player's step, yet adds the height of it to where the player goes next, so the last drop of a landing
is cleared when a flight ends; left there, it pulled every jump after the ride towards the floor.
The buttons are read while flying, but an action they start, such as a Force push, waits for an
animation the flight never finishes, so the action slot is shown as taken while they are read.

`sleigh_flight.c` has the flying itself, with no engine in it. For walls the engine's own probe is
asked, with a ball of 0.4 units, and the sleigh slides along what it meets. It stays above the floor,
keeps 1.9 units free over the player's feet, and goes no higher than 14 units over the floor below.
Over a place with no floor it stays within 10 units of the last one, so it cannot leave the level.
Moving platforms and floors that hurt leave it alone while it is in the air.

**The picture.** The engine draws the player with a matrix, and that matrix is leaned before the
model is drawn. The sleigh is drawn straight after it in the same one. It is not there in a cutscene
or a talk, and is back afterwards.

**The camera.** Every level has sixteen camera settings. While the engine's camera routine runs, the
last one is the sleigh's and is forced, as the tripod guns force theirs. Straight after it the
level's own is back. Free look lets go of the camera for as long.

**Saving in the air.** The save is written with the player on the last floor below the sleigh where
the player can stand. Loaded, the sleigh is brought there again.

**The bells.** They are the shakes of `common/bell_sound.c`, one every four and a half units at
most every half second, and play at the player's place.

The shared code is `common/model_mesh.c`, `common/model_view.c`, `common/solid_shape.c`,
`common/solid_draw.c`, `common/floor_probe.c`, `common/level_place.c`, `common/bell_sound.c`,
`common/made_wave.c`, `common/pad_buttons.c` and `common/stick.c`.

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its operands
are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `rdMesh_draw` | `0x0040F1E0` | detour, six bytes |
| the model being drawn | `0x005B8E68` (from `0x0040F1B0`) | read |
| `fx_thingDraw` | `0x00438E78` | detour, seven bytes |
| `Plr_RunPhases` | `0x00448297` | detour, six bytes |
| the engine's table of the player's steps | `0x004B5228` (from `0x00448297`) | read |
| the player's record | `0x004B5220` (from `0x00448297`) | read and written |
| `player_save` | `0x004479D2` | detour, nine bytes |
| the engine's table of player modes | `0x004B54B0` (from `0x004479D2`) | read |
| `bapview_updateCam` | `0x00418544` | detour, nine bytes |
| whether a camera is forced, and which | `0x005BB4E8`, `0x005BB4F0` (from `0x00418544`) | written while it runs |
| the level | `0x008A0060` (from `0x0040C464`) | its last camera setting written while the camera's routine runs |
| `Plr_StandClipSelect` | `0x0044CD61` | called |
| `control_readAxis`, `control_isDown` | `0x0046507E`, `0x004653CE` | called |
| `bapmap_probeWall`, `bapmap_slideAlongFace` | `0x0040C1AE`, `0x0040CADB` | called |
| `Plr_HeadClearance` | `0x0040C464` | called |
| `bapmap_probeFloor` | see `common/floor_probe.c` | called |
| `bapsound_playByName` | `0x004171A1` (from its call at `0x004167B1`) | called |
| the cutscene lock | see `common/cinematic_gate.c` | read |

In flight the step's own fields of the player's record are written: the mode, the input, the speeds,
the heading, the move and the point it leads to. The offsets are in `ride_sites.h`.

## Limitations

* No vehicle of the game has a seat, so none of those can be flown.
* Nobody can walk into the parked sleigh or hide behind it, and shots go through it.
* It stays where it was left when a game is loaded in the same level. Switching it off and on brings
  it to the player.
* For walls the sleigh is a little wider than the player, so its ends can go into one.
* A roof or a ceiling the level was built without does not stop it.
* The lightsaber is not swung in the sleigh, and the mouse does not steer it.
* A cutscene that starts while the player is in the air may begin with the player there.
* With the switch turned off in the air, the player is put on the floor below.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `santa_sleighs`:

* A `site` line for each pattern, the name and the address it resolved to.
* `installed: vehicles as sleighs yes, a sleigh to fly yes. ...` Every detour stands.
* `Vehicles=1: vehicles are sleighs from the next frame` and `Ride=1: a sleigh to fly is
  brought to the player` A switch was read as on.
* `the first sleigh for stap.3do` One was drawn, once for each vehicle and switch on.
* `a sleigh is parked at X Y Z, the player is at X Y Z` It was brought.
* `a controller in slot N can fly the sleigh` A pad answered.
* `the player is too far from the sleigh at X Y Z to get in` The player has to be beside it.
* `the player is in the sleigh` and `the player has left the sleigh` The key or the button did it.
* `there is no floor below the sleigh to get out on` It flies on.
* `the sleigh is gone, the player was taken out of it` A death, a script or a loaded game did it.
  It is brought again when the player stands.

## Testing

Built and unit tested (`sleigh`: each fits its buffer, stands on its runners, keeps its load inside,
and stands in for the right parts of the six models and no other; `sleigh_park`: the spot it is
parked on, who can get in and its slide to the player; `sleigh_flight`: its speed, its turns, its
lean, what the floor allows and how it lands; `sleigh_air`: the player in it, over a small engine with a
wall, a ceiling and an edge; `bell_sound` and `solid_shape`:
the bells and the bodies it is made of). Not yet played.
