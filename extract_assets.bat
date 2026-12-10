@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Copies the game data needed to run toy2 from an original Toy Story 2 PC disc.
rem
rem Usage:
rem   extract_assets.bat G:\                      (mounted disc or drive letter)
rem   extract_assets.bat "D:\isos\Toy Story 2.iso"  (ISO image, mounted and unmounted automatically)
rem   extract_assets.bat G:\ C:\somewhere\else      (optional output folder, default: game_data next to this script)
rem
rem Result (game_data is gitignored):
rem   game_data\data\          HD install data (levels, characters, FMV, sfx, ...)
rem   game_data\audio\         CD music
rem   game_data\rtlibs\        CD cutscenes
rem   game_data\validate.tta   CD check file
rem   game_data\original\toy2.exe   original 1999 executable, kept for reference only

if "%~1"=="" (
    echo Usage: %~nx0 ^<disc drive or .iso file^> [output folder]
    exit /b 1
)

set "SOURCE=%~1"
set "OUTPUT=%~2"
if "%OUTPUT%"=="" set "OUTPUT=%~dp0game_data"

set "ISO_MOUNTED="

if /i "%~x1"==".iso" (
    if not exist "%SOURCE%" (
        echo ISO not found: %SOURCE%
        exit /b 1
    )

    set "ISO_PATH=%SOURCE%"
    echo Mounting %SOURCE%
    for /f "usebackq delims=" %%D in (`powershell -NoProfile -Command "$img = Mount-DiskImage -ImagePath (Resolve-Path -LiteralPath $env:SOURCE) -PassThru; ($img | Get-Volume).DriveLetter"`) do set "DRIVE=%%D"

    if "!DRIVE!"=="" (
        echo Failed to mount %SOURCE%
        exit /b 1
    )

    set "ISO_MOUNTED=1"
    set "SOURCE=!DRIVE!:\"
)

rem Accept "G", "G:", "G:\" (stray quotes and trailing backslashes are trimmed)
set "SOURCE=%SOURCE:"=%"
:trim_slash
if "%SOURCE:~-1%"=="\" set "SOURCE=%SOURCE:~0,-1%" & goto :trim_slash
if "%SOURCE:~1%"=="" set "SOURCE=%SOURCE%:"
set "SOURCE=%SOURCE%\"

set "GAME=%SOURCE%Setup\Toy2"

if not exist "%GAME%\HD\data\" (
    echo Could not find "%GAME%\HD\data". Is this a Toy Story 2 PC disc?
    set "RESULT=1"
    goto :cleanup
)

if not exist "%GAME%\CD\validate.tta" (
    echo Could not find "%GAME%\CD\validate.tta". Is this a Toy Story 2 PC disc?
    set "RESULT=1"
    goto :cleanup
)

echo Copying game data from %GAME% to %OUTPUT%

rem robocopy: /A-:R clears the read-only flag every file on a CD has, exit codes below 8 are success
robocopy "%GAME%\HD\data" "%OUTPUT%\data" /E /A-:R /NFL /NDL /NJH /NJS /NP
if errorlevel 8 goto :copy_failed

robocopy "%GAME%\CD" "%OUTPUT%" /E /A-:R /NFL /NDL /NJH /NJS /NP
if errorlevel 8 goto :copy_failed

robocopy "%GAME%\HD" "%OUTPUT%\original" toy2.exe /A-:R /NFL /NDL /NJH /NJS /NP
if errorlevel 8 goto :copy_failed

echo.
echo Done. Build with:  python build.py
set "RESULT=0"
goto :cleanup

:copy_failed
echo Copy failed.
set "RESULT=1"

:cleanup
if defined ISO_MOUNTED (
    echo Unmounting %~1
    powershell -NoProfile -Command "Dismount-DiskImage -ImagePath (Resolve-Path -LiteralPath $env:ISO_PATH)" >nul
)
exit /b %RESULT%
