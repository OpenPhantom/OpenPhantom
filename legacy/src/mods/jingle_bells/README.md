# jingle_bells

Sleigh bells jingle when a lightsaber is swung and when something is picked up. They play along with
the game's own sounds, which all stay. The bells are made in code while the game runs, with no sound
files and no game data. One switch turns them on, off unless the settings file says otherwise. It
needs none of the other Festive DLLs.

In a multiplayer session each player turns them on for themselves. A player with them on also hears
them when another player swings nearby. Nothing of them travels to the other machines.

With the switch off, every hook this DLL places only forwards to the engine.

## Settings

`[jingle_bells]` in `engine_fixes.ini`, read again about once a second, so an edit or the row
`Jingle bells`, under the developer menu's **Festive** heading, takes effect while the game runs.
The code default and the shipped value are the same.

| Key | Default | Meaning |
|---|---|---|
| `Bells` | `0` | `1` plays bells on a swing and on a pickup. |

## How it works

**The sounds.** A shake is six small bells struck within about two hundredths of a second, and each
bell is up to five tones that die away, the highest first. A swing has three quick soft shakes and
lasts 0.45 seconds. A pickup has two louder ones, the second higher, and lasts 0.8. There are three
of each, taken in turn. They are 16 bits, one channel and 22050 samples a second, as the game's own
sounds are, made when first needed and given to the engine under names of their own
(`common/made_wave.c`). The engine then plays them as it plays any sound, so the sound volume in the
game's options applies.

**A swing.** `Plr_StartSwing` is detoured. The bells play at the place of whoever swings, so a far
player's are quieter.

**A pickup.** `Plr_PickUp` is detoured. The bells play when the thing was taken, so nothing is heard
at a pickup the player has no room for.

## Engine locations

Every location is found by pattern; each pattern matches once in the retail image and its operands
are read back, never written down.

| What | Retail address | Use |
|---|---|---|
| `Plr_StartSwing` | `0x0044E858` | detour, eight bytes |
| `Plr_PickUp` | `0x00448894` | detour, six bytes |
| the player's record | `0x004B5220` (from `0x0044E858`) | read |
| `bapsound_playByName` | `0x004171A1` (from its call at `0x004167B1`) | called |
| the engine's list of sounds | see `common/made_wave.c` | one record a sound added |

## Limitations

* Only a player's swings jingle. Darth Maul's and a companion's do not.

## Log lines

With the DLL in `mods\`, `engine_fixes.log` shows lines prefixed `jingle_bells`:

* A `site` line for each pattern, the name and the address it resolved to.
* `installed: bells on a swing yes, on a pickup yes. ...` Both detours stand.
* `Bells=1: swings and pickups jingle from now on` The switch was read as on.
* `the first bells: a swing` Bells were played, once per switch on.

## Testing

Built and unit tested (`bell_sound`: each can be heard, does not clip, begins and ends in silence,
rings high, dies away, and stays in its buffer). Not yet played.
