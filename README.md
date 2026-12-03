# The Red Ace Revived

*[Leggi in italiano](README.it.md)*

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/xsauroxplayer)

![Mission 1 in 21:9 at 3440x1440](docs/screenshot.png)

**Master of the Skies: The Red Ace** (Small Rockets, 2002) running on Windows 10 and 11. The game was made for
DirectDraw and Direct3D 6 on Windows 98/XP. This project gives it a new `ddraw.dll`: DirectDraw and Direct3D, written
from scratch, that draws the game's 3D with Direct3D 11 at the resolution of your monitor, in widescreen too.

The game itself is unchanged on disk. The fix is a DLL next to `RedAce.exe` and a settings file; Windows loads the DLL
with the game, so you start the game as always.

## Play

1. Download `TheRedAce-Revived.zip` from the [Releases](../../releases) page and unzip it.
2. Run `The Red Ace\RedAce.exe`.

You don't need to install anything. The game runs in a borderless full-screen window scaled to your monitor, without
changing the screen resolution.

**Widescreen:** in the game go to Options > Video Options and pick one of the modes with your monitor's shape (on a
3440x1440 monitor: 1146x480, 1432x600, 1834x768). The 480-line one keeps the cockpit gauges and the map as large as in
2002; the 3D is drawn at your monitor's resolution in any case. The view gets wider, the menus fill the screen.
640x480 gives the original 4:3 picture.

Controls: the mouse flies the plane (left / right roll, forward / back pitch, left button guns, right button bombs),
A / Z set the throttle, the arrows move the camera. For keyboard flying pick Options > Controls > *Set to default for:
Keyboard* (arrows fly, `.` / `,` throttle, right Shift guns, right Ctrl bombs, W A S D camera); every action can be
changed there.

## What it fixes

- **Graphics.** The new `ddraw.dll` implements what the game uses from DirectDraw 4 and Direct3D 6 (and the older
  interfaces). The 3D is drawn by the graphics card at the size it has on screen (1920x1440 for 640x480 on a 1440p
  monitor); a software renderer stays as a fallback. With Windows' own DirectDraw the first mission did not get past
  its loading screen in our tests.
- **Full screen.** With Windows' own DirectDraw the game switches the monitor to 640x480 and shows a stray title bar
  in the top left corner. It now fills the monitor as a borderless window and stays in front.
- **Widescreen.** The game's 3D already widens its view with the screen; the Video Options page offered only four 4:3
  modes. Our DirectDraw offers modes with your monitor's shape, and all of them can be picked.
- **The mouse.** The game took the mouse in exclusive mode, which freezes the cursor on Windows 11.
- **Frame rate.** At most 60 frames a second: the game turns each frame's mouse motion into stick movement, and at
  higher frame rates the plane no longer follows the mouse properly.

## Settings

`RedAceRevived.ini`, next to the game:

| Section | Key | Values (default first) | Effect |
| --- | --- | --- | --- |
| `[display]` | `mode` | `fullscreen`, `window` | fullscreen is a borderless window scaled to the monitor |
| `[display]` | `topmost` | `1`, `0` | keep the game window above other windows |
| `[display]` | `filter` | `sharp`, `smooth` | scaling of the 2D picture (menus, gauges) |
| `[display]` | `integer_scale` | `0`, `1` | 1 = scale the picture by whole numbers only |
| `[display]` | `render_scale` | `0`, `1`..`8` | 3D resolution: 0 = as high as the screen allows, 1 = the game's mode, n = n times |
| `[display]` | `renderer` | `gpu`, `cpu` | Direct3D 11, or the software renderer if the graphics card gives trouble |
| `[display]` | `fill_cracks` | `1`, `0` | close the thin gaps between polygons that show at high resolution |
| `[display]` | `max_fps` | `60`, *n*, `0` | most frames a second; 0 = the monitor's refresh rate (the mouse flight controls suffer) |
| `[mouse]` | `capture` | `auto`, `on`, `off` | keep the cursor in the game (auto = in fullscreen only) |
| `[debug]` | `log` | `1`, `0`, `2` | `ddraw_log.txt`: 0 none, 1 problems, 2 everything |
| `[keys]` | *GameKey* | *YourKey*`, `*YourKey*... | remap keys, e.g. `Space = LCtrl, Enter`; names as in `wrapper\src\input.c` |

The game's own settings (video mode, draw distance, sound, controls) are in `redace.ini`, changed from its Options menu.

If the game window loses the focus (Alt+Tab), the game minimizes itself, as it always did; click it in the taskbar.

## Building

Needs Python 3 (with `capstone` only for `tools\disasm.py`), 7-Zip and Visual Studio 2022 with C++. The
game is not in this repository: put the installed game folder, `Master of the Skies - The Red Ace 1.03` (RealArcade
release 1.03, `RedAce.exe` MD5 `8ddc77b548cd88a76182e95e8fb58019`), in the repository folder, or pass its path.

```
powershell -ExecutionPolicy Bypass -File tools/make_dist.ps1 [-Src "path\to\Master of the Skies - The Red Ace 1.03"]
```

It runs `build.bat` (the DLL), `tools\build.py` (the game folder, without the RealArcade launcher's files), then writes
`dist\The Red Ace\` and `dist\TheRedAce-Revived.zip`. For development, `python tools\build.py` makes `game\` and
`build.bat` puts the DLL in it.

| Path | Contents |
| --- | --- |
| `wrapper\src\` | the `ddraw.dll` sources (C); `game.c` holds the game hooks and patches |
| `wrapper\RedAceRevived.ini` | the default settings |
| `tools\` | `build.py`, `make_dist.ps1`, `run_test.ps1` (automated test runs), `run_raw.ps1` (a short run with screenshots), `disasm.py`, `fn.py`, `ghidra\` export script |
| `NOTES.md` | how the game and the port work, and the findings behind each fix |

`wrapper\build\logger\Release\ddraw.dll` is a second DLL with the same name: a diagnostic proxy that logs every
DirectDraw / Direct3D call and passes it to the system's DirectDraw (`run_test.ps1 -Original` uses it).

## Testing

`tools\run_test.ps1` starts the game, plays scripted keys and mouse moves at given seconds, closes it and prints what
happened. The real keyboard and mouse are ignored during the test. Mouse positions are in the menus' 640x480
coordinates. Into the first mission:

```
powershell -File tools/run_test.ps1 -Seconds 40 -Screens 2 -Keys "14:MouseTo=320,138 15:Click 18:MouseTo=320,174 19:Click 23:MouseTo=188,413 24:Click 29:MouseTo=264,357 30:Click"
```

Environment variables read by `ddraw.dll`:

| Variable | Effect |
| --- | --- |
| `RAW_LOG_LEVEL=n` | log level, overrides `[debug] log` (3 also logs every file opened) |
| `RAW_LOG=path` | log file instead of `ddraw_log.txt` |
| `RAW_BACKGROUND_INPUT=1` | keyboard and mouse input also when the window is not in front |
| `RAW_TEST_KEYS=...` | scripted keys and mouse (see `wrapper\src\input.c`) |
| `RAW_SHOTS=n` | save the game's frame every n seconds in `shots\` |
| `RAW_DUMP_FRAME=n` / `key` / `t<ms>` | write every 3D draw of frame n (or after F12, or after ms) to `dump_frame.txt` |
| `RAW_TEST_CLOSE_AT=s` | close the window after s seconds, as Alt+F4 does |

## License

The code in this repository is under the [MIT License](LICENSE). Master of the Skies: The Red Ace and its data belong
to their rights holders.

## Support

This project is free. If it is useful to you, you can [buy me a coffee on Ko-fi](https://ko-fi.com/xsauroxplayer).
