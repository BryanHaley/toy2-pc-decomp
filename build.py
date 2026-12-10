import sys
sys.dont_write_bytecode = True

import os
import subprocess
import argparse

# Constants
PROJECT_NAME = "toy2"
BUILD_FOLDER = "build"

def track_process(command, custom_name=""):
    proc = subprocess.Popen(
        command,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True
    )

    name = command[0] if custom_name == "" else custom_name

    for line in proc.stdout:
        print(f"[{name}]: {line.strip()}")

    proc.wait()
    if proc.returncode != 0:
        raise subprocess.CalledProcessError(proc.returncode, command)


GENERATOR = "Visual Studio 17 2022"


def configure(build_type, with_game_data=False):
    # Visual Studio generators find MSVC on their own, no developer prompt or vcvars needed.
    # -A Win32: the game is 32-bit only.
    track_process([
        'cmake',
        '-S', '.',
        '-B', BUILD_FOLDER,
        '-G', GENERATOR,
        '-A', 'Win32',
        f'-DCMAKE_BUILD_TYPE={build_type}',
        f'-DTOY2_WITH_GAME_DATA={"ON" if with_game_data else "OFF"}'
    ])


def get_executable_path():
    # CMakeLists.txt assembles a playable folder (exe, dgVoodoo2, game data) in build/game
    return os.path.join(BUILD_FOLDER, "game", f"{PROJECT_NAME}.exe")


def run_build(launch_app, build_type, package=False, with_game_data=False):
    print(f"[build]: Running build for {PROJECT_NAME} with type {build_type}")

    configure(build_type, with_game_data)
    track_process(['cmake', '--build', BUILD_FOLDER, '--config', build_type, '--parallel'])

    if package:
        track_process(['cmake', '--build', BUILD_FOLDER, '--config', build_type, '--target', 'package_zip'])

    if launch_app:
        exe_path = os.path.abspath(get_executable_path())
        print(f"----------------- Starting {PROJECT_NAME} -----------------")
        subprocess.run([exe_path], cwd=os.path.dirname(exe_path))


def check_executable_size(build_test_type):
    exe_path = get_executable_path()

    # Remove old executable
    if os.path.exists(exe_path):
        os.remove(exe_path)

    # Run a fresh build
    run_build(launch_app=False, build_type=build_test_type)

    # Measure size
    size_bytes = os.path.getsize(exe_path)
    size_kb = size_bytes / 1024
    size_mb = size_bytes / (1024 * 1024)
    print(f"[size]: Executable is {size_kb:.2f} KB ({size_mb:.2f} MB)")


def build_tools(app, build_type):
    # we want to use clang for toy2 tools
    os.environ['CC'] = 'clang'
    os.environ['CXX'] = 'clang++'

    TOOLS_BUILD_FOLDER = f"{BUILD_FOLDER}//build_tools"

    os.makedirs(TOOLS_BUILD_FOLDER, exist_ok=True)
    os.chdir(TOOLS_BUILD_FOLDER)

    build_arguments = [
        'cmake',
        '-G', 'Ninja',
        f'-DCMAKE_BUILD_TYPE={build_type}',
        '-Wno-dev',
        '../../tools'
    ]

    track_process(build_arguments)
    track_process(['ninja'])

def main():
    parser = argparse.ArgumentParser(
        description=f"Build script for {PROJECT_NAME} using CMake and Visual Studio 2022."
    )
    parser.add_argument("--nl", action="store_true", help="Don't launch the app after build")
    parser.add_argument("--cs", action="store_true", help="Check executable size after build")
    parser.add_argument("--package", action="store_true", help="Also build a zip of the playable game in build/package")
    parser.add_argument(
        "--with-assets",
        action="store_true",
        help="Copy the game data from game_data (see extract_assets.bat) into build/game and the zip. "
             "Off by default: the game asks for the disc or an ISO when it starts"
    )

    parser.add_argument(
        "--tools", 
        action="store_true",
        help="Build and launch the Toy2 tools",
    )

    parser.add_argument(
        "--bt",
        choices=["Debug", "Release", "RelWithDebInfo", "MinSizeRel"],
        default=None,
        help="CMake build type (default: RelWithDebInfo, or Release with --package)"
    )

    args = parser.parse_args()

    # Packages are for players: Release has no debug console or version stamp
    if args.bt is None:
        args.bt = "Release" if args.package else "RelWithDebInfo"

    # Paths are relative to the repository root
    os.chdir(os.path.dirname(os.path.abspath(__file__)))

    if args.tools:
        build_tools(args.tools, args.bt)
        return

    if args.cs:
        check_executable_size(build_test_type=args.bt)
    else:
        run_build(launch_app=not args.nl, build_type=args.bt, package=args.package, with_game_data=args.with_assets)


if __name__ == "__main__":
    main()
