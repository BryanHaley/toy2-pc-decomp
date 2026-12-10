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

## 1. Extract the game data

Run `extract_assets.bat` with your disc drive or ISO. It copies only what the game needs into `game_data\`, which git ignores:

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

That configures, builds, and launches the game. `--nl` skips the launch and `--bt Debug` picks another configuration. To use CMake directly:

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
  dgVoodooCpl.exe         dgVoodoo2 control panel (resolution, filtering, windowed mode, ...)
  dgVoodoo.conf           from resources\dgVoodoo.conf
  data\  audio\  rtlibs\  validate.tta   from game_data\
```

### Graphics: dgVoodoo2

Modern Windows emulates old DirectDraw/Direct3D 6 poorly, so the game ships with [dgVoodoo2](https://github.com/dege-diosg/dgVoodoo2), which translates it to Direct3D 11. CMake downloads a pinned release, checks its SHA-256, and copies it next to `toy2.exe`. You don't need to install anything.

| CMake option | Default | Purpose |
| --- | --- | --- |
| `TOY2_DOWNLOAD_DGVOODOO` | `ON` | Download the pinned dgVoodoo2 release at configure time |
| `TOY2_DGVOODOO_DIR` | *(empty)* | Use a local dgVoodoo2 release folder instead of downloading one |
| `TOY2_GAME_DATA_DIR` | `game_data` | Where `extract_assets.bat` put the disc data |
| `TOY2_GAME_DIR` | `build/game` | Where the playable folder is assembled |

To update dgVoodoo2, change `TOY2_DGVOODOO_VERSION` and `TOY2_DGVOODOO_SHA256` in `CMakeLists.txt`.

## 3. Package (optional)

```powershell
python build.py --nl --package
```

Or `cmake --build build --config RelWithDebInfo --target package_zip`. Either one writes `build\package\toy2-<git hash>.zip`. Players extract it anywhere and run `toy2.exe`; there is no installer.

The zip is built from a clean copy, so saves and logs from your own test runs are left out, and so are PDBs. It contains the copyrighted game data, so share it only in ways that respect that.

## Portable mode

The original game read its install and CD paths from `HKLM\Software\TravellersTalesToyStory2`. That fails without admin rights on modern Windows and is the usual reason a disc install breaks. With `APPLY_FIXES` (on by default, see `src/Common.h`), `toy2.exe` ignores the registry and uses its own folder for everything:

- `<exe folder>\data\` is the install path
- `<exe folder>\` is the CD path (`audio\`, `rtlibs\`, `validate.tta`)
- Saves (`Toy2NN.sav`), `toy2.cfg` and `toy2.log` are written next to the exe

## Differences from the upstream build

- Modern MSVC (C++17, static CRT) and Windows SDK headers instead of VC6 SP3 and the DirectX 6.1 SDK
- `DirectInputCreateA` is resolved from `dinput.dll` at runtime (`src/Compat/DInputShim.cpp`), because the Windows SDK only ships `dinput8.lib`
- Portable install paths (above)
- The `// FUNCTION: TOY2 0x...` annotations, `reccmp-project.yml` and `decomp_utils.py` are kept for reference and for syncing with upstream. They are not meaningful for this build.
