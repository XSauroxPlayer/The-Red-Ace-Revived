# The Red Ace: porting notes

Master of the Skies: The Red Ace (Small Rockets, 2002), RealArcade release 1.03.

## The game

- `RedAce.exe` (1,372,160 bytes, MD5 8ddc77b548cd88a76182e95e8fb58019, PE time stamp 0x3c56bc74, image base
  0x400000). The other copy, `hra.exe`, is the same file.
- Engine: RenderWare 3.0 (D3D driver "bad3d.c v1.205"), Small Rockets' "Dive" on top. Menus are HTML pages laid out
  at 640x480 (`language/english/menus/*.html`).
- DirectDraw 4 + Direct3D 3 (DX6): `DirectDrawCreate` → QI `IDirectDraw4` → QI `IDirect3D3` → `CreateDevice`
  (`IDirect3DDevice3`), `IDirect3DViewport3`, `IDirect3DMaterial3`. Cooperative level 0x813 fullscreen, 0x808 windowed;
  `SetDisplayMode(w, h, 16)`; primary 0x2218 with one back buffer; Z buffer 0x26000 (Z16).
- Draws: FVF 0x1c4 (D3DTLVERTEX) with `DrawPrimitive`; texture stage 0 only (ops seen: SELECTARG1/2, MODULATE;
  args TEXTURE/DIFFUSE); SRCALPHA/INVSRCALPHA blending. Textures 16-bit 565/1555/4444 and 32-bit, color keys.
- The plane's shadow is drawn by the game itself as untextured black triangles, alpha 255, blending off: solid black
  is original, not a renderer bug.
- Video modes: `FUN_004092ec` keeps modes ≥ 640x480, 16-bit, fullscreen; the Video Options page (`FUN_0040bace`) offers
  as links only 640x480, 800x600, 1024x768 and 1280x1024 (hard-coded list), plus the current mode.
- Input: DirectInput keyboard and mouse, buffered (`GetDeviceData`, 16-byte items, the game reads one item at a time
  every frame: `FUN_00491a50` keyboard, `FUN_004920c0` mouse). Mouse data format = DIMOUSESTATE (offsets 0/4/8, 12..15).
- Files: settings in `redace.ini` ([graphics] renderer, mode), `characters.ini`, log `SopwithErrorLog.txt`, all in the
  game folder. The registry (`Software\SmallRockets\`) was never written in our runs.
- Flight model depends on the frame rate: with the same scripted input the plane crashed about 2 s earlier at 240 fps
  than at 60 fps, and at 240 fps the user found the mouse flight controls out of step with the mouse; at 60 fps they
  are right. Default cap: 60.

## Windows 11 with the system DirectDraw

- Menus run at 640x480 with a mode change and a stray title bar / white rectangle top left.
- With the logger build in place (system DirectDraw underneath) the first mission did not finish loading in 90 s
  (loading screen, progress bar not moving). Not yet checked without the logger.

## The port

- Our `ddraw.dll` (wrapper/, from the Boss Rally port): DirectDraw 1/2/4, Direct3D 2/3 (DX5 and DX6 interfaces) on the
  existing CPU pipeline + Direct3D 11 back end. DX6 texture stage 0 is mapped to the D3D5 render states.
- RedAce.exe imports `ddraw.dll`, so Windows loads ours from the game folder; no launcher. In-memory patches only for
  widescreen (below), recognised by the PE time stamp.
- Widescreen: the 3D camera follows the mode's aspect by itself (Hor+). Our mode list adds the monitor's shape at
  480/600/768 lines (3440x1440: 1146x480, 1432x600, 1834x768) and the monitor's size; the 2D HUD has a fixed pixel
  size, so the 480-line wide mode keeps it as large as in 2002. Video Options links: the jumps at 0x40ce53/0x40ce62
  (`75 3f`, `75 30`) become NOPs, so every mode is a link. HTML pages are laid out at 640x480 and stretched over the
  mode with `SetScale(w/640, h/480)` (page object vtable 0x540f38, slot 8 = 0x495810, called every frame that shows a
  page, never in flight). The user wants them full screen, stretched, as the game draws them. Tried and dropped:
  squeezing those frames to a centered 4:3 rect (user: not wide); SetScale(sy, sy) (the page's layout rect stays
  0,0-640,480; the user saw it on screen and called it wrong, not checked further).
- When the game loses the focus it minimizes itself (WM_ACTIVATE handler), and keeps running at a few frames a second.
- 3D drawn at `ceil(shown width / mode width)` times the mode (640x480 on a 1440-line monitor: 1920x1440; 1024x768:
  2048x1536, averaged down).
- Settings: `RedAceRevived.ini` next to the game.

## Tests

`pwsh -File tools/run_test.ps1 -Seconds 40 -FrameShots 1 -Screens 1 -Keys "..."` (see the script header).
Menu clicks (640x480 coordinates), from the start:
`14:MouseTo=320,138 15:Click` (Play), `18:MouseTo=320,174 19:Click` (Start Campaign),
`23:MouseTo=188,413 24:Click` (Travel to the Front), `29:MouseTo=264,357 30:Click` (Fly Mission 1; flight at ~31.5 s).
Options: `320,181`; Video Options inside it: `320,242`. Clicks are in page coordinates (640x480) in any mode.
`-Original` runs with the logger build (system DirectDraw).
`RAW_DUMP_FRAME=t<ms>` dumps the draws of the first frame after <ms>.
