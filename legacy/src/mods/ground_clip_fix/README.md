# ground_clip_fix

**Produces:** `ground_clip_fix.dll` -> `mods\`

Stops a character being pushed down through the floor it is standing on, and a swimmer being taken
through the floor of a pool whose water is let out. Closes a gap in one railing.

## Supported executables

Retail `WMAIN.EXE`. The contact handler resolves through a masked pattern, because its operand is
an absolute address, and the two crusher sites by plain pattern; a site that does not match
switches off the part that needed it and the log says which.

## The symptom

A character sitting on a box can be walked down through it and under the level by bumping into
them. Standing on their head and jumping does it fastest. They never come back up. It happens in
the 1999 game as shipped and has nothing to do with this project's other fixes.

## What is actually wrong

**The character is not failing a collision test. She is not taking one.**

`FUN_004362C8`, the character movement function, reads the movement mode at `character+0x98` before
it does anything else, and jumps clean past the whole collision block when bit 0 is set:

```
004363DF  mov  eax,[edx+0x98]
004363E5  and  eax,1
004363EA  jnz  0043650B          past the swept test, straight to the commit
```

The allow flag it commits against was already reset to permitted at the top of the step by
`FUN_00435c67`, so the move is committed unconditionally.

That exemption is sound while its assumption holds. These are the static, seated characters that
fill out a street and never go anywhere, so testing them would be work for nothing. Read out of one
level with `[diagnostics] Characters`:

| mode | who | tested |
|---|---|---|
| 0 | every ordinary NPC, including the one stood next to her who never sinks | yes |
| 1 | a fixed prop | no |
| 3 | the seated background characters, including the one that sinks | no |
| 5 | one character, bit 0 set alongside another bit | no |

**Contact breaks the assumption.** The handler in `enemy.c` at `FUN_00436a68` adds an
impulse to a character's velocity on contact without asking whether that character can be moved
safely. Standing on her points it down. The movement function integrates it and commits the result
at `0x0043655E` with nothing consulted, and the landing path then clears the velocity while leaving
the position where it ended up, so the next push starts from there.

## What this changes

**Exempt from collision does not mean static, and that distinction cost a shipped regression.**

The obvious repair is to clear the velocity of any character the engine will not collision test.
That was built, shipped, and was wrong. Two populations carry the exemption:

| | | |
|---|---|---|
| seated background characters | never move | clearing a velocity they never carry costs nothing |
| ships, birds, droids on flying platforms | exempt **because** they fly | they move by velocity, and clearing it froze every one of them |

No field separates the two. What separates the cases is **where the velocity came from**: a scripted
mover sets its own, while a contact adds one through the handler in `enemy.c`.

So this hooks the contact handler, remembers the velocity of the character being contacted, lets the
handler run, and puts the velocity back if that character is one nothing will collision test. A
ship's own velocity is identical either side of that call, so there is nothing to undo and it is
never touched. Only a velocity the handler itself changed counts as a push.

It restores the previous value, not zero, so a flying character contacted mid flight keeps
the course it arrived with instead of stopping dead. Everything else the handler does, damage
included, is left as the engine wrote it.

## The second route: a crusher takes its riders down with it

Found in the final level's opening cutscene, where two characters stand still and descend five
centimetres into the floor over about two seconds, then return to it when the cutscene ends and the
script repositions them. Nothing in this project causes it: it happens with every mod disabled, and
it is identical at 30 frames a second and at 100.

**What is under them is a crusher.** Mover 87 in that level is a `kMover_Kervorkian`, and one of its
collision polygons sits at floor height in that room. The floor probe selects it as the surface they
are standing on, so when the mover runs its 29 units of travel they ride it down through the floor
that is actually drawn there. A hardware write watch named every writer of their height, which is
how the mover was identified.

**The carry is not doing anything wrong.** Its numbers are real work: the pose advances about 0.45
of its travel each tick, the rotation delta is exactly zero, and the translation delta is a steady
-0.0008 in Z. That is also what a descending platform looks like, so the
translation cannot be refused on its own account without freezing every rider on every lift.

**The mover's type is not the test, and assuming it was would have broken real platforms.** The
first version refused every carry a crusher made. Decoding every shipped level's animated-object
records showed why that was wrong: there are about sixty four crushers in the game, and fifteen of
them carry walkable faces and descend. Several are plainly transport, including an articulated
ninety unit lift in BIGCITY.

**What separates them is the rate, and the levels separate cleanly.** Units of descent per tick:

| | units per tick |
|---|---|
| FINAL 87, the one at fault | 0.00081 |
| slowest genuine platform (BIGCITY 76, GUNGA 4, BIGCITY 65) | 0.03233 |
| fastest (BIGCITY 49, the ninety unit lift) | 0.58195 |

A factor of forty, with nothing in between. So the test is what the mover is *doing*: one creeping
down at less than a fiftieth of a unit a tick is transporting nobody anywhere, and the only thing
carrying a rider on it achieves is to sink them. The limit sits six times above the fault and six
times below the slowest real platform, so neither side is near it, and a crusher moving upward is
left alone regardless.

FINAL 87's five centimetre displacement is byte-proven in the level and matches the rate measured in
the running game, so the level really does author a floor panel that drops five centimetres. The
characters riding it down is the game working as built; it simply reads as sinking.

**Both routes have to be closed, and this cost a wrong fix first.** Refusing the carry alone reduced
the fall from five centimetres to one and a half and did not stop it, because
`move_snapToGround` pulls an actor onto any floor within 0.35 units below their feet, every tick,
and the crusher's polygon is that floor. A character released by the carry is snapped straight back
down onto it. So the ground snap exempts a character standing on the same mover the carry refused,
recognised by id, because the snap is handed no delta of its own and cannot measure the rate itself.
That is the shape the function already uses: it exempts a corpse and anything with a move mode of 2
or more outright, and both keep their authored Z.

An earlier attempt guarded the wrong invariant, refusing to leave a rider below the floor its own
contact had selected. It never fired once. That is itself the evidence: the floor under them
descends with them, so by that measure nothing was ever wrong.

## The pool that drains

Reported as falling through the world while waiting in a pool for the water to go down.

The swim tick at `0x0044D2CB` puts the player's feet 0.72 under the surface on every step, then ends
the swim if the water there is less than half a unit deep. It measures from the feet it has just
placed, so the answer is always 0.72. Water that a level lowers past the pool's floor therefore
takes the swimmer with it. The floor probe at `0x0040BE00` accepts a floor up to one unit above the
feet; past that there is none, the swim turns into a fall, and after eight units the fall is a
death, with the camera looking down from above.

It is a fault of the 1999 game and none of these mods takes part in it. `SinkingWater` answers the
one call that asks for the surface. While more than 0.22 of a unit stands over the floor the
engine's own answer goes back untouched. Under that, the answer is the height that puts the feet on
the floor, and the engine's own test ends the swim.

## The railing in the first hangar

Reported by a player: on the Federation ship, a droid on the railed platform beside the ramp slips
off it.

The engine's wall probe stops a body from the front of a face only, so a wall needs a face looking
at whoever it is meant to stop. Along the ramp the railing is three faces, one a metre. The two in
cells (133,130) and (134,130) look at the platform. The third, polygon 4 of cell (135,130), has the
same picture and the same height and looks the other way, so from the platform there is no wall
there. A droid that has lost sight of the player walks straight at them, and with the player down
in the bay that way can lead through this metre and onto the ramp.

Measured with the retail executable's own wall probe, slide and floor probe run over the level's own
cells, with the engine's step for a walking character and bodies of four sizes. Of 10,350 ways from
the platform toward points below it, 3,807 went through the railing for a battle droid and 1,010
for the player. With the face stopping from both sides none did, for any of the four.

`SolidRailing` asks the wall probe a second time when it found nothing beside that face, with the
face turned by the engine's own bit (`0x80` at `polygon+0x0F`), and puts the bit back at once. The
face is recognised by its cell, its four corners and its direction, so no other level is touched.

Turning the face for good was tried on the same data first. It closed the platform side and opened
the other: a body coming along the wall from the corridor then went through the end of the railing.
As it is now, those ways end exactly as they do in the retail game.

## Configuration: `[ground_clip_fix]`

| Key | Default | Meaning |
|---|---|---|
| `Enabled` | `1` | off leaves the engine's own behaviour, and says so in the log |
| `CrusherCarry` | `1` | guard both routes by which a crusher takes a character down with it. Off restores the engine's own behaviour, including the descent through the floor. Installed both-or-neither: either half alone leaves the fault in place, so a partial install would report success and change nothing |
| `SinkingWater` | `1` | put a swimmer on the floor when the water sinks to it. Off lets the water take them through it, as in the retail game |
| `SolidRailing` | `1` | make the railing in the first level's hangar stop a body from both sides, the player included. Off leaves one metre of it open from the platform |

## Engine locations

| Site | Retail VA | What |
|---|---|---|
| contact handler, `enemy.c` | `0x436A68` | detoured; a contact push is taken back off a character nothing will collision test |
| `bapmap_carryRider` | `0x40AF4C` | detoured over a 9-byte prologue, **only** when `CrusherCarry=1`; the engine's body still runs and only the rider position it hands back is refused |
| the swim tick | `0x44D321` | one call redirected, **only** when `SinkingWater=1`; it asks how high the water stands over the feet |
| `bapmap_probeWall` | `0x40C1AE` | detoured over a 6-byte prologue, **only** when `SolidRailing=1`; asked a second time beside one face, and shared with the developer menu's no-clip |
| `move_snapToGround` | `0x42ADB4` | detoured over a 6-byte prologue, **only** when `CrusherCarry=1`; the snap is declined for a character standing on a crusher the carry already refused, and only while the floor is below the feet |

The contacted body comes from a global read out of the matched operand at `+0x07`, never written
down, and is refused if it does not land inside the image. Fields read, all confirmed by the
diagnostics character census first: `body+0xA0` the owner, `character+0x98` the movement mode,
`character+0xDC` the velocity.

## Four earlier attempts, and why they failed

Recorded because each looked right from the disassembly, each cost a play session, and the next
person reading this will be tempted by at least one of them again.

| attempt | how it died |
|---|---|
| gravity settling her onto a wrongly chosen floor | the steps were exactly one sixteenth every time and never accelerated, and paused for seconds while the player stood beside her. Gravity does none of that |
| a refused move never clearing her downward velocity, so it accumulated | her velocity reads zero while she stands still and spikes only on the steps she moves, so it is an impulse, not something retained |
| the swept collision test raising its ray origin by a step-over allowance, hiding a small descent | **built, shipped to a test install, and changed nothing.** The instrument added to find out why turned up the real cause |
| clearing the velocity of every collision exempt character | **built, shipped, and it froze the ships, the birds and the droids on flying platforms.** Exempt means the engine will not test it, not that it never moves |

The third is the one that taught the method. The census put in to explain the failure reported: in
four thousand sweeps, six were descending, all six were the **player** landing, and not one carried
the allowance the character move test passes. Her move never reaches that function at all.

The fourth is the one that taught the caution: a repair can pass every test, be accepted in play,
and still be wrong about a population nobody thought to look at.

The lesson that ended it: counting what a hook actually sees beats reasoning about what it should
see.

## A mover id only means something inside its own level

The set of movers found to be creeping lets the ground snap recognise the one the rider carry
refused, since the snap is handed no rate of its own to measure. It was keyed on the mover id
alone, and nothing tells this DLL when a level opens, so an entry outlived the level that created
it: a later level whose mover happened to carry the same number was taken for the one already being
refused and had its ground snap declined for the rest of the session.

An entry is now the id together with the mover it was seen on. The same number on a different mover
takes the old entry over instead of sitting beside it, because that can only mean a level has
opened since and the old one cannot come back. That also stops a long session filling the table with
movers from levels that have closed.

The no-eviction rule is unchanged: a full table still refuses a new mover and drops none,
because dropping one would let a mover already being refused start carrying again halfway through
its run.

## Testing status

`SinkingWater` was worked out from the engine's code. The rule is unit tested in
`legacy/unittests/water_depth.c`. No log of a play test shows it putting a swimmer down yet.

`SolidRailing` was worked out from the level's data and the engine's code. Which face it takes is
unit tested in `legacy/unittests/solid_railing_rule.c`. No log of a play test shows it stopping anybody yet.

**Accepted in the game, on both counts.** Bumped and jumped on in the level where the fault was
reported: the character held her position for the whole run and no character in the level changed
height at all, against a measured `0.875` unit descent in fourteen steps before the fix. In the same
session the ships, birds and droids on flying platforms all moved normally, which is the check the
previous attempt failed.

The contact impulse is still visible in the census at the moment it is applied, so the push still
happens and goes nowhere. That is the intended behaviour; the impulse is not suppressed.

The checks cover the decision, using the modes read out of the live level.
**The test for the regression comes before the test for the bug**, because that is the failure that
actually reached a player: a character whose velocity is unchanged either side of the handler is
left alone whatever its mode.

**Accepted in game**, in the v0.4.1 build, which was played through by hand. The risk this design
still carries is a contact that is supposed to move something the engine does not test, and no
single playthrough covers every one of those. If something that used to be knocked about by
walking into it now refuses to budge, that is this fix overreaching and worth reporting.
