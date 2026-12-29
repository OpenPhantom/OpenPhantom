# enhanced_input

**Produces:** `enhanced_input.dll` -> `mods\`

Mouse look and strafing: the tank controls become shooter controls. Off by default.

Two mutually exclusive control modes live here. **Mouse look** turns the body and the camera
follows it, as the engine always did. **Free look** (`FreeLook=1`, also off by default) turns the
camera instead and turns the body toward wherever the player asks to travel, horizontally only;
the pitch is not touched by a single byte.

Which of the two is live is a **setting, not a launch-time choice**: both are switchable from the
game's own controls screen while it runs, alongside sideways walking.

## Supported executables

Retail `WMAIN.EXE` (EN/DE) and the Fix Pack build. The phase-table pattern is an unusually rare
encoding, `FF 14 8D`, `call dword ptr [ecx*4+disp32]`, with exactly one hit in all eight shipped
images, including `obiold` and `netobi`, whose VAs differ by more than `0x1E000`.

## Configuration: `[enhanced_input]`

| Key | Default | Range | Meaning |
|---|---|---|---|
| `MouseLook` | `0` | | the master switch |
| `MouseDegreesPerCount` | `0.030` | 0.001-1.0 | degrees of view turn per **mouse count**; also settable from the controls screen, where the slider reads **1-100** in steps of one thousandth |
| `MouseAccumulate` | `1` | | bank the axis once per rendered frame instead of reading it once per substep. `0` restores the old behaviour for an A/B comparison |
| `MouseRawInput` | `1` | | read the device directly instead of through the engine's DirectInput axis. The engine's reader answers a sum, so nothing downstream can tell three device reports in a step from four; this one counts them. Falls back to the engine's reader, and says so in the log, if the registration fails |
| `MenuCursorRawInput` | `1` | | move the menu pointer from the device as well. The engine moves it in whole screen pixels against a hard-coded centre, which loses everything under one pixel and loses travel at a screen edge |
| `NewMouseInput` | `0` | | advance the **drawn** view angle once per rendered frame and hand the simulation the total afterwards. Needs `MouseAccumulate=1` and `MouseLookRigidCamera=1`; it refuses with a named reason in the log if either is off |
| `NewMouseInputDump` | `0` | 0-400 | measurement: that many rendered frames of the drawn turn, one line each, once per session |
| `MouseLookRigidCamera` | `1` | | force the camera's plain yaw arm. The engine's other arm eases toward its target and reads back the yaw it drew last frame, which would compound a per-frame correction instead of recomputing it |
| `CameraJumpWatchDeg` | `0` | 0-180 | measurement: log a line whenever the drawn camera yaw moves more than this in one frame. `0` is off |
| `KeyTurnRate` | `120` | 15-720 | degrees per second for the turn keys. The engine's own value is 120 and it is clamped there internally, so raising this also lifts that clamp |
| `TurnFasterRunning` | `0` | | `1` turns `RunTurnScale` times as fast with the turn keys while Run is held. For the turn keys only, so with `Strafe=1`, where they walk sideways, and with `MouseLook=0` it changes nothing. Also in the developer menu, and read again about once a second |
| `RunTurnScale` | `1.75` | 1-3 | how many times `KeyTurnRate` that is. Read once at startup |
| `MouseSpikeLimitDegPerSec` | `3000` | 360-20000 | degrees per second. At **delivery** a step past it is held back and paid out on the next frame, not deleted; at the **door** a single frame's sample past it is cut to it before it is banked at all. A guard against a broken device, not against your hand |
| `MouseLog` | `0` | | one line per sample the door bolt had to cut. A healthy session cuts nothing and logs nothing |
| `MouseSmoothMaxMs` | `0` | 0-400 | the ceiling on how much delay the delivery filter may spend. The filter measures the device's own report interval and sizes itself from that, so this bounds it rather than setting it. `0` is a written decision and is obeyed: no smoothing. An absent key leaves the choice to the control mode |
| `Strafe` | `0` | | requires `MouseLook=1`; also settable from the developer menu, and from the controls screen when `MenuWidgets=1` |
| `MenuWidgets` | `0` | | put this project's three widgets on the game's own controls screen: the two check boxes and the mouse sensitivity slider. Ships off so that screen looks as it did in 1999. Nothing is lost by it: all three are keys here and the developer menu has a row for each, sensitivity included. Read once at startup, so it takes effect on the next launch |
| `StrafeInvert` | `0` | | |
| `StrafeTurnsBody` | `1` | | turn the model to face the way it travels |
| `AirControl` | `0` | | turn the body toward the stick while off the ground, so a jump can be aimed after it has left. Needs `FreeLook=1`; see **Steering a jump** |
| `AirControlSettleMs` | `400` | 0-3000 | how long 90 % of the gap takes to close in the air |
| `AirControlRate` | `180` | 15-1000 | degrees per second, the ceiling on turning in the air |
| `PadStick` | `1` | | read the left stick from XInput as a direction and a magnitude instead of through the engine's own joystick path. See **The left stick** below for what that path does to a pad |
| `PadControllerIndex` | `0` | 0-3 | which XInput slot |
| `PadDeadzone` | `0.24` | 0-0.9 | radial, so the boundary is a circle and feels the same in every direction |
| `PadRunThreshold` | `0.70` | 0-1 | how far the stick goes before a walk becomes a run |
| `PadRunHysteresis` | `0.05` | 0-0.25 | half the width of the band around it, so the gait cannot chatter |
| `PadEngineRightStick` | `0` | | let the GAME go on reading the right stick's vertical for itself. Off, because the shipped bindings put that axis on walking; see **The right stick walked the player** |
| `OriginalMovementKey` | `67` | 0-255 | held, the game's own movement is back. A Windows virtual key code, C by default; `0` is no key. See **Holding the original movement** |
| `OriginalMovementButton` | `LB` | | the same on the pad: the name of an XInput button, two of them for a chord, or `none`. Needs `PadStick=1` |
| `CameraFollow` | `0` | | the passive camera. With `FreeLook=1` it drifts the camera back behind the body; with `FreeLook=0` it leans the camera a share of the sideways walk's travel angle instead |
| `CameraFollowSettleMs` | `600` | 0-3000 | how long 90 % of the gap takes to close |
| `CameraFollowRate` | `120` | 15-1000 | degrees per second, the hard ceiling on the swing |
| `CameraFollowHoldMs` | `250` | 0-5000 | the pause after the player stops turning the camera before the drift starts |
| `CameraFollowStrength` | `0.35` | 0-1 | `FreeLook=0` only: the share of the travel angle the camera leans |
| `CameraFollowMaxDeg` | `25` | 0-90 | `FreeLook=0` only: the ceiling on that lean |
| `StrafeSettleMs` | `250` | 0-1000 | how long the travel angle takes to close 90 % of a change. `0` = no damping, the old instant step |
| `StrafeTurnRate` | `240` | 30-2000 | degrees per second, the damper's hard rate cap |
| `SteerLean` | `1` | | the upper body leans into a turn again: chest and head are re-twisted after the original from the **engine's own** turn value. Mouse look only for now, under free look that value is the mouse, and there the mouse is the camera |
| `SteerLeanFromHand` | `1` | | that lean follows **your hand** and not the engine's turn cell. Under a mouse that cell is not a rate: its only way down is a store of zero, taken on any step whose frame carried no report from the device, so the twist collapses to centre and climbs back many times a second. A held turn key is untouched and keeps the engine's own climb. Needs `SteerLean=1` and `MouseLook=1` |
| `RestoreTurnRate` | `1` | | stop zeroing the engine's turn cell, so the speed penalty on turning is the engine's again. Nothing is written into it, the double integration is subtracted in phase 7. It does not reach the follow camera, which overwrites that cell with its own number before it looks at it |
| `FreeLookAimKeepsMovement` | `!Strafe` | | **defaults from `Strafe`**: off when the sideways walk is on, on when it is off. With the sideways walk on the body already faces where it travels and the movement keys point it, so squaring it up to the camera while you shoot takes the aiming away from the control you are already using, and the camera follow stands off at the same time. Set it explicitly to override the pairing. Read once at startup |
| `FreeLookAimTwistMax` | `90` | 0-180 | degrees the weapon may be pointed off the body while firing. `FreeLookAimStrafeSwing` is spent inside this, not on top of it |
| `FreeLookAimStrafeSwing` | `45` | 0-180 | degrees of aim a full sideways key adds while firing. The mouse stays the aiming device and this rides on top of the body already being squared up to it, so a target can be led sideways without moving the camera. Spent inside `FreeLookAimTwistMax` rather than on top of it, so raising this alone cannot point the weapon further off the body than that allows. `0` switches it off |
| `SteerLog` | `0` | 0-4000 | measurement: that many substep lines in which the player is steering, then it stops |
| `SteerLeanTestDegrees` | `0` | +/-90 | measurement: force a fixed twist on chest and head, ignoring the turn. Answers whether a node rotation reaches the screen at all |
| `FreeLook` | `0` | | **the second control mode.** The mouse turns the camera and no longer turns the body. Requires `MouseLook=1`; mutually exclusive with the mouse-to-body path; also settable from the developer menu, and from the controls screen when `MenuWidgets=1` |
| `FreeLookBodyTurnMs` | `150` | 0-1000 | how long the body takes to close 90 % of a turn toward its travel. `0` = snap |
| `FreeLookBodyTurnMaxDegPerSec` | `540` | 60-2000 | the body turn's hard rate cap, deliberately above the engine's own 120 degrees per second clamp |
| `FreeLookAimSnap` | `!Strafe` | | **defaults from `Strafe`**: off when the sideways walk is on, on when it is off. With the sideways walk on the body already faces where it travels and the movement keys point it, so squaring it up to the camera while you shoot takes the aiming away from the control you are already using, and the camera follow stands off at the same time. Set it explicitly to override the pairing. Read once at startup |
| `FreeLookRegionRecoverDeg` | `25` | 0-180 | how much of the engine's own recentre is undone when an **authored camera region** hands the camera back. `0` switches the recovery off. A **scripted** camera never recovers |
| `FreeLookLog` | `0` | | one line in the log per **change** of free look's arming gate, never one per frame. Off unless you are chasing a camera that turns on its own |

### `MouseMaxTurnRate` was renamed, because it was the defect

The old key was a **speed limit** wearing a spike guard's name, and it produced the two complaints
"the aim sometimes snaps too hard" and "the camera shivers" as one defect:

* its allowance was `rate times the duration of the single frame it was applied in`, and **whatever
  it cut was deleted**. A mouse reports on its own clock, so the counts arriving in a frame do not
  scale with that frame's length, and frame times swing by a factor of **4.6** on real hardware
  (measured: 5.5 / 11.3 / 25.1 ms over one 60-frame window). Identical hand movement was therefore
  clipped on a short frame and passed on a long one. That is frame-time jitter cut straight into
  the aim, and it is worst under `FreeLook=1`, which drains once per rendered frame;
* and `720` was justified against the engine's own `120 degrees per second` **keyboard** turn
  ceiling. A 180 degrees flick of the wrist is 1200-1800 degrees per second, so the threshold sat in
  the middle of ordinary aiming: at the shipped sensitivity roughly half of every fast flick was
  thrown away.

`MouseSpikeLimitDegPerSec` holds motion back instead of deleting it, what it does not deliver this
frame is delivered on the next, so the total turn is always `degrees per count times the counts your
hand produced`. An old `MouseMaxTurnRate` left in the file is ignored and reported once, because a
tuned `720` would have carried the defect forward invisibly.

### ...and the same limit has to sit at the door, which the first version of that repair missed

Holding motion back instead of deleting it is right for **input** and wrong for a **fault**, and the
old limiter had been deleting both. The only bound on a single sample was
`MAX_PLAUSIBLE_AXIS_SAMPLE`, a million axis units, which at the shipped sensitivity is a **hundred
thousand degrees in one frame**. Once clipped motion started being paid out instead of dropped, one
bad sample from the device or its driver became a **guaranteed full turn, delivered in about a tenth
of a second**. That was the "press a direction key, move the mouse, and the view suddenly whips
right round" report, and it affected **both** control modes; free look merely shows it first,
because it drains every rendered frame while the mouse-to-body path drains once per substep.

A single frame's sample past the limit is now **cut to it before it is banked**, so the reservoir
only ever holds motion a person really made. It is cut, not dropped, because at the top of the
sensitivity band a genuine flick can reach that rate, and losing one whole is worse than shortening
it. Every cut is named in the log: once as a warning, and with `MouseLog=1` one line each.

### `MouseSensitivity` was renamed, and the old value must not be reused

`MouseSensitivity` is **no longer read**. It is replaced by `MouseDegreesPerCount`, and the key was
renamed, not reinterpreted, because its meaning changed twice over:

* its unit was the engine's axis unit, which is `0.3` device counts, so `1.00` meant **0.3 degrees
  per count**, a full turn in 1.5 inches of desk at 800 DPI;
* and it was tuned against a path that discarded most of the motion. With `MouseAccumulate=1`
  nothing is discarded, which makes the same number roughly 4.5 times hotter at 144 fps.

An old key left in the ini is detected and reported once in the log, with the equivalent value in
the new unit (`old times 0.3`) and the value actually in force. The new default `0.030` is 12000
counts per full turn, 15 inches at 800 DPI; the band a shooter is usually tuned in, 10-20 inches, is
`0.045` down to `0.0225`.

`StrafeSpeed` is gone as well. Sideways movement is the engine's own walk or run, so its speed is
the gait the player is in and there is nothing left for a key to set. A stale key in an existing ini
is harmless and is reported once in the log.

## Engine locations

The player half is a **pure data patch**: two pointers in `.data`, no byte in the camera path, the
integrator or the collision code. Around it sit the detours listed below, every one of them placed
by `common/detour.c` and chained, and the menu half adds one repointed `push` operand.

| Site | Retail VA | What |
|---|---|---|
| `Plr_RunPhases`' phase table | `0x4482E0 + 0x06` | the table address is read from the operand |
| phase 2 (`Plr_Steer`) | table[2] | replaced by our thunk |
| phase 7 (`Plr_Integrate`) | table[7] | replaced by our thunk |
| the relative axis reader | `0x449F94 + 0x09` | resolved, not patched |
| the absolute axis reader | `0x44A089 + 0x08` | resolved, not patched |
| `pPlayer` | `0x449F94 - 4` | read from the operand, opcode checked first |
| the mode descriptor table | `0x4479D2 + 48` | read from `player_save`'s own operand |
| `Plr_StartFire` | `0x44B788` | **detoured** (chained), 8-byte prologue, **optional**. The one function every weapon's attack passes through; six of the thirteen shipped weapon slots never call `Plr_AutoAim`, so without this the aim snap never armed for them |
| the fire action handler | `0x44BA3A` | **detoured** (chained), 6-byte prologue, **optional**. It spawns the bolt as `heading + [pPlr+0x178]` from a heading read LIVE at that instant, substeps after `Plr_AutoAim` ran. A heading swapped across `Plr_AutoAim` therefore aims the search cone only |
| `bapobj_setNodeYaw` | `0x41481B` | resolved and **called**, not patched. An ABSOLUTE store, so the steering lean can re-issue the two writes the original already made |
| `bapobj_drawAll` | `0x411028` | **detoured** (chained), 9-byte prologue, **optional**. Entered once per rendered frame before any pose is composed, so the strafe body angle interpolated here lands in the same frame; the interpolation weight and its two gate cells are read from the operands at `+0x3C`, `+0x48` and `+0x51` |
| the pose clock inside `rdThing_Draw` | `0x410019` | resolved, not patched. The substep counter is read from the operand at `+0x02`, and the two bytes at `+0x15` are read live to tell whether `framerate_fix` has removed the pose throttle. Without this the draw hook above is not placed |
| `control_isHeld` | `0x4653CE` | **detoured** (chained), 6-byte prologue, only under `PadStick=1`. Answers "held" for Run when the left stick is pushed past the run threshold, and only ever turns a no into a yes |
| `input_setMode` | `0x4658C1` | resolved, not patched, only under `PadStick=1`; the input mode cell is read from the operand so the stick moves the player in gameplay only |
| `stdControl_readAxis` | `0x48D38D` | **detoured** (chained), 6-byte prologue, unless `PadEngineRightStick=1`. The right stick's vertical axis reads neutral, so the engine's own pad path cannot walk the player with it |
| `stdControl_readButton` | `0x48D5DF` | **detoured** (chained), 10-byte prologue, **optional**. Answers "up" for the key and the button of the original movement hold while free look or strafe is on |
| `render_frameEnd` | `0x46C139` | **detoured** (chained), for the mouse bank, the live check box, the once-a-second switch poll and the original movement hold |
| `g_frameDelta` | `0x46C139 + 0x0A` | read from the operand |
| the menu idle callback | `0x460A54` | **detoured** (chained), 6-byte prologue, under `MenuCursorRawInput=1`; the menu pointer is moved from raw input instead of being warped to the centre |
| `options_controls` | `0x442A98` | **detoured**; its `push imm32` at `+23` is repointed at our widget copy |
| `swmenu_getString` | `0x45EB7B` | **detoured**, to answer one invented string id |

Free look adds nine sites of its own, six of them inside the camera update and three in the
player's attack path (`Plr_AutoAim` below, `Plr_StartFire` and the fire action handler above), all
resolved by address-free masked patterns. Five cells appear in two patterns each and are
cross-checked against each other before they are believed; the yaw offset appears in **three**
independent ones. **They are resolved and detoured whenever `MouseLook=1`, whether `FreeLook`
reads `0` or `1`**, so the control mode is a live setting. While it is off the hooks write nothing
at all.

| Site | Retail VA | What |
|---|---|---|
| `updateCam` | `0x418544` | **detoured** (chained), 9-byte prologue, the write site |
| `gOver`, `reset`, `frames`, `substepAlpha` | `0x418544 + 0x11 / 0x18 / 0x1E / 0x40` | read from the operands of the function's own debug statement |
| the two-deep heading history | `0x4185E5 + 0x02 / 0x08` | read from the operands, the second cell twice |
| the yaw offset, the recentre rate, the region yaw | `0x418C81 + 0x09 / 0x0F / 0x02` | read from the three arguments of the recentre lerp; the offset again at `+0x1E` |
| the camera object | `0x418EDD + 0x01` | read from the operand; its `+0x38` yaw is the field the offset moves |
| the current camera region | `0x418FC5 + 0x02` | read from the operand, twice, **optional** |
| the yaw arm-select cell | `0x4186B6 + 0x0B` and `+0x2D` | read from two operands that must agree, **optional**, and the install log names which branch was taken |
| `Plr_AutoAim` | `0x44B804` | **detoured** (chained), 6-byte prologue, **optional** |

The camera update's pattern is anchored on the engine's own debug statement, which prints the
function's name and four of its globals in one line, a cheaper instrument than any call graph, in a
module the code map admits it has barely read. The `frames` cell appears twice inside that one
pattern (pushed, then zeroed) and the two operands must agree. That turns "seventy-one bytes
lined up" into "this is the function we want" without embedding a single address.

`Plr_AutoAim`'s pattern carries its own two constants, `FLT_MAX` and the **16.0-degree** cone half
angle, and both of its `pPlayer` operands must equal the cell the steering already resolved out of
`Plr_Steer`. It takes exactly one `int32_t` argument, which it compares against 2 inside its body
and whose four bytes its single caller cleans; a thunk declared to take none would let the original
read its own caller's frame.

Free look and `framerate_fix` cannot collide on the recentre rate. `framerate_fix` rewrites the
`mov dword ptr [rate], imm32` **immediates** at the tail of the same function; free look writes the
**cell**. The 34-byte window free look anchors on is disjoint from all four sites `framerate_fix`
patches, and the current-region pattern ends where `framerate_fix`'s lag immediates begin,
so neither DLL's pattern can be broken by the other having loaded first.

`bapobj_setNodeYaw`'s pattern runs the full 63 bytes of the function, and that length is not
thoroughness. `bapobj_setNodePitch` at `0x414789` is byte-identical except for its `jae`
displacement and its final store, `89 14 08`, component 0, against `89 54 08 04`, component 1. A
pattern that stopped before the store would match both and could resolve to the wrong one.

The tables' **shape** is cross-checked, not their addresses: 13 phase pointers that all land
in the image followed by the terminator `1`; 14 mode descriptors followed by `NULL`; and on the
controls screen the authored ids 2, 3 and a CANCEL 4.

## Why it costs no mode tests of our own

Five of the fourteen player modes skip these phases already, because their descriptors say so:
hanging, shimmy, auto-vault, death and turret. Swimming has its own phase-2 pointer in its
descriptor. Only Sidle and FixedJump are excluded by hand, because they build their displacement
from a launch velocity, not from the run speed.

The camera does not appear here at all: in the follow state the camera direction **is** the player
direction, so turning `heading` has already turned the camera, with the authored damping and all
176 authored camera regions intact. Auto-aim and the melee sweep hang off the same number.

## The mouse: read from the device, banked per frame, drawn per frame

### Raw packets are dropped while the game is not in front

`MouseRawInput` registers `RIDEV_INPUTSINK`, and it has to: the reader owns a message-only window
that can never be activated, so a foreground-only registration on that window would deliver
nothing. That flag is also what kept the packets arriving after the player alt-tabbed away, so the
view went on turning inside a game nobody was looking at. The retail engine does not do that. It
opens its DirectInput devices `FOREGROUND`, Windows unacquires them when the window goes to the
background, and it reads nothing until focus returns.

So a packet is now dropped, at the point it arrives, unless a window of this process owns the
foreground. Dropping at the source, before either reader, means nothing accumulates, so
there is no saved-up movement waiting to be applied in one jump when focus comes back, and both
the view turn and the menu cursor are covered by one test. The absolute-position origin is
forgotten on the way out, because an absolute packet is a position and the difference between the
last background one and the first foreground one would be exactly the jump this avoids.

There is no setting for it. Turning the view while the application is in the background is not a
behaviour the engine ever had, so restoring it is a fix, not a preference.

The answer is cached for a few milliseconds, so a 1000 Hz mouse costs a handful of window calls a
second instead of two thousand. The cost of that cache is that the change of foreground is acted
on up to one poll interval late, which is under half a frame at 60 fps.


`game_frame` runs the substeps **first** and polls the devices afterwards, and the substep driver is
a fixed-step accumulator. So a substep only ever reads the previous frame's sample, and every frame
that runs no substep is a sample nobody reads, at 144 fps about four fifths of the hand's movement
was being polled and overwritten unread, and the surviving fifth was modulated by where the frame
boundaries fell.

The axis is therefore banked in a `render_frameEnd` callback and consumed **whole and zeroed** in
phase 2. With `MouseRawInput` the sample comes from the device and not from the engine's axis,
so the count of reports in a frame becomes knowable; and with `NewMouseInput` the
drawn angle is advanced once per rendered frame and the simulation is handed the total one step
later, so the camera turns by what the hand did on that frame instead of by a fifth of what it did
over the last step. The body still owns the heading and receives every degree. The total turn over
any interval becomes "degrees per count times the counts the hand actually produced", independent of
frame rate and of how many substeps fell where. It costs no latency: the substeps already consumed
the previous frame's input, and they still do; nothing is delayed that was not already delayed.

**The one arithmetic hazard, stated correctly.** A heading step of exactly 180 degrees is ambiguous
and anything past it turns the short way round. There is exactly **one** route to it and it is the
repeat: a frame long enough to owe two substeps runs them back to back with no poll in between, both
read the same sample, and two capped steps add up. Consume-and-zero means at most one substep per
frame receives a non-zero step, so the 90 degrees cap alone bounds it. What the clamp does at its
own limit is *saturation*, not reversal, a 179 degrees step used to be a 179 degrees turn the
correct way, which reads as a defect but does not change sign.

**Pause, cutscene and loading screens.** While the game is paused the engine skips the poll
entirely, so the axis reader keeps answering the same non-zero number for as long as the pause
lasts; a naive accumulator would integrate it once per frame and dump the total on resume. The bank
therefore goes **dormant** after 0.125 s with nobody consuming; it empties itself and stops
collecting, and the next consume re-arms it. That costs exactly one substep of input at the resume
and covers the cutscene case (polled, never consumed) with the same rule.

## Walking sideways

The DLL does not move the player sideways. It tells the engine the player is **walking**, the
forward bit of `moveInput` and the `moveDrive` the engine itself computes for a fully deflected
axis, and then turns the direction that walk comes out in. The walk and run clips, the footsteps,
the speed caps and their ramp, the acceleration, the turn penalty and the collision all follow,
because all of it is the engine walking, not this DLL shoving.

That replaced a `carryDelta` sidestep, and the reason is one line in the clip selector: holding only
a sideways key left `moveInput` and `curSpeed` at zero, so `Plr_StandClipSelect` picked an **idle**
clip. The player slid sideways while standing still.

The direction is turned by offsetting `heading` across the phase-7 call. The
integrator takes `sincos_deg(heading)` inside its own body, so the displacement comes out rotated
while every other reader sees the value it always had; afterwards `heading` is put back with the
engine's own formula and the facing vector rebuilt. Knockback and the conveyor surcharge are added
after the heading term in world axes, so they are untouched.

The **body** is turned by `bapobj_setNodeYaw` on node 0, the model root, applied on top of the
blended animation. The euler post-multiplies the joint matrix, so it acts in the node's own local
frame and the node's translation is carried through unchanged; node 0 is a mesh-less locator within
about a millimetre of the vertical centre line in all four hero rigs, so **the character spins in
place**.

### The angle is damped

The raw angle only ever takes five values: 0, +/-45 and +/-90. Stepping straight between them moves
the model 90 degrees in one substep, 2880 degrees per second, and no amount of animation
cross-fading can hide it, because the root yaw is applied *after* the blend: the compositor builds
each joint matrix from the blended euler and only then multiplies our value in. Whatever is written
is what is drawn.

So the angle eases toward its target instead, closing 90 % of any gap in `StrafeSettleMs` and never
travelling faster than `StrafeTurnRate`. Holding it through the release is also the coast that used
to be missing: the key goes up, the forced walk bit stops being set, the engine's own decay brings
the speed down, and the travel direction swings back to the front over the same quarter second
instead of snapping.

Both numbers are derived from the **live** substep (`player + 0x74`), never from a compile-time
1/32. The simulation runs at 1/32 s, or at 1/64 s when the engine's own sixty-frames flag is set and
`framerate_fix`'s `PinSimulationRate` is off; a damper built on a constant would settle twice as
fast and cap twice as high in that configuration without saying so.

### The latch is cleared when Stand is left

The root node is a latch, whatever sits in it at pose-build time is used again on every rebuild.
The walk is driven in Stand only, so the last angle written there used to stay on the model for the
whole of a jump, a sabre swing or a swim. It is now walked back down to exactly zero, from **both**
thunks, so that modes which run phase 7 without phase 2 are covered too. The unwind only ever
touches the node while a non-zero angle of ours is still on it.

**Driven in Stand mode only.** That gate is load-bearing far beyond the animation: phase 2 also runs
while shoving a crate, and the push-block mode is left only when neither move bit is set, so a
forced forward bit would push the crate on a sideways key and lock the player in the mode. It also
keeps the forced bit out of the air.

**What it does not do; this README previously claimed the opposite.** It does not keep the forced
bit out of the sabre chain. `Plr_SelectSabreAction` is called from the phase-6 tick at two sites,
both gated `cmp [ecx+0x60], kMode_StandDesc`, the selector is **Stand-only**, so gating strafe on
Stand puts the forced bit *in front of* it. While a sideways key is held the selector reads a set
forward bit and picks the moving swing over the standing one. The parry arm reads a different bit
and is untouched.

## Horizontal free look

`FreeLook=1` switches the DLL into its **second control mode**. It is mutually exclusive with the
mouse-to-body path: the two never run together, the choice is made once at install, and the log
names which of the two is live in its first line. Getting that exclusion wrong is the one way this
feature could install, report success and do nothing at all.

**What it is.** The follow camera's yaw is one addition, `interpolatedPlayerHeading + a persistent
global`, and that global is a plain `f32` the engine wraps, saves and restores. Free look writes it
and freezes the one damper that pulls it home. There is no code patch in the camera arithmetic and
**no byte written anywhere in the pitch path**: the pitch is a different field, built by a different
lerp whose rate is pushed as an immediate and not read from the frozen cell, and the eye height
is composed by adding an **unrotated** Z. A horizontal free look provably cannot tilt the view or
raise the eye. The vertical stays where the level authors put it.

**Where the write happens, and why it is not the per-frame hook.** The camera consumes the offset
*after* a frame-end callback could write it, by which time the substeps have moved the interpolated
heading it was computed against. A value written there lands at "what we asked for, plus that
frame's heading change"; nothing while the body stands still, and up to nine degrees of swing per
frame while it turns fast. That is exactly the wobble the offset exists to remove. So the write goes
in a chained detour on the camera update's own prologue, immediately before the original runs, out
of the same three globals it is about to read. There is no residual and no prediction.

**The body.** Movement becomes camera-relative: `wanted travel = cameraYaw + atan2(-strafe,
forward)`, and the heading is damped toward it with the sideways walk's own damper. Because the body
genuinely faces the way it travels, the model-root rotation the sideways walk latches is walked home
and left there, and the vault probe, which under strafing tests a restored facing against a wall
the rotated displacement ran into, now tests the direction that actually hit the wall.

**With `Strafe=0` only forward and back are camera-relative.** The sideways component is withheld
from that angle, so the turn keys turn the player the way the shipped game turns them and do not
also walk them sideways. Both install lines have always said so and the second was not true until
2026-09-08: the turn axis was made into a sideways value unconditionally and handed on, so with the
sideways walk switched off the same key both turned the player and strafed them, exactly the
behaviour that was meant to be off.

**The back-pedal clip is retired while this is on.** The drive is always forward, so holding back is
a half turn and a forward walk toward the camera. That is a real loss of authored content, taken
deliberately: the alternative, driving backward whenever the wanted travel is more than a right
angle off the current facing, flips the body through 180 degrees at the boundary and is worse.

**What is exempt, and what "release" means.** The camera yaw is ours only while all nine of these
allow it: the feature is on, the player record is readable, the player module's state word is 1 (the
death arm is not), the mode can be told apart, the camera object is readable and in its FOLLOW
state, no script has forced a camera region, no snap countdown is running, and the region under the
player carries none of the fixed-look-at / fixed-heading / cut / world-fixed flags. Releasing means
**stop writing**: the camera update rewrites the recentre rate from its own immediate before it
returns, so the engine's damper is back on the next frame with no restore path of ours to get wrong.

**A scripted release and an authored-region release are not the same release.** They used to be
treated as one, the defect behind "in certain situations while walking the camera just rotates".

When a **script** takes the camera, a cutscene, the director, a warp, a load, the death arm, the
wanted yaw is **dropped** and the next armed frame seeds it from the live cell. Coming back from a
cutscene therefore puts the camera where the engine has just recentred it, behind the player,
instead of where the mouse left it a minute ago.

When an **authored camera region** on the floor takes it, the player walks in and out again within a
second or two, and all the while the engine's recentre is eating his aim at four per cent of the
remaining gap per rendered frame. Dropping the yaw there hands back a camera pointing wherever that
eating happened to stop, a function of how many frames he spent on those floor polygons and of
nothing else. Every shipped level carries **between one and eight** non-follow regions (`GUNGA`,
`MAUL`, `RACE` have eight; `FEDSHIP` seven), selected per floor polygon from the high nibble of a
byte on the surface record, so this is the ordinary case, not the exotic one. A region
therefore **remembers** the wanted yaw across its hold and gives it back when it lets go, but only
while the engine has turned the camera less than `FreeLookRegionRecoverDeg`. Past that the swing is
a genuine re-aim, not a few stolen degrees, and undoing it would be a jump of its own.

The ordering inside the gate keeps the two apart, and it is load-bearing: a forced region
drives the camera object into exactly the state an authored one does, so the scripted tests run
first. Both orderings are asserted in the unit tests.

**The save game, decided, not emergent.** The yaw offset is part of the save block, so a save
taken under free look carries a rotated one. A load sets the camera's snap countdown; the exemption
releases while it runs; the engine's own snap overwrites the restored offset with the region's
authored yaw before free look writes again. **A save taken under free look restores with the camera
behind the player.** Free look adds nothing to the save block and reads nothing from it.

### The pitch and the eye height cannot move, and the log shows it

Both were re-verified against the retail image for this change, not inherited:

* the eye height is `bv+0x2C = bv+0x1C + bv+0x0C`. The camera offset's X and Y are rotated by the
  camera's own euler, its **Z is forced to zero before that rotation** (`0x41821B`), and the rotated
  Z is then **discarded**, the unrotated `bv+0x0C` is added instead (`0x41825A`/`0x41825D`/
  `0x418263`). The yaw is not on the height path at all. The world-fixed arm at `0x418268` adds all
  three components unrotated and has no yaw on it either;
* the pitch `bv+0x34` is written from a lerp whose rate is a **pushed immediate** (`0x41868A`), not
  the recentre-rate cell this feature freezes;
* the two cells free look writes are `[0x5BB534]` (the yaw offset) and `[0x8A0100]` (the yaw
  recentre rate). Whole-image four-byte sweeps for them return **27** and **5** hits, every one of
  them inside the camera update or the module's save and restore, and none on the height path;
* the camera **position** damper is a different cell, `gPosLag [0x8A0104]`, six hits, read three
  times, once per component, including the Z at `0x418E82`. Freezing the yaw rate writes four bytes
  at `0x8A0100` and cannot reach it. What blends the region's authored eye offset in is that cell
  and the region's own record, neither of which this DLL writes;
* the authored height itself is `region+0x18`, copied to `[0x8A0118]` at `0x418836` (or
  `region+0x1C` when the detail switch `[0x4AC538] < 2`). It is asset data.

So the only way free look can change what is under the camera is by changing **where the player
walks**. Every transition line in the log therefore carries the live pitch and eye height: when
those two move, the region named on the same line moved them.

**Aiming.** The auto-aim searches a 16 degrees cone about the player's heading, which under free
look is where the feet point. The cone is carried across `Plr_AutoAim` by a chained detour that
swaps the heading for the camera yaw and restores it afterwards, the heading is read twice inside
and both reads are covered.

The **aim snap** is the other half: for 0.35 s the body is driven to the camera yaw, so the shot
yaw and the force-push direction follow the camera as well. It is armed from `Plr_StartFire` rather
than from the auto-aim, and that distinction was the reported bug.
The engine calls the auto-aim only when `g_weaponCfg[slot].autoAimMode` is non-zero, which is true
of seven of the thirteen shipped slots, so arming there left the other six turning the body toward
their travel while the shot was still built against the camera. `Plr_StartFire` is the moment every
weapon has in common, because the clip and the action handler below that call are unconditional.

**The snap is not always on.** It and `FreeLookAimKeepsMovement` default from `Strafe`: off when the
sideways walk is on, because the body then already faces where it travels and the movement keys
point it, so squaring it up to the camera takes the aiming away from the control the player is
already using. On when the sideways walk is off, where the body would otherwise face wherever it
walks and there is no other way to aim. An explicit key overrides the pairing either way.

While the snap is running, a sideways key swings the aim by up to `FreeLookAimStrafeSwing` degrees,
spent inside `FreeLookAimTwistMax` and not on top of it, so a target can be led sideways without
moving the camera.

## The three settings on the controls screen

`Strafe`, `FreeLook` and the mouse sensitivity can all be set from the game's own **controls**
screen. There is no gameplay screen, a census of all 22 `swmenu_build` call sites finds exactly
four options screens, and all three are control-scheme settings.

| widget | id | string id | rect | drives |
|---|---|---|---|---|
| mouse speed slider | `0x72` | | `330, 96, 255, 50` | `[enhanced_input] MouseDegreesPerCount` |
| its caption | `0x73` | | `330, 148, 255, 40` | shows the setting multiplied by 1000, so `0.030` is `30` |
| sideways walking | `0x70` | `0x7655` | `330, 192, 255, 50` | `[enhanced_input] Strafe` |
| free look | `0x71` | `0x7656` | `330, 246, 255, 50` | `[enhanced_input] FreeLook` |

The authored widget ids on that screen are 50, 0, 1, 2, 3, 4, 5 and 6, so all four are free, and
the patcher is asked again at run time; that list is not trusted on its own.

**There is no plate, and that was the correction.** Three versions of this group were built on the
belief that a widget's rectangle crops or scales its bitmap. It does not: the blit every widget in
this toolkit ends in takes canvas, bitmap, x and y, with no width and no height, and clips only
against a hard-coded 640x480. The plate the last of them drew was `volume.bmp`, the audio screen's
full-screen background, asked for as a 286x232 window onto the panel that screen carries on its
right. Since the rectangle does nothing, what was actually drawn was the whole bitmap from x = 350,
its left 290 columns, the audio screen's own furniture over this screen's title and buttons, with
the panel it was reaching for clipped off the right edge entirely. `popup.bmp`, this screen's own
300x200 message plate, was tried instead; it fits the empty region, but its usable dark recess is
only 267x91, so the second check box lands on a light metal bar and its white caption is
unreadable. Both were settled by rendering over the real extracted background and looking, not by
arithmetic on rectangles.

The group is drawn with no plate at all, acceptable on this screen for a reason specific to it:
what lies behind the empty region is not the live 3-D scene. `controls.bmp` is 73 % transparent,
opaque only over columns 1..280 and 382..616, and what shows through is `splashol.bmp`, the brown
machinery backdrop, static, dark and low-contrast enough that white captions read cleanly on it.

**Where the space is.** The authored rectangles are the title at `382,19,235,67`, the two buttons
at `7,175,199,53` and `7,277,199,53`, BACK at `484,400,106,67`, and a hidden pair at
`170,140,300,200` (PIC 5 and TEXT 6, both `visible = 0`). `controls.bmp` is opaque over rows
19..85, 116..374 and 399..465 within its two column bands, so the one genuinely empty region,
verified transparent over the whole rectangle, is x 281..639, y 86..398. The group is a single
column at x = 330 inside it: the slider, its caption, then the two boxes. The only thing it
overlaps is the hidden pair, which is the screen's own message plate; the two buttons here open
sub-screens and never raise it, and if some build does raise it, it draws over these widgets
for as long as it is up and nothing is damaged.

**What each widget occupies is not what its rectangle says**, and the earlier compile-time
checks were worthless for that reason. A slider is exactly `slgauge.bmp`, 250x50, from its own x and
y, rewritten from that bitmap on every screen open, so the width in the table is a declaration of
intent. A check box is a 34x34 square at its x and y plus a caption at x + 38 that is always 200
wide, so its right edge is x + 238 and only the square is clickable. A text widget uses its
rectangle as given. The `_Static_assert`s in `input_menu.c` reason only about those drawn
footprints: the slider and the boxes must stay inside the empty region, the rows must not overlap
each other, and the last box must not reach BACK's row at y = 400.

**The slider is only possible because the two screens share a bitmap table.** A slider names its
track and knob as indices into the screen's own bitmap-name table, and the controls screen ships
none of its own, but it is built with `pBmpNames = 0x004AEE10`, the same table the video screen
uses, whose entries 2 and 3 are `slgauge.bmp` and `slslide.bmp`. That was checked before the widget
was written, because the failure mode is a control that installs, logs success and draws nothing.

**The group is a right-hand column, and the first attempt was not.** The boxes were at `7,350` and
`7,400`, which collided with no authored rectangle and still looked wrong: the screen's background
is a single full-screen bitmap whose panel plate reaches *below* the last button's rectangle, so the
first box sat half on the plate. No rectangle in the table says so; the empty region above was
measured from the artwork to answer that.

They are **check boxes** and not selectable labels because `swchkbox_activate` ends in `or eax,-1`:
every screen loop runs `while (result < 0)`, so a check box is the one widget class that cannot
close a screen. Each state is written by the engine straight into our own array, so reading it back
needs no engine call, and each box records its own index so the two can never read each other's
setting.

`swmenu_getString` indexes the localised table with **no bounds check**. The table covers ids
0..423 (the highest id any authored widget references is 414, a fact about the widgets, not
the bound), so an invented label id would be an unchecked read, not a blank label. The
getter is therefore detoured **first**, and no widget is appended until that detour stands; it
answers either reserved id whether or not the matching box was appended, so an id this DLL has
claimed cannot reach the table by any route. The captions follow the Windows UI language, ASCII
only because the menu bitmap fonts' coverage above `0x7F` has not been read out of the assets:

| | en | de | fr | it | es |
|---|---|---|---|---|---|
| strafe | `STRAFE` | `SEITWAERTS LAUFEN` | `PAS CHASSE` | `PASSO LATERALE` | `PASO LATERAL` |
| free look | `FREE LOOK` | `FREIE KAMERA` | `CAMERA LIBRE` | `TELECAMERA LIBERA` | `CAMARA LIBRE` |

Neither German caption is the English word. *Strafe* is German for punishment; and it is `FREIE
KAMERA` and not `FREIER BLICK` because the feature turns the camera, not the gaze, the pitch
field this DLL never writes.

**Both boxes take effect at once, and neither patches a byte when it is ticked.** Each one only
flips a `bool` that its machinery already reads: the phase thunks for sideways walking, the two
camera detours for free look. That is why free look's hooks are installed whether the ini says `0`
or `1`, while it is off they write nothing at all, because the arming gate refuses on the switch
itself before it reads anything. The alternative, resolving the camera and patching its prologue at
the moment the box is ticked, would write to code from inside a menu screen's own loop.

Switching free look off is exactly the release the feature already performs whenever a cutscene
takes the camera: it stops writing, and the engine's own recentre, whose rate the camera update
rewrites from its own immediate before every return, swings the camera back behind the player.
Switching it on re-seeds the wanted yaw from the live cell, so the camera is picked up where the
engine has it and nothing jumps.

**Neither box exists when `MouseLook=0`.** That is the whole handling of "free look requires mouse
look": both settings need this DLL's two phase thunks, those are only swapped in under
`MouseLook=1`, and install returns before the menu is patched, so the screen is left as it
shipped, without switches that could not do anything. The log says so. Mouse look itself
gets no box for the reverse reason: turning it off would have to unswap two phase pointers, and the
detour machinery here deliberately cannot be uninstalled.

If the follow camera in a build is not recognised, free look cannot run at all in that session and
**its box is not added**, the strafe box still is, and one warning names what is missing. A box that
could never turn anything would mislead.

Exactly one DLL may extend any one screen: once a DLL has repointed the `push` operand at its own
buffer, that address is no longer inside the host image and a second DLL is refused. That is why the
second box is a second entry in the *same* patch, appended to the one copy taken at loader time.
`enhanced_input` owns **controls**; `variable_fov` owns **video**.

## The left stick

The engine reads a pad through WinMM into two independent scalars, control function 0 for the turn
and function 1 for forward and back. There is no sideways axis and no vector anywhere. Three things
then happen to those two numbers, and each loses information the one before it kept.

A **thirty per cent deadzone, cut per axis, with no rescale**. `stdControl_readAxis` drops any
sample inside the deadzone in the axis record, and `joystick_init_query_caps` sets that from a
fraction of 0.3. Being per axis it is square, so a diagonal push stays dead well past the point a
straight push is live. Being uncut it is a step, so the first live sample arrives at 0.30 rather
than near zero.

**Each stick axis is bound to its function twice.** `control_defaultJoyEntry` writes the descriptor
pairs `{2,1}` and `{1,2}` for X, which are the two half axes; both resolve to function 0 with the
invert flag, and `control_bindAxisShared` appends without deduplicating. `control_readAxis` then
sums the bindings, so the axis doubles.

**Every binding is clamped before the sum, and the sum is clamped again**, so the doubled value
saturates at half the stick's travel.

Composed, against the fraction of real stick travel:

| deflection | what the game reads |
|---|---|
| below 0.30 | 0 |
| 0.30 to 0.50 | jumps to 0.60, then climbs to 1.0 |
| above 0.50 | pinned at 1.0 |

The usable analogue range is a fifth of the stick, entered by a jump to sixty per cent, and past
halfway a diagonal reads as a corner whichever way it is really pointing, so the direction is gone,
not merely coarse. Read out of the retail image and then confirmed against a real install's
`obi.ini`, whose `X0JOY` and `Y0JOY` rows are the shipped defaults. A player who has rebound the pad
in the controls screen may not have the doubling, so nothing may assume it.

There was a fourth loss, and that one was ours: the sideways walk took the analogue value for the
sideways component but only the move **bit** for the forward one, so every diagonal was pulled
toward forward. A true forty five degree push came out at thirty five degrees, and at half
deflection at nineteen.

`pad_stick.c` reads the left stick from XInput instead, which is where the right stick already comes
from, and applies one radial deadzone, the shared `common/stick.c` one. It disables nothing and
unbinds nothing: phase 2 runs after the engine's own steer, so it simply writes the movement fields
again from its own vector, and a substep it has nothing to say about leaves the engine's numbers
alone. That keeps the keyboard, and a hand-bound pad, working unchanged.

That shared deadzone used to hand back a vector longer than 1 on a diagonal. It clamped the
magnitude to 1 and then divided by it to get the direction, so a stick reporting a square range
arrived at the corner as 32767,32767, divided 1,1 by 1, and came back 1.41 long. The run threshold
was safe, because that is measured with `stick_magnitude`, which clamps; the movement components
were not, so a diagonal walked faster than a straight one. The direction now comes from the true
magnitude and the speed is capped afterwards. Only a pad reporting a square range ever sent the
corner, which on this project means Steam Input.

### It needs an XInput pad, and it now says so when it has not got one

This reads the stick with `XInputGetState` alone, so it sees an Xbox pad, anything
presenting itself as one, and a Steam Deck or Steam controller through Steam Input. Under Wine,
XInput is supplied for any pad Wine recognises, with or without Steam. A DirectInput-only device is
never visible here; the game's own Controls screen still reads those.

Three states wear one symptom, and until a Steam Deck session forced the issue this file could not
tell them apart in a log:

* **No pad.** `XInputGetState` fails. Said once, and again if a pad appears and later goes.
* **A pad this cannot see.** Also a failure, and indistinguishable from the above by design: there
  is no device to fail on, so there is nothing to name. The message says both.
* **A pad that is connected and sends nothing.** The call SUCCEEDS and every field is zero.
  Measured on a Steam Deck in desktop mode: `left stick 0,0 right stick 0,0 triggers 0,0 buttons
  0000`, which is Steam holding the controls in its desktop layout where they drive mouse and
  keyboard. Launching through Steam applies a gamepad layout, so Gaming Mode works.

The third is reported on TIME and not on a reading, because a pad at rest and a pad sending
nothing produce the same first report. Nothing is claimed until the pad has been connected fifteen
seconds and every field of every report in that time has been zero. The first raw report is logged
too, stated and not interpreted, so the call itself is evidenced separately from what arrives
through it.

**The fix for all three is the same one.** Add the game to Steam as a non-Steam game and launch it
from there: Steam Input presents almost any controller as an XInput device, and on a Steam Deck in
desktop mode that is the configuration confirmed working, window modes and input together. Failing
that, use an Xbox pad, or something that emulates one such as DS4Windows.

### Walk and run

Running is a **button** in this engine, not a speed. `Plr_StandClipSelect` asks whether the Run
action is held and picks the `runFwd` clip, footstep state 2 and a speed cap of 3.5; otherwise
`walkFwd`, state 1 and a cap of 2.0. So `pad_run.c` chains `control_isHeld` and answers true for
that one action while the stick is past `PadRunThreshold`. It can only turn a no into a yes, so a
bound Run key still works and still wins.

The gait is two steps, not a slide, because the clips play at a fixed rate and nothing scales
them by how fast the body is really moving. A continuously variable pace would slide the feet along
the ground, and the harder the player pushed the worse it would look.

### Standing down when the bindings are not ours

Going around the engine's joystick path means going around everything that path was doing for us,
and one of those things matters. A conversation with a choice menu stops the player moving so the
stick can pick an answer, and the pause menu does the same. The engine does that by swapping the
whole binding set through `input_setMode`, not by testing a flag anywhere the movement code can
see: the mode cell it keeps is read nowhere else in the image. A stick read straight from XInput
is bound by nothing and sailed past it, so the menu scrolled and the player walked at once.

So `pad_stick.c` asks which binding set is live and reports nothing at all when it is not the
gameplay one. That is done in the poll and not at the one place that writes movement, because
the run button and the air steer read this stick without going through that place, and a gate each
of them has to remember is a gate one of them will not.

Only eight places in the game set the mode. Three set 4 and three set 0, all of them the dialogue;
the other two are `swmenu_open` and `swmenu_close`, which set 2 and then restore whatever was live
before. No gameplay state uses anything but 0, so "only 0 drives" is safe.

A site that does not resolve answers YES. The cost of being wrong that way is one awkward
conversation; the cost of being wrong the other way is a player who cannot move at all.

## Holding the original movement

`original_hold.c` answers players who like free look and strafe and still want the old movement for a
moment, to back away from something for one. While `OriginalMovementKey` or `OriginalMovementButton`
is held the player moves as with free look, strafe, the camera follow and the jump steering all off:
left and right turn, back walks backward, the mouse and the right stick turn the player, and the
camera sits behind. No setting changes and nothing is written.

It is one more reason to take the path the sideways walk and the pad already take in a room with an
authored camera, so there is no second copy of the original's movement. Free look and the follow let
go of the camera the way they do when they are switched off. Let go of the key and free look picks
the camera up from its live angle; the follow is told that angle, because it sets its own. A direction
held through either change goes on, as a turn or as a walk.

**The game does not see that key and that button while free look or strafe is on.** The shipped
bindings have the side step on the left bumper, and a side step with a direction held is a roll, so a
held bumper would roll the player instead of letting them turn. The game's one reader of keys and
buttons, `stdControl_readButton`, therefore answers "up" for the two. The triggers still roll
(`[controller_input] RollEnabled`). With free look and strafe both off, in menus and in conversations
the game has both back, and so does a pad XInput does not see. The two halves of a chord stay the
game's as well.

Played on Windows with the shipped key and button, and it does what was asked for.

## The passive camera

**`CameraFollow` switches `FreeLook` on with it**, and the dependency is one way: free look on its
own is what it always was. The drift aims the camera at the body's heading, and that only
follows the player because free look has already turned the body to face where it travels, so
without free look there would be nothing to follow. Switching free look off switches the passive
camera off with it, and if free look declines, so does this.

`CameraFollow=1` drifts the camera back behind the body while the player is not
turning it. Free look already turns the body to face its travel, so behind the body and behind the
direction of travel are the same place, and one damped step toward the heading reads as the camera
following the movement.

**The target is the heading and may never be the travel angle.** Under free look the stick is
measured against the camera, so a camera that chased the travel direction would be a loop with a
gain of one: hold the stick sideways, the camera turns toward where you are going, the direction the
stick means turns with it, and the player rotates for as long as they hold it. The heading closes no
loop, because nothing measures the stick against the heading.

**It steps on the render clock, not the substep clock.** The first version stepped it in phase 7 at
the simulation's fixed 32 Hz and it was visibly jittery: the camera is published every drawn frame,
so a yaw changing 32 times a second is held for two, three or four frames and then jumps. The camera
is not simulation state and is free to move per frame, and the interpolated heading it aims at is
already smoothed across the substep by the engine's own alpha.

**It waits, in real time.** A pad's look stick arrives as synthesised mouse motion with a fractional
remainder carried between polls, so it lands on some frames and not others. Asking whether this
frame carried input started and stopped the drift several times a second, which was the other half
of the jitter. `CameraFollowHoldMs` is the pause instead, and it also gives the beat a console
camera usually waits before recentring.

**Authored angles survive.** A soft recentre was considered once before and rejected, because
seventeen shipped follow regions author a real over-the-shoulder yaw and three of them a full ninety
degrees. The target is the heading plus the region's own authored yaw, which `camera_sites` already
resolves, so those are left alone.

With `FreeLook=0` the same switch runs a different mechanism in `camera_follow.c`: there the stick
is heading-relative, the body does not turn, and a camera that followed the travel angle outright
would rotate the stick out from under the player's thumb. It takes `CameraFollowStrength` of the
angle, capped at `CameraFollowMaxDeg`, so the view never turns far enough to invert the mapping. The
two can never both run.

## Steering a jump

`AirControl=1` turns the body toward the stick while the player is off the ground. Off by
default, because it changes how the game plays instead of repairing a fault, and the jump
puzzles were authored against a body that flies wherever it launched.

The engine was always willing. `Plr_UpdateJump` moves only the vertical, the horizontal is the
ordinary facing times `curSpeed`, and both the steer and the integrate phases run in Jump,
JediJump and Fall. Under plain mouse look the view turn already steers a jump. What stops it is
this feature's own Stand gate, so air control is reachable only with `FreeLook=1`.

The Stand gate is not loosened. Its two reasons are a forced move bit locking the crate shove
for good, and a backward key outside Stand being a negative speed along an unchanged facing,
not a half turn. Neither reaches a body in flight, and **nothing is forced here**: no
move bit is written and no drive renewed, so this redirects the speed the player launched with
and adds nothing to it, and a jump cannot be flown further than it would have gone.

Only the three modes that are a body in flight with the ordinary integrate under them. A
scripted jump follows an authored arc and its descriptor skips the steer phase, so it never
reaches this at all.

There is a row for it in the developer menu's **Utilities**, beside the passive camera's, which
is the only way to reach it on a handheld: it was a key alone at first, and the one control that
most needed reaching easily was the one that could not be reached at all.

`AirControlSettleMs` ships at 400 against the body's own 150 on the ground, and
`AirControlRate` at 180 against 540. The difference is the point: a jump that can be pivoted in
place is a different game, and this is meant to be a lean.

## Aiming a swing

A gun goes where the player is pointing. A lightsabre did not: the swing left along whatever
heading the body happened to hold when the button went down, and after that neither the turn keys
nor the stick could move it.

One real gap is the engine's. `Plr_HandleInput` [0x0044AF93] sends weapon slot 1 to
`Plr_SelectSabreAction` and every other slot to `Plr_StartFire` [0x0044B788], so a swing arms
neither of the two things that put a body on its aim, the fire entry and the auto-aim it calls.

The mode was not. `kMode_SabreAttackDesc` [0x4B52C8] reads `{ default, default, default, default,
Plr_SabreAttackTick, skip, skip, run-and-pin }`, so the steer phase runs throughout a swing and the
pin at index 7 hands the integrate and everything after it back to the defaults. `Plr_Integrate`
[0x0044A59E] then turns the heading from the turn cell with no test but Sidle. The shipped game
turns the body through a swing on the turn keys, and its own 360-degree swings are triggered by
that: a turn held for half a second while a swing chains.

What stopped it was this file's Stand gate, reached in three places at once, none of them a
decision about melee. The pad stands down outside Stand because that is where it writes; free look
returns before its travel turn; and the fold that pays the keyboard's turn back into the view runs
only when nothing else is spending the axis. With `Strafe=1` the turn keys therefore had no
consumer at all during a swing while the engine's own turn went on being subtracted in phase 7.
With `Strafe=0` the keys still reached that fold; what has no consumer there is this DLL's own
XInput reading of the stick, and it is left out on purpose, for the reason given at the end of
this section.

So the direction the player asks for turns the body through a swing now, in both control modes and
in Panaka's melee with it. The blade goes along: `Plr_TestSwingWorld` [0x0044E6E2] sweeps a capsule
from the contact node's last world position to its current one every substep, so the arc is rebuilt
against wherever the body has turned to. Nothing fixes it when the clip is chosen.

**Nothing else of the Stand branch comes with it.** No forced move bit, which would change which
clip the combo chains into and would lock a crate shove for good, and no walk drive, so a swing
still travels on its own authored lunge. There is no setting for it either. The shipped controls
aim a swing already; this stops taking that away.

**A backward push asks for no turn.** That is the Stand gate's second reason arriving here rather
than being escaped. Nothing forces a forward walk outside Stand, so a backward key keeps its
backward move bit and its negative drive, and turning the body a half circle to face the
camera-relative angle would then send the player forwards along it. The backward component is
clamped at zero, so holding back during a swing is the engine's own back-pedal and the swing keeps
its heading. Forward and sideways aim it.

With `Strafe=0` nothing changes at all. The turn axis was never taken away in that configuration,
so the arm that folds it is already open in every mode, a swing included. A pad bound through the
engine's own joystick path lands on that same axis, so folding this DLL's XInput reading of the
stick on top would turn the body twice and at two different scales. During a swing, and only during
a swing, the stick arm therefore excludes the key arm. In the handback both still run together: a
player holding a key and pushing a stick there wants the sum.

## Known limitations

**Under `FreeLook=1` the walk-backward clip never plays.** Holding back is a half turn and a forward
walk toward the camera, so the forward move bit is set and the backward one cleared, and the body
faces its travel. It is deliberate, and it is the one animation the free-look scheme substitutes.
With `FreeLook=0` the backward clip plays as it shipped.

* **`Strafe` requires `MouseLook`.** `turnWheel` is the only turn channel in the engine. Mouse and
  keyboard exclude each other in the original, but both land there, so turning the keyboard axis
  into strafing means clearing it, which would leave a character that cannot turn at all. The DLL
  enforces this and logs it.
* **`FreeLook` requires `MouseLook` too**, and for a plainer reason: free look replaces the
  mouse-to-body half of the mouse-look scheme, and that scheme is the two phase thunks. With
  `MouseLook=0` neither thunk is installed, so there is nothing to replace. Nothing is offered in
  that state, no check box on the controls screen either; a switch that could not do anything
  would be worse than none.
* **With mouse look on, the forward lean of chest and head stays off.** `Plr_Steer` computes it at
  the end of its own body, from the value it has just set itself, so overwriting `turnWheel`
  afterwards is too late.
* With mouse look on and strafe off, keyboard axis 0 does nothing at all. Logged as a warning.
* **Sideways walking is ground-only.** No air strafing, and none during a sabre attack, where the
  same input turns the body instead; see **Aiming a swing**.
* **Diagonals are no longer faster.** One capped velocity is rotated instead of two being added.
* **A shot fired mid-strafe leaves from a rotated hip.** The muzzle is a node on the body and the
  body is turned; the shot's direction is built from `heading` and is not. Cosmetic.
* **The body latch is not unwound in Hang, Death or Tripod.** Those three modes run neither phase 2
  nor phase 7, so nothing of ours is called there. Entering one of them straight out of a strafe
  leaves the angle on the model until a mode that does run a phase is entered again.

### Free look only

* **Walking into an authored fixed-camera region is noticed one frame late.** The engine chooses the
  region *inside* the camera update, from the floor polygon under the player, so no external feature
  can see the change before it happens. The cost is one frame of a wrongly rotated camera followed
  by the engine's own half-second swing into place, or nothing at all if that region carries the cut
  bit. Every **scripted** camera, dialogue, the cutscene director, the front end, a set piece, the
  turret, is caught one frame *early* instead, because each forces its region during the substeps.
  This is the first thing to look at in game: walk into a fixed-camera region with the camera held
  90 degrees off and judge whether the transition is acceptable.
* **Leaving a region the recovery declines is still a stranded camera.** When the engine has
  re-aimed the shot by more than `FreeLookRegionRecoverDeg`, free look arms on the first follow
  frame and freezes the camera wherever the recentre had reached, which in the original game would
  have gone on swinging until it sat behind the player. The camera is then pointing at a world
  direction the player did not choose until he moves the mouse. Letting the swing finish before
  arming was considered and rejected: at the engine's own rate that is up to two seconds during
  which the mouse turns the *body* instead, which is a worse surprise than the one it fixes. If the
  field log shows this is the common case and not the rare one, this is the thing to revisit.
* **The cut bit is in the release mask even though it leaves the camera in its follow state.** Bits
  0, 1 and 3 pick a camera family; bit 2 only asks for a snap, and the arm it selects assigns the
  yaw offset the region's authored yaw *later in the same call* than anything free look can write in
  front of it. Staying armed through a cut region would be a per-frame flicker between the two
  values, not a compromise, so the release hands the cut to the engine whole. No shipped region
  carries bit 2 on its own, the three that carry it are `flags 12`, world-fixed as well, so this
  is a rule about what the mask means, not an observable difference.
* **The body does not turn outside Stand, unless an attack is live, a swing is running or
  `AirControl=1`.** In a launched sidestep and while swimming the mouse moves the camera and the
  body holds its heading.
  That is not conservatism about animation: outside Stand the forced forward drive is not in
  force, so a backward key is still a *negative speed along an unchanged facing*, not a half
  turn, and building the camera-relative angle there would double-count the reversal and
  send the player the wrong way. The body comes round of its own accord on the next Stand substep
  in which a movement key is held. **Steering a jump** and **Aiming a swing** are the two cases
  carved out of this. Neither forces a move bit, and a swing drops the backward half of its input
  so the second reason cannot reach it either.
* **The turn penalty is off and stays off.** `Plr_Integrate` scales the displacement from
  `|turnWheel|`, and mouse look clears `turnWheel`. Under free look the body turns fast and often
  and the penalty, which exists to stop that, never bites. It cannot be restored by writing
  `turnWheel`, because `Plr_Steer` clamps it and computes the chest and head lean from it before our
  thunk regains control. If it reads as skating, the remedy is a penalty on `moveDrive`, not there.
* **The force-push direction follows the body, not the camera, on the first frame of an attack.**
  `Plr_ForcePushAux` has no `call rel32` site in the image; it is reached through a dispatch table,
  so it cannot be diverted the way `Plr_AutoAim` can, and nothing here detours it. The aim snap
  closes the gap within about a sixth of a second, when it is running at all.

  The shot no longer shares that limitation, and this bullet claimed it did until 2026-09-08.
  `Plr_FireWeaponAux` has no call site either, but it does not need one: it is detoured at its own
  entry, and the offset is written into the cell the bolt is built from before the original runs, so
  an *aimed* shot is correct on the first frame. That is only true while `FreeLookAimKeepsMovement`
  is on, since the detour is placed from that setting at install. With it off, which is the default
  when the sideways walk is on, the shot leaves along the body, which is the point of that scheme,
  not a shortfall of it.
* **A shot fired from the air.** The un-reconstructed air-attack block was swept for both the
  heading and the actor-yaw field and reads neither, so it is not a further consumer, but the body
  does not turn in the air either, so an air attack goes where the body was left.
* **Freezing the recentre is not a strict identity.** The engine's angular lerp returns its target
  outright when the two are within a thousandth of a degree, *before* it looks at the rate. Inside
  that band the offset is snapped to the region's authored yaw whatever we write. A thousandth of a
  degree, named here and not hidden.
* **`FreeLookRecentreMs` is not implemented.** A soft recentre toward the heading would fight the
  seventeen shipped follow regions that author a real over-the-shoulder angle, three of them a full
  90 degrees. No key is offered; a key that does nothing would be worse.
* **Switching it on or off changes what the movement keys mean, mid-session.** That is the feature
  working, not a defect, but it is worth naming: under free look a held back key is a half turn and
  a forward walk toward the camera, and under mouse look the same key back-pedals. The switch is
  live in both directions and nothing has to be reloaded.
* **The two camera detours are placed even when free look is switched off.** They write nothing in
  that state, the arming gate refuses on the switch before it reads a cell, but they are in the
  chain on `updateCam` and `Plr_AutoAim` for every session with `MouseLook=1`. That is the price of
  a live switch, and it is paid deliberately: the alternative is patching code from inside a menu
  loop.

### Both modes

* **Not implemented here, and deliberately so:** the momentum rewrite (driving `curSpeed` or a full
  2-D velocity), the animation phase carry between the walk and run clips, and writing the clips'
  own blend duration. Each carries a hazard that has to be handled on its own terms, an
  out-of-bounds write when the puppet's four track slots are exhausted; a fade of <= 0 s becoming a
  *one-second* ramp instead of an instant one; `want, curSpeed` behaving discontinuously at
  `curSpeed == 0` because the zero arm applies no cap at all; thirteen functions touching
  `curSpeed`, three of them inside a documented reconstruction hole; and `bafClip` records being
  shared per `.baf` **name** across every actor built from it. The damper is the change the
  research ranks first for feel, and it is the one this change ships.

## Fallback behaviour

Every resolution step refuses and never guesses: an implausible mode index, a table whose shape
does not match, an axis reader outside the image. If the second phase pointer cannot be written the
first is rolled back, the phase table is never left half swapped.

**The mouse bank.** Without the `render_frameEnd` hook, or without `g_frameDelta` (the bank needs a
clock both to measure its own rate limit and to notice a pause freezing the sample), the axis is
read once per substep as the engine does it. That path is real and implemented, not
described: motion between substeps is dropped and the effective sensitivity follows the frame rate,
and the per-substep step is capped at **25 degrees**, not 90. That number is
arithmetic, not taste. The substep driver clamps a frame to 0.1 s before dividing it into substeps
of 1/32 s, or 1/64 s with the sixty-frames flag, so at most seven substeps can run on one poll, and
7 x 25 = 175 stays under 180 in the worst case the engine can build. At 32 Hz it is still 800
degrees per second of allowance. The log line states the degraded behaviour, not the intended one.

**Free look refuses; it never half-installs.** If any of the four cells it cannot run without, the
yaw offset, the recentre rate, the interpolated heading's two inputs, the camera object, fails to
resolve or fails one of its cross-checks, or if the camera update cannot be detoured, free look
**cannot be offered at all in that session**: not from the ini, not from the controls screen. It
says which check failed, its box is left off the screen, and today's mouse look runs untouched.
There is no honest half of it: writing the offset without freezing the recentre gives a camera that
slides home under the player's hand, and freezing the recentre without the exemption signals leaves
a scripted camera rotated for good. Nothing is written before the last check passes, so a refusal
leaves the process as it was.

Two of its sites are **optional**, and each has a real fallback, not a described one:

* *the current camera region.* Without it the exemption falls back to the camera object's own state,
  which the engine sets from those same region flags, so every fixed-camera family on the shipped
  levels is still caught. What is lost is the direct test of the cut bit on a region that is
  otherwise a follow region, which is the one case the state cannot see.
* *`Plr_AutoAim`.* Without it the cone stays centred on the body and only the aim snap brings it
  round.

**What a release falls back to is the other mode, in full.** Whenever free look is not armed, a
scripted camera, an authored fixed region, a snap countdown, the death arm, no level, the mouse
step goes back to turning the body and sideways walking behaves as it does with
`FreeLook=0`. The player is never left with a mouse that does nothing. The model-root angle that
path latches is walked home on the first substep after free look arms again.

**The transition log** (`FreeLookLog=1`). A release writes no byte, changes no setting and used to
produce no message, so a camera that turned on its own could not be traced to the condition that
caused it. One line is now written per **change** of the gate, never one per frame, and at most 400
per session, after which one warning says so and the count itself is the finding. Each line carries
the condition **by name**, the region record's address and flags and its authored yaw, the yaw on
screen against the yaw free look wants and the difference between them, the live camera **pitch**
and **eye height**, and `gOver` / snap countdown / camera state / module state / mode index. A
release whose reason changes while it lasts, a region handing over to a cutscene, is a second line,
not a silence.

**Free look and the mouse bank.** Free look drains the bank a second time, once per rendered frame,
so the camera advances on every frame and not only on the roughly one frame in five that runs a
substep at 144 fps. That is only safe while the bank is live, because the degraded path answers a
**live, unzeroed** sample that two readers would both receive and the turn would be doubled. So the
second drain is switched off whenever `mouse_look_is_accumulating()` is false, and the log says the
camera then advances once per substep instead. That is also why free look is installed *after* mouse
look: the answer is not decided until then, and calling them the other way round degrades to the
per-substep path and counts nothing twice.

**Non-finite values.** Every configuration float is clamped through a comparison that turns NaN into
the minimum and either infinity into a bound. On top of that the interpolated heading, the seed read
back out of the live cell, the wanted camera yaw, the offset about to be stored and the body's
damper step are each tested for finiteness at the moment they are produced; a value that is not
finite releases the camera for that frame and is reported once. A NaN reaching the camera euler is
an unrecoverable picture, so it is gated at the store, not hoped away upstream.

**The check boxes.** If `swmenu_getString` cannot be hooked, **no widget is added at all**, a label
that reads past a table is not an acceptable fallback for a convenience. If the controls screen
cannot be detoured, no widget is added either, because a box whose state is never read back is worse
than no box; the widget array is committed only after that detour stands, so the failure leaves the
engine owning its own array. Without the per-frame hook a box takes effect when the screen closes
instead of on the click, and it is still read, applied and saved.

The two boxes fail independently. One that cannot be appended is simply absent, and the other is
unaffected; each is read back through its own recorded index, and only a box that was both appended
*and* committed is ever read at all. A setter that refuses puts its box back in step with what
actually happened, so a refusal shows as the tick springing back and not as a switch that
silently does nothing.

## Four faults found by reading, not by playing

**A pause demoted raw input for the session.** The mouse watchdog switches back to the engine's own
reader when raw input answers nothing while the engine keeps reporting movement. That is the shape
of a registration that succeeded and then went silent. But the engine skips its poll while the
game is paused and its reader then keeps answering the same non-zero number it last saw, which is
that same shape exactly. Two seconds of pause, a cutscene, or an alt-tab begun mid-turn was enough,
and the log blamed the device. The watchdog now only ages on a frame somebody is consuming.

**A reader that stopped delivering froze the menu cursor.** `raw_mouse_is_delivering` tested a
lifetime packet count, which only increments, so it answered yes forever after the first packet. The
menu cursor path swallows every mouse move and substitutes its own while that is true, so a reader
that delivered and then stopped left the pointer sitting still. It now asks whether a packet has
arrived recently, using the arrival time already recorded for the report rate. A moving mouse is
never near the limit and a still one sends no mouse moves for the path to consult.

**The switch poll ran four times a second.** It counted 60 frames and called that a second, which it
is only at 60 frames a second, and this game's frame rate is uncapped. It now measures a real second
on the engine's frame delta. The frame count survives only as the fallback for a frame clock that
did not resolve.

**`MouseSmoothMaxMs=0` was not always obeyed.** The adaptive time constant is clamped between a 2 ms
floor, which is a property of the arithmetic, and the player's ceiling. Where the two crossed the
floor won, so a device reporting faster than about 3 kHz was given 2 ms of smoothing by somebody who
had written that they wanted none. The ceiling wins now. Covered in `legacy/unittests/mouse_rate.c`,
which reads 2 ms against the old code and none against this one.

## The strafe damper could outlive the record it was drawing from

The damper hands the drawn half a player record each substep it owns the model root for, and the
claim is dropped once it has written an exact zero. A level opening mid-strafe means the damper
never runs again and never reaches that zero, so the claim stood and every drawn frame went on
reading a record the engine may have freed.

The claim now expires if the damper has not run for eight substeps, a quarter of a second, which is
longer than the whole settle and far longer than any gap it leaves while it is genuinely running.
Nothing is lost by dropping it, because the next substep that drives a strafe opens a new one.

That count only ages the claim while substeps run, so the drawn frames also test the record before
touching it. A readability test alone was not enough: a record the engine has released but whose
page is still committed reads fine, and the body pointer taken out of it is whatever the allocator
left. So the captured record is first compared with the cell the engine loads the player from,
`pPlayer`, read out of `Plr_Steer`'s own operand at install; a record that is not what that cell
holds now is dropped without being read. The guarded read follows for the case where the cell
still names memory that has since been unmapped.

## The left stick ran you forward when you only asked it to turn

With the sideways walk off, pushing the stick left or right steered correctly and ran the player
straight ahead at the same time. The steering was never the problem; the forward motion was not
asked for.

Two separate causes, and fixing only the first made it worse.

**The move bit.** `strafe_walk_apply_stick_move` sets the walk-forward bit for a sideways push that
carries no forward component, deliberately, so that the drive does not decay while the travel angle
points sideways. That is right with the sideways walk on, where there is a travel angle to redirect
the drive. With it off there is none, so the bit and the drive went straight ahead. The sideways
deflection is now withheld from that writer when the sideways walk is off. The handback path for a
level owning its own camera has always done the same.

**The drive.** Clearing the bit alone left the player sliding across the floor in the standing pose.
The engine's own read of the pad had already written a speed delta, and the drive write at the end
of that function was unconditional, so removing the bit removed the animation and left the
acceleration. The drive is now written as zero whenever neither move bit is set. That also settles
the same slide on a level that owns its camera, where a pure sideways push has always taken this
route.

### What the log showed

`SteerLog` was the instrument, and it now names the stick and the three gates as well as the angles,
because none of that could be worked out from the numbers afterwards. A full left push with the
sideways walk off, before the fix:

    pad=1 x=-0.942 y=-0.336 hb=0 drv=1 stand=1 strafe=0
    drive=+0.563 travel=+0.0 move=0x09 speed=+3.50

`drive=+0.563` is the same number a full forward push writes, `move=0x09` carries the walk-forward
bit, and `speed` had climbed to the 3.50 run cap while the stick asked for nothing forward. `drv=1`
said the bit was ours and not the engine's, and `travel=+0.0` is correct with the
sideways walk off, so there was nothing to turn the drive sideways.

### Testing status

Played, and confirmed against the PlayStation release directly: with the sideways walk off the left
stick now behaves as it does there. Sideways turns on the spot, forward walks, a diagonal
walks while turning. With the sideways walk on nothing changed, because the sideways value is passed
as before.

## The right stick walked the player

Pushing the right stick up or down walked the player forward and back. The right stick is the look
in this game, driven from `controller_input.dll` through synthesised mouse movement, so a stick
that both aimed and drove read as the pad being broken.

**It was not the synthesised mouse.** That was the first answer and it was wrong. This game's
camera does not pitch at all, so `controller_input` was changed to stop sending a vertical count,
which is worth doing on its own grounds and did not stop the walking. That is what turned the
search around: with nothing vertical being synthesised, something else was still driving.

**The shipped bindings.** The game reads the pad itself through WinMM, and a retail `obi.ini`
carries these rows, decoded against `control_readAxis` as `(control, half axis)`:

    Y0JOY=0x0304   control 3, half axis 4      the left stick, forward
    Y1JOY=0x0403   control 4, half axis 3      the left stick, back
    R0JOY=0x0307   control 3, half axis 7      the RIGHT stick, forward
    R2JOY=0x0408   control 4, half axis 8      the RIGHT stick, back

`control_readAxis` at `0x0046507E` sums every binding on a control, so either stick alone is enough
to walk.

Which axis is which comes from the engine, stated twice in its own code.
`joystick_init_query_caps` walks `JOYCAPS` in the order X, Y, Z, R, U, V and fills the axis table
in that order. `options_controls_configure_joystick` then reads each axis back to find out what the
player is moving, and asks for index 3 only when `wCaps` carries `JOYCAPS_HASR`, so index 3 is the
R axis by the engine's own test. That same function
records the axis under input ids 7 and 8, which are the two the `R` rows above name. R on an Xbox
pad seen through WinMM is the right stick's vertical.

**The measurement.** `JOYENABLE=0` in `obi.ini` switches off the engine's own joystick reading and
nothing else. With it off the walking stopped, with the patch's own vertical already switched off
beforehand, which puts the cause on the engine's reading and on nothing this project
sends. That was one run and it did not depend on the decode above being right.

**Why the left stick's own path never covered it.** `pad_stick_take_substep` returns early while
the stick sits inside its deadzone and writes no movement at all. That is deliberate and it is
what keeps the keyboard, and a pad somebody has bound by hand, working. A centred left stick
therefore leaves whatever the engine read standing, and what the engine read was the other stick.
Asserting a zero there instead would have taken the keyboard's movement away with it.

**What was done.** `pad_axis_mute.c` chains `stdControl_readAxis` at `0x48D38D`, a six byte
prologue, and answers a flat zero for that one axis. Every other axis, the buttons, the hat and
the keyboard reach the game as before.
Nothing is unbound and no engine input cell is written: the binding is still in `obi.ini` and the
reading is answered, not altered. So the promise in `pad_stick.h` still holds where it was
made, and a build where the signature does not resolve loses only this.

**What it costs.** Two things. Somebody who bound the right stick's vertical on purpose loses what
they bound it to, and there is no way from here to tell a deliberate binding from the shipped one.
And the joystick binding screen finds out what the player is moving by reading these same axes, so
while this is on, pushing the right stick up or down on that screen registers as nothing and the
axis cannot be given a new binding. An existing binding is untouched, since the screen lists those
from the binding table and not from the axis. `PadEngineRightStick=1` hands the axis back.

The right stick's horizontal is left alone. The shipped bindings put it on a different control from
either movement one and nothing has been seen doing harm with it.

### Testing status

Played and confirmed by the player: the right stick no longer walks, its horizontal still pans,
and the left stick still walks, runs and steers. The log line naming the axis is the other half
of the evidence, since a site that failed to resolve would leave the feature off and say so.
The face buttons and the hat were checked in the same run, because this detour sits on the
function every axis is read through.

## Under Wine the player walked forward for ever

Issue 59, a Steam Deck with Proton 10: the player walks forward with nothing touched.

The game polls the pad with `joyGetPosEx` and the flags `0x680` plus one bit for each axis in use.
For the hat that carries `JOY_RETURNPOVCTS` and not `JOY_RETURNPOV`. Windows writes `dwPOV` for
either; Wine tests `JOY_RETURNPOV` alone, returns success and leaves the field as it was. The poll
has just cleared the structure, and `0` is a hat pushed straight up.

`pad_hat.c` adds the missing flag to the instruction in `stdControl_reset` at `0x48D213`, and to
the live word when a reset has already run. The hat itself works under Wine afterwards. It is done
under Wine only and whatever `MouseLook` says, and it has no key: nobody wants the other answer.

**Testing status.** The reporter made the same change to their own executable and the walking
stopped. The missing test for the second flag was read in Wine's source, in Proton 9, Proton 10 and
the current development branch. On Windows 11 `joyGetPosEx` was called with a pad connected and at
rest: both sets of flags answer a centred hat. `unittests/pad_hat.c` covers the two writes.

Played on a second Steam Deck on 2026-12-23, with D-pad up bound (`P0JOY=781`) both times: the
build before this walked by itself, and this one stood still and walked on D-pad up. That was
judged by the footsteps, because that Deck showed no picture after the opening films, with older
builds as well.

## Testing status

Built and linked with the configured 32-bit MSVC toolchain, `/W4 /WX` clean. Three builds of this
engine ship inside one installation, and every byte pattern resolves with the expected match count
on the two retail ones. The failures on `obi.exe` are expected and are the point of the design, that
build being a recompile; the six free-look patterns resolve there as well, because every one of them
is address-free and masked.

The mouse path has been played. The raw device reader, the per-frame bank and the per-frame drawn
angle were accepted in the game on a 240 Hz display, and the drawn turn was measured over more than
two thousand rendered frames while that was done.

**The foreground gate was played separately**, after that session, since it was added later. With
`MouseRawInput` on, alt-tabbing away, moving the mouse a long way and returning leaves the view
where it was and the first movement after the return does not jump, and the ordinary turn is
unaffected. That last part matters as much as the first: a gate answering false too often would
simply stop the mouse working, and it does not.

It carries no unit test, for the reasons given in the section on it: the only logic is an unsigned
subtraction across the `GetTickCount` wrap, which is a language guarantee and no assumption of
ours, and the rest is two window calls a console test cannot stage. Nothing about the gate
reaches the log either, by design, so the log cannot confirm it and play is the only evidence.

Six test files are built against this directory. `unittests/mouse_rate.c` drives the rate
estimator and the bank; `unittests/view_lead.c` proves a property of a sequence, not of one
call, that the drawn angle advances by one frame of hand movement on every frame while the body
turns once per step, and it carries the first design as a regression because that one turned the
camera backwards once per step; `unittests/delivery_rates.c` asks whether the delivery survives a
slow mouse, which a field test on one desk cannot answer; `unittests/mouse_look.c` checks the
slider round trip and the degraded path's clamp; `unittests/input_mode.c` checks whether the pad
stick may drive at all, with the unresolved binding set as its main case. The sixth,
`unittests/strafe_walk.c`, covers:

* the travel angle including the backward family;
* the damper, framerate independence across 1/32 and 1/64, the 90 % settle definition, the rate
  cap, monotonicity, landing exactly on the target, decaying exactly to zero, and the three
  degenerate inputs;
* the mouse bank, consume-and-zero, the dormancy rule against a frozen sample, and the rate clamp;
* free look's wrapping, including that a value which is not a number **survives** and is not
  normalised into a plausible zero, because the finiteness gate releases the camera and it can
  only see what reaches it;
* free look's input angle, whose rule is the mirror image of the travel angle's; there the drive's
  sign is divided out, here it must stay in, and a lone backward key is a half turn, not a
  no-op. Swapping the two rules sends the player forward while the backward key is held;
* the offset round trip, including across the 0/360 seam: interpolated heading plus offset must be
  the camera yaw that was asked for;
* that the camera yaw is INDEPENDENT of the heading, the same wanted yaw reconstructed against
  four very different headings, plus the exact half turn a backward key produces, which is the
  case the retired leash used to drag the camera through;
* the arming gate, with each of its conditions closed one at a time, plus the two cases that
  must **not** close it (the fast-lag bit alone, and a region that could not be resolved);
* which condition the gate **names**, that no two of them share a name, and the load-bearing pair:
  that a script forcing a region outranks the region it forced and that a snap outranks the camera
  state it produced. Those two orderings are what keep a cutscene out of the family that gets its
  yaw handed back;
* the bounded recovery: taken back on either side of the limit, exactly at it, refused one degree
  past it, measured across the 0/360 seam and not the long way round, and switched off by a
  limit of zero, a negative one or one that is not a number.

`unittests/menu_patcher.c` also appends **two** check boxes to a copy of the shipped
controls table, the eight authored widgets with their real ids and rects, and checks that both
ids are free on it, that each box gets its own index in append order, that every field of the
byte-proven check-box record lands where it belongs, that a duplicate or shadowing id is refused,
and that the second row clears BACK and fits on a 480-high screen. The widget ids and the string
ids were also confirmed against the retail image directly: the controls table uses ids 50, 0...6,
and a census of every widget in every screen puts the highest authored string id at 414, with
neither `0x7655` nor `0x7656` in use.

**Accepted in game**, in the v0.4.1 build, which was played through by hand. Both check boxes have
been seen and clicked, and both switches take effect live: the arming gate reads them on every
camera update and the phase thunks read the same gate on every substep. The code path predicted
that and play confirms it.

The check boxes are behind `MenuWidgets` and ship off, so the vanilla menu is the one the game
shipped with. The same two switches are always reachable from the dev menu's Utilities page,
which is where they were exercised.

**One inference that play does not settle.** That an authored camera region released the gate
during ordinary walking is read out of the bytes, and no amount of ordinary play tells the two
apart from the outside. It is the only one of the gate's conditions that *can* fire while merely
walking; the other five are scripted (`gOver` has seven call sites, all cutscene, scene-op or
set-piece code), or level transitions (`reset` is set to 3 by `bapview_newView` and to 1 by the
save restore, and is decremented once per camera update), or structural. `FreeLookLog=1` for one
session answers it outright: if the release lines name *an authored camera region under the
player*, the inference holds; if they name something else, the fix above is aimed at the wrong
condition and the lines say which one to aim at instead.

## The camera has two yaw arms, and free look forces one of them

`bapview_updateCam` computes the camera yaw in two different ways and picks between them on a
global that holds the **signed per-frame change of the body's target heading**:

* **arm B** `0x418F86`, `yaw = wrap360(interpolatedHeading + yawOffset)`. Runs iff that global is
  exactly `0.0`.
* **arm A** `0x418F6D`, an eased blend of where the camera is and where it should be.

Everything free look computes assumes arm B. Arm A's 0/360 seam handling is derived from the sign of
the **body's** turn, which is a fine proxy while the camera is bolted to the body, and free look is
the one thing that decouples them. Measured in the field: a camera 2.7 degrees from its target was
moved **78 degrees in a single frame**, and with the camera between 90 degrees and 270 degrees and a
gap over half a turn no seam branch can fire at all.

So on armed frames free look writes the interpolated heading the camera is about to use into the
cell the engine compares against. The engine then measures a change of zero and takes arm B. That
cell has exactly two references in the whole image, both inside that one comparison, and the engine
overwrites it with its own value a few instructions later in the same call, so the write leaves
nothing behind and, as with the recentre freeze, the release is simply to stop writing.

**What it costs:** on armed frames the engine's one-frame easing of the camera **yaw** is gone and
the yaw becomes what free look asked for. The eye position keeps its own lag, the pitch is
untouched (it is built further upstream from a different lerp), and on released frames the engine
chooses its arm as it always did.

If that cell does not resolve, free look still installs and runs, with the defect, and the log
says so in as many words.
