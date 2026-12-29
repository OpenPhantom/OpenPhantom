# update_notice

**Produces:** `update_notice.dll` -> `mods\`

Tells the player when a newer version is out. A message box stands before the game starts, names the
new version and the one installed, and asks whether to open the download page.

* **Yes** opens the page in the browser and closes the game, because the installer cannot replace the
  DLLs of a game that is running.
* **No** starts the game, and that version is not mentioned again.

It downloads nothing but one small text file, and it never installs anything.

## Configuration: `[update_notice]`

| Key | Default | Meaning |
|---|---|---|
| `Enabled` | `1` | `0` asks nothing of the network and shows nothing |

## What goes over the network

Once a day at most, a GET over TLS for `latest_version.txt` on the `main` branch of this repository,
from `raw.githubusercontent.com`. The request carries no cookie, no version and nothing about the
player. GitHub sees the address it came from, as it does for any page.

The question is asked on a thread while the game comes up. With no network it is given up quietly and
the log has one line about it. The answer is kept in `openphantom_update.ini` in the game folder and
used at the next start, so the game never waits for it; a new version is therefore mentioned at the
second start after it came out.

## The file

```
version=1.0.2
page=https://github.com/OpenPhantom/OpenPhantom/releases
news=
```

`version` is the patch's number, three numbers with dots. `news` is one line of plain text shown in
the box, up to 200 characters, and may be empty. To announce a release, change this file on `main`
once the release can be downloaded.

The file is not trusted. Everything in it is checked when it arrives and again when it is used,
because anybody who uses the machine can write to the game folder. The page has to be under
`https://github.com/OpenPhantom/`, so the worst a wrong file can do is to show a wrong sentence and
open one of this project's own pages.

## Engine locations

None. The box is shown before the engine makes its window. It is not drawn in the main menu, because
the engine's menus take every key and click before the message hooks see them (`0x00460A54`).

## Limits

* On a Steam Deck in Gaming Mode the box needs the touch screen or a trackpad; a gamepad's buttons do
  not reach it.
* The box is in English.

## Testing status

`unittests/update_rule.c` covers what the file may say, which pages are refused, which version counts
as later and when the player is told.

The finished DLL was loaded by a small test program on Windows 11. It read a file from GitHub, and
gave up on one that was too long, one that is not there, a host that does not exist and a host whose
certificate has run out. With a newer version in the kept answer the box came up, *Yes* handed the
right address to the browser and ended the program, and *No* was remembered at the next start. A page
outside this project, the installed version itself and `Enabled=0` showed nothing.

Not seen yet: the box in front of the real game, and the box under Wine.
