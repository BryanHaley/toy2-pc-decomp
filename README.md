<p align="center">
  <img src="resources/progress.svg" alt="Decompilation progress" width="400">
</p>

<img width="1592" height="943" alt="image" src="https://github.com/user-attachments/assets/c816b879-b80c-4780-983a-b9e96a21c7e7" />

> [!IMPORTANT]
> **This is not a matching build.** This fork builds the decompiled source with a modern compiler (Visual Studio 2022) so the game runs well on Windows 10/11. The resulting `toy2.exe` does **not** match the original 1999 executable byte for byte, so reccmp comparisons and the progress figures do not apply to it.
>
> To work on the decompilation itself (matching functions with Visual C++ 6.0 SP3 and reccmp), use the upstream repository: [woodys-workshop/toy2-pc-decomp](https://github.com/woodys-workshop/toy2-pc-decomp).

## What you need

- Windows 10 or 11
- [Visual Studio 2022](https://visualstudio.microsoft.com/) (Community is fine) with the **Desktop development with C++** workload. It includes the Windows SDK, which has every DirectX 6 header and library the game needs.
- [CMake](https://cmake.org/download/) 3.26 or newer
- Python 3 (optional, for `build.py`)
- An original **Toy Story 2 PC disc**, or an ISO of it. The game data is copyrighted and is never committed to this repository.

## 1. Extract the game data (optional)

You can skip this step: when `toy2.exe` starts without the game data, it asks for the disc, its `setup.exe` or an ISO and copies what it needs into its own folder.

To build with the data already in place instead, run `extract_assets.bat` with your disc drive or ISO. It copies only what the game needs into `game_data\`, which git ignores:

```powershell
.\extract_assets.bat G:\
```

```powershell
.\extract_assets.bat "D:\isos\Toy Story 2.iso"
```

An ISO is mounted and unmounted automatically. You do not need to run the original installer.

| Disc path | Copied to | Contents |
| --- | --- | --- |
| `Setup\Toy2\HD\data` | `game_data\data` | levels, characters, FMV, sound effects |
| `Setup\Toy2\CD\audio`, `rtlibs`, `validate.tta` | `game_data\` | music, cutscenes, CD check file |
| `Setup\Toy2\HD\toy2.exe` | `game_data\original\` | the original executable, for reference only |

## 2. Build

```powershell
python build.py
```

That configures, builds, and launches the game. `--nl` skips the launch, `--bt Debug` picks another configuration, and `--with-assets` copies the data from `game_data\` into `build\game` (off by default). To use CMake directly:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
```

```powershell
cmake --build build --config RelWithDebInfo
```

The game is 32-bit only, so always use `-A Win32`. You can also open the folder in Visual Studio and pick an x86 configuration.

The build assembles a ready-to-play folder in `build\game`:

```
build\game\
  toy2.exe
  DDraw.dll, D3DImm.dll   dgVoodoo2
  dgVoodooCpl.exe         dgVoodoo2 control panel (filtering, antialiasing, ...)
  dgVoodoo.conf           from resources\dgVoodoo.conf
  setup_wallpaper.jpg     from resources\, behind the game data setup screen
  data\  audio\  rtlibs\  validate.tta   from game_data\, only with TOY2_WITH_GAME_DATA
```

### Graphics: dgVoodoo2

Modern Windows emulates old DirectDraw/Direct3D 6 poorly, so the game ships with [dgVoodoo2](https://github.com/dege-diosg/dgVoodoo2), which translates it to Direct3D 11. CMake downloads a pinned release, checks its SHA-256, and copies it next to `toy2.exe`. You don't need to install anything.

| CMake option | Default | Purpose |
| --- | --- | --- |
| `TOY2_DOWNLOAD_DGVOODOO` | `ON` | Download the pinned dgVoodoo2 release at configure time |
| `TOY2_DGVOODOO_DIR` | *(empty)* | Use a local dgVoodoo2 release folder instead of downloading one |
| `TOY2_WITH_GAME_DATA` | `OFF` | Copy the disc data from `TOY2_GAME_DATA_DIR` into the game folder and the package zip |
| `TOY2_GAME_DATA_DIR` | `game_data` | Where `extract_assets.bat` put the disc data |
| `TOY2_PACKAGE_NAME` | `toy2-<git hash>` | Name of the package zip and its top level folder |
| `TOY2_GAME_DIR` | `build/game` | Where the playable folder is assembled |

To update dgVoodoo2, change `TOY2_DGVOODOO_VERSION` and `TOY2_DGVOODOO_SHA256` in `CMakeLists.txt`.

The game owns its window and dgVoodoo2 renders into it (`resources\dgVoodoo.conf` keeps no aspect ratio of dgVoodoo2's own and doesn't capture the mouse). The graphics picker is gone: **Options → Configure gfx** sets the display and the size:

| Setting | |
| --- | --- |
| Display | Borderless fullscreen (the default), fullscreen (a real display mode change) or a resizable window |
| Resolution | Auto, or one of the monitor's 32-bit modes. Auto is the largest 16:9 mode the monitor has in borderless, the monitor's own mode in fullscreen, and the largest 4:3 mode smaller than the monitor in a window |
| Vsync | Off by default |
| FPS limit | 60 by default, down to 30 in steps of 5. The game runs 60 ticks a second, so it can't go higher; below 60 some frames take 2 ticks and the game keeps its speed |

Display and resolution apply on accept. Between borderless and a window at the same size the window changes in place; anything else saves and starts the game again, because it can't rebuild its textures on a new display. Vsync and the FPS limit apply straight away. The command line overrides the display settings until they're next changed in the menu: `--fullscreen` (or `--borderless`), `--exclusive`, `--windowed`, `-w 1920 -h 1080`.

## 3. Package (optional)

```powershell
python build.py --nl --package
```

Or `cmake --build build --config Release --target package_zip`. Either one writes `build\package\toy2-<git hash>.zip`. Players extract it anywhere and run `toy2.exe`; there is no installer. The first time it starts, it asks for their disc, its `setup.exe` or an ISO and copies the game data.

Packages are Release builds, which leave out the debug console and the version stamp in the top left of the screen (Debug and RelWithDebInfo builds show both). The zip is built from a clean copy, so saves and logs from your own test runs are left out, and so are PDBs.

The zip leaves out the copyrighted game data, even if `build\game` has it. To include it, add `--with-assets` (or configure with `-DTOY2_WITH_GAME_DATA=ON`), and share that zip only in ways that respect the copyright.

### Releases

Pushing a version tag builds a package on GitHub Actions and publishes it as a GitHub release (`.github/workflows/release.yml`):

```powershell
git tag v1.0.0
```

```powershell
git push origin v1.0.0
```

The tag must look like `v1.2.3`; anything after the third number is allowed, and a tag with a `-` in it (`v1.2.3-beta`) is marked as a pre-release. The release zip is `toy2-<tag>.zip` and never contains the game data.

## Portable mode

The original game read its install and CD paths from `HKLM\Software\TravellersTalesToyStory2`. That fails without admin rights on modern Windows and is the usual reason a disc install breaks. With `APPLY_FIXES` (on by default, see `src/Common.h`), `toy2.exe` ignores the registry and uses its own folder for everything:

- `<exe folder>\data\` is the install path
- `<exe folder>\` is the CD path (`audio\`, `rtlibs\`, `validate.tta`)
- Saves (`Toy2NN.sav`) go in `<exe folder>\save\`. Saves left next to the exe by older builds are moved there on startup.
- `toy2.cfg` (graphics options), `modern.cfg` (modernization settings) and `toy2.log` are written next to the exe

## Controls

The defaults are modernized (`src/SaveManager.cpp`), and everything can be rebound under **Options → Configure controller**, including the mouse buttons:

| Action | Default |
| --- | --- |
| Move | W A S D (the arrow keys always work too) |
| Jump | Space |
| Jump (alt) (a second jump binding) | none |
| Double jump (FPS movement, with "separate double jump") | none |
| Duck (FPS movement) | Left Ctrl |
| Walk (FPS movement, Half-Life's walk: 0.3 of the speed) | Left Shift |
| Zoom in / out (modern camera) | Wheel up / wheel down |
| Fire | Left mouse |
| Spin attack | Right mouse |
| Visor (first person) | F |
| Lock-on | Q |
| Rotate camera | Delete / Page Down |
| Pause | Escape |

On a controller (Xbox layout): A jumps, B fires and cancels, X spins, Y opens the visor, LB locks on, Start pauses, the left stick or the D-pad moves and the right stick turns the camera. The D-pad and the triggers can be bound too, and controller buttons can be shared between controls (keys and the mouse stay on one). The control configuration works with the controller: up and down to move, A to change, Start to accept.

The mouse wheel can be bound like a button: for bunnyhopping, bind wheel up or down to **jump (alt)** (which takes it off zoom), and each notch is a separate press. Control saves made with the original defaults are reset to these once; saves from the earlier modern defaults keep their bindings, gain the new ones, and have double jump moved off Space, and Left Shift moved from double jump to walk, and get the controller layout above where the controller buttons weren't changed. Enter selects in menus as well as Space (Enter doesn't jump in play).

### Modernization settings

**Options → Modernization settings**, and **Modernization** in the pause menu, hold the new options (both edit the same settings, saved straight away). Each one defaults to the modern behaviour:

| Setting | Modern | Classic / off |
| --- | --- | --- |
| Third person camera | The mouse orbits the camera around Buzz, the zoom controls (the wheel) zoom, the middle button resets the zoom. W always moves away from the camera. | The original follow camera |
| First person aim | In the visor the mouse aims directly, with no turn acceleration or easing. Moving the mouse drops a lock-on. | The original eased aim, keys or stick only |
| Mouse sensitivity | 1 to 20, default 10. Applies to the camera and the visor. | |
| Raw mouse input | Mouse motion from Raw Input: no pointer acceleration, unaffected by the Windows pointer speed | Motion from the Windows cursor, with pointer speed and "Enhance pointer precision" applied |
| Camera collision | The modern camera moves in front of walls and floors, so it can't see outside the level | The camera passes through walls |
| FPS movement | Buzz moves in the visor with Half-Life's player movement (below) | Buzz stands still in the visor, as in the original |
| Start in first person | Off by default. On: levels start, and Buzz respawns, in the visor | |
| Separate double jump | Off by default: with FPS movement, pressing jump again in the air double jumps. On: only the double jump control double jumps, so jump (or a wheel bound to jump (alt)) can bunnyhop without wasting it | |
| Auto jump | On by default. With FPS movement, holding jump jumps again the moment Buzz lands (pogo jumping) | Off: jump has to be let go and pressed again, as in Half-Life |
| Speedometer | Off by default. With FPS movement, the horizontal speed in Half-Life units at the bottom of the visor, like Bunnymod XT's `bxt_hud_speedometer` | |
| Jumpspeed | Off by default. With FPS movement, the horizontal speed at the last takeoff, above the speedometer, flashing green when faster than the jump before and red when slower, like `bxt_hud_jumpspeed` | |
| Visor reflection | The helmet glass is drawn over the visor view | Hidden: only the aim rings and crosshair |
| FPS movement physics | A page of Half-Life's movement settings, in Half-Life units, with "reset to defaults" | |
| ToyStory2Fix options | A page of the options ported from [ToyStory2Fix](https://github.com/cheeseandcereal/ToyStory2Fix) (below) | |

#### ToyStory2Fix options

| Setting | Default | |
| --- | --- | --- |
| Intro videos | Off | The intro videos and title screen at startup |
| Cutscene videos | On | Off skips them, as `NOMPEG` in TOY2.INI |
| Startup volume | 8 | The volume (0 to 10) the game starts at until a save sets its own |
| Uncapped textures | Off | Textures past 256x256 (restart to apply) |
| Wide activation range | Off | At wide aspects, enemies and grapple targets wake up across the whole view. Off keeps the 4:3 range the levels were made for |
| 60 FPS gameplay fixes | On | Things the game sized for 30 updates a second, made to match at 60: discs home as fast, Zurg backs off as fast, enemy coins bounce the same, the Airport and Elevator Hop fans spin up and push the same, and Buzz slides on steep slopes and steps off slopes the same. FPS movement isn't affected. |
| Conveyor belt fix | Off | The Airport conveyor belts push as at 30 FPS (off by default, as in ToyStory2Fix) |
| Invert visor aim | Off | On: the original visor keys and stick, where up looks down |
| Right stick camera | On | The controller's right stick turns the camera |
| Cancel opens quit menu | Off | In the pause menu, cancel opens the short "continue / exit game" menu. Off: cancel on the pause menu continues |

#### FPS movement

With FPS movement on, the visor works like a Half-Life player: the mouse looks (this wants modern first person aim), WASD moves, jump jumps, duck ducks, and the visor opens in mid-air without stopping Buzz. The movement code is ported from Half-Life's `pm_shared.c` (`src/Modern/FpsMovement.cpp`): friction, edge friction, ground and air acceleration, the jump, ducking and swimming. Bunnyhopping, air strafing, wall strafing, surfing, sharking and ducktapping all come out of it. It always steps at a fixed rate (100 times a second by default, like `fps_max 100`), whatever frame rate the game runs at, so it behaves the same everywhere.

Toy 2's own moves still work in the visor: the double jump (up to "double jump height" above where the jump left the ground), the spin, the ground slam, ziplines, poles, swinging, ledge grabs and pushing boxes (look at the box and walk into it). While one of them is moving Buzz the original code runs, and the Half-Life movement carries on from his velocity afterwards. Being hit no longer closes the visor (dying still does), and Buzz's first person arm and body aren't drawn while he's doing something he can't shoot during: spinning, climbing poles, riding ziplines, hanging from ledges, ground slams, pushing, swinging, rocket boots and slides.

A cutscene that closes the visor (a tutorial block, someone talking, a token) opens it again when it's over.

FPS movement physics, with Half-Life's defaults (1 Half-Life unit is 192 Toy 2 units, which puts the eyes 64 units up, as in Half-Life):

| Setting | Default | |
| --- | --- | --- |
| gravity | 800 | `sv_gravity` |
| accelerate / airaccelerate | 10 / 10 | `sv_accelerate`, `sv_airaccelerate` (airaccelerate is what air strafing gains from; water uses accelerate, as Half-Life does) |
| friction / edgefriction / stopspeed | 4 / 2 / 100 | `sv_friction`, `edgefriction`, `sv_stopspeed` |
| maxspeed / maxvelocity | 320 / 2000 | `sv_maxspeed`, `sv_maxvelocity` |
| forwardspeed / sidespeed | 400 / 400 | `cl_forwardspeed`, `cl_sidespeed` |
| jump height | 100 | Toy 2's jump; Half-Life's is a fixed 45, too low for the stairs Buzz jumps |
| double jump height | 142 | Toy 2's double jump |
| physics fps | 100 | The rate the movement is stepped at |
| slippery slope angle | 60 | Floors steeper than this many degrees aren't ground: you slide down them, or surf. 60 is where Toy 2's third person stops counting a floor as ground; Half-Life's is a fixed 45.6 |

Collision is still Buzz's (a sphere, not Half-Life's box), so edges and corners feel a little different, ducking lowers the view but doesn't make Buzz shorter, and there is no jumping out of water onto a ledge.

While the game has focus the cursor is hidden and kept inside the window.

## Differences from the upstream build

- Modern MSVC (C++17, static CRT) and Windows SDK headers instead of VC6 SP3 and the DirectX 6.1 SDK
- `DirectInputCreateA` is resolved from `dinput.dll` at runtime (`src/Compat/DInputShim.cpp`), because the Windows SDK only ships `dinput8.lib`
- Portable install paths (above)
- Mouse support (Raw Input), modern default controls, Enter in menus and the modernization settings (above)
- The window message loop handles every waiting message each frame instead of one
- ToyStory2Fix's fixes (above, and its leak and loading fixes): the widescreen display, texture seams, sound buffer and renderer leaks, the leftover token and coin tallies, the stuck Airport and Tarmac Trouble state on re-entering, and the disc check finding the data folders
- Joystick buttons are read from the joystick state directly; the original reads them by overrunning another array, which only works with VC6's memory layout
- The `// FUNCTION: TOY2 0x...` annotations, `reccmp-project.yml` and `decomp_utils.py` are kept for reference and for syncing with upstream. They are not meaningful for this build.
