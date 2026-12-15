cmake_minimum_required(VERSION 3.26.0)

set(PROJECT_NAME "toy2decomp")

cmake_policy(SET CMP0091 NEW)

if(NOT DEFINED CMAKE_BUILD_TYPE AND NOT DEFINED ENV{CMAKE_BUILD_TYPE})
    set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING "Build configuration")
endif()

project(${PROJECT_NAME} C CXX RC)

# The game is 32-bit only (inline asm, DirectX 6 interfaces, pointer-sized struct layouts)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "toy2 must be built as 32-bit x86. Use the 'Visual Studio 17 2022' generator with -A Win32, or an x86 developer prompt.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/external/include)

# The git hash is shown on screen. Version.h is only rewritten when the hash changes, so it won't rebuild everything
set(TOY2_GIT_HASH "unknown")
find_package(Git QUIET)

if(GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE TOY2_GIT_HASH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    execute_process(
        COMMAND ${GIT_EXECUTABLE} status --porcelain --untracked-files=no
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE TOY2_GIT_STATUS
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if(TOY2_GIT_STATUS)
        set(TOY2_GIT_HASH "${TOY2_GIT_HASH}-dirty")
    endif()
endif()

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/src/Version.h.in ${CMAKE_BINARY_DIR}/generated/Version.h @ONLY)
include_directories(${CMAKE_BINARY_DIR}/generated)

# Static CRT so the EXE runs without the VC++ redistributable installed
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Toy2 Sources
set(TOY2_SOURCES
    src/SinCosLUT.inc
    src/LibraryMSVC.h

    src/Logger.cpp
    src/Logger.h

    src/FileUtils.h
    src/FileUtils.cpp

    src/Nullsub.cpp
    src/Nullsub.h

    src/Common.h
    src/Numerics.h
    src/Numerics.cpp

    src/DrawingDevice.h
    src/DrawingDevice.cpp

    src/ModeSelect.cpp
    src/ModeSelect.h

    src/Random.h
    src/Random.cpp

    src/SoftwareRenderer.cpp
    src/SoftwareRenderer.h

    src/SaveManager.cpp
    src/SaveManager.h

    src/InputTypes.h
    src/InputManager.h
    src/InputManager.cpp

    src/CharacterLoader.h
    src/CharacterLoader.cpp

    src/RawLoader.cpp
    src/RawLoader.h

    # Toy2
    src/Toy2/LevelSelect.cpp
    src/Toy2/LevelSelect.h
    src/Toy2/Toy2.cpp
    src/Toy2/Toy2.h
    src/Toy2/D3DApp.cpp
    src/Toy2/D3DApp.h
    src/Toy2/D3DAppTypes.h
    src/Toy2/Buzz.cpp
    src/Toy2/Buzz.h
    src/Toy2/Actor.cpp
    src/Toy2/Actor.h
    src/Toy2/Levels.cpp
    src/Toy2/Levels.h
    src/Toy2/Collision.h
    src/Toy2/Collision.cpp
    src/Toy2/Collectables.cpp
    src/Toy2/Collectables.h
    src/Toy2/MainMenu.cpp
    src/Toy2/MainMenu.h
    src/Toy2/Animation.h
    src/Toy2/Animation.cpp
    src/Toy2/Weather.cpp
    src/Toy2/Weather.h
    src/Toy2/Sector.cpp
    src/Toy2/Sector.h
    src/Toy2/KiteTail.cpp
    src/Toy2/KiteTail.h
    src/Toy2/Camera.cpp
    src/Toy2/Camera.h
    src/Toy2/CreatureBehaviour.cpp
    src/Toy2/CreatureBehaviour.h
    src/Toy2/Cutscene.cpp
    src/Toy2/Cutscene.h
    src/Toy2/Dialogue.cpp
    src/Toy2/Dialogue.h
    src/Toy2/Gadget.cpp
    src/Toy2/Gadget.h
    src/Toy2/Level.cpp
    src/Toy2/Level.h
    src/Toy2/Lighting.cpp
    src/Toy2/Lighting.h
    src/Toy2/MoveableObject.cpp
    src/Toy2/MoveableObject.h
    src/Toy2/Particles.cpp
    src/Toy2/Particles.h
    src/Toy2/Platform.cpp
    src/Toy2/Platform.h
    src/Toy2/Portal.cpp
    src/Toy2/Portal.h
    src/Toy2/Shadow.cpp
    src/Toy2/Shadow.h

    # Toy2/Levels
    src/Toy2/Levels/AirportInfiltration.cpp
    src/Toy2/Levels/AirportInfiltration.h
    src/Toy2/Levels/AlleysAndGullies.cpp
    src/Toy2/Levels/AlleysAndGullies.h
    src/Toy2/Levels/AlsPenthouse.cpp
    src/Toy2/Levels/AlsPenthouse.h
    src/Toy2/Levels/AlsSpaceLand.cpp
    src/Toy2/Levels/AlsSpaceLand.h
    src/Toy2/Levels/AlsToyBarn.cpp
    src/Toy2/Levels/AlsToyBarn.h
    src/Toy2/Levels/AndysHouse.cpp
    src/Toy2/Levels/AndysHouse.h
    src/Toy2/Levels/AndysNeighborhood.cpp
    src/Toy2/Levels/AndysNeighborhood.h
    src/Toy2/Levels/BarnEncounter.cpp
    src/Toy2/Levels/BarnEncounter.h
    src/Toy2/Levels/BombsAway.cpp
    src/Toy2/Levels/BombsAway.h
    src/Toy2/Levels/ConstructionYard.cpp
    src/Toy2/Levels/ConstructionYard.h
    src/Toy2/Levels/ElevatorHop.cpp
    src/Toy2/Levels/ElevatorHop.h
    src/Toy2/Levels/EvilEmperorZurg.cpp
    src/Toy2/Levels/EvilEmperorZurg.h
    src/Toy2/Levels/FinalShowdown.cpp
    src/Toy2/Levels/FinalShowdown.h
    src/Toy2/Levels/SlimeTime.cpp
    src/Toy2/Levels/SlimeTime.h
    src/Toy2/Levels/TarmacTrouble.cpp
    src/Toy2/Levels/TarmacTrouble.h

    # Nu3D
    src/Nu3D/Creature.h
    src/Nu3D/Link.h
    src/Nu3D/Link.cpp
    src/Nu3D/Material.h
    src/Nu3D/Material.cpp
    src/Nu3D/Nu3D.h
    src/Nu3D/Nu3D.cpp
    src/Nu3D/BmpDataNode.h
    src/Nu3D/BmpDataNode.cpp
    src/Nu3D/Patch.h
    src/Nu3D/Patch.cpp
    src/Nu3D/Portal.h
    src/Nu3D/Portal.cpp
    src/Nu3D/Primitive.h
    src/Nu3D/Primitive.cpp
    src/Nu3D/Sprite.h
    src/Nu3D/Viewport.h
    src/Nu3D/Viewport.cpp
    src/Nu3D/Font.h
    src/Nu3D/Font.cpp
    src/Nu3D/Light.cpp
    src/Nu3D/Light.h
    src/Nu3D/Camera.cpp
    src/Nu3D/Camera.h
    src/Nu3D/Particles.h
    src/Nu3D/Particles.cpp
    src/Nu3D/Math.cpp
    src/Nu3D/Math.h
    src/Nu3D/Scene.cpp
    src/Nu3D/Scene.h
    src/Nu3D/Collision.cpp
    src/Nu3D/Collision.h
    src/Nu3D/Creature.cpp
    src/Nu3D/FMV.cpp
    src/Nu3D/FMV.h

    # Renderer
    src/Renderer/Renderer.h
    src/Renderer/Renderer.cpp
    src/Renderer/ApplyFixes.h
    src/Renderer/ApplyFixes.cpp
    src/Renderer/RenderType.h
    src/Renderer/Sprite.h
    src/Renderer/Sprite.cpp
    src/Renderer/RenderQueue.cpp
    src/Renderer/RenderQueue.h
    src/Renderer/RenderDraw.cpp
    src/Renderer/Effects.cpp
    src/Renderer/Effects.h
    src/Renderer/Shadows.cpp
    src/Renderer/Shadows.h
    src/Renderer/SpriteSheets.cpp
    src/Renderer/SpriteSheets.h
    src/Renderer/Glue.cpp
    src/Renderer/Glue.h
    src/Renderer/LensFlare.cpp
    src/Renderer/LensFlare.h

    # NGNLoader
    src/NGNLoader/NGNLoader.cpp
    src/NGNLoader/NGNLoader.h
    src/NGNLoader/NGNTypes.h
    src/NGNLoader/ObjectLoad.cpp
    src/NGNLoader/ObjectLoad.h
    src/NGNLoader/NGNImage.cpp

    # AudioManager
    src/AudioManager/AudioManager.cpp
    src/AudioManager/AudioManager.h

    # Compat (modern Windows SDK glue, not in the original game)
    src/Compat/DInputShim.cpp
    src/Compat/CrashHandler.cpp
    src/Compat/CrashHandler.h
    src/Modern/ModernSettings.cpp
    src/Modern/FpsMovement.cpp
    src/Modern/Display.cpp
    src/Modern/TextureReplacements.cpp
    src/Modern/TextureReplacements.h
)

# Game data setup screen (not in the original game): shown when the disc's data isn't next to toy2.exe, it copies it
# from the disc or an ISO. Dear ImGui with a software renderer, AirGuanZ's imgui-filebrowser and lib9660 for ISOs, all
# git submodules. A library of its own, so it builds with standard C++ flags instead of the game's.
set(TOY2_IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/submodules/imgui")
set(TOY2_FILEBROWSER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/submodules/imgui-filebrowser")
set(TOY2_LIB9660_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/submodules/lib9660")

foreach(submodule_file "${TOY2_IMGUI_DIR}/imgui.cpp" "${TOY2_FILEBROWSER_DIR}/imfilebrowser.h" "${TOY2_LIB9660_DIR}/lib9660.c")
    if(NOT EXISTS "${submodule_file}")
        message(FATAL_ERROR "${submodule_file} is missing. Run: git submodule update --init")
    endif()
endforeach()

add_library(toy2setup STATIC
    ${TOY2_IMGUI_DIR}/imgui.cpp
    ${TOY2_IMGUI_DIR}/imgui_draw.cpp
    ${TOY2_IMGUI_DIR}/imgui_tables.cpp
    ${TOY2_IMGUI_DIR}/imgui_widgets.cpp
    ${TOY2_IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${TOY2_LIB9660_DIR}/lib9660.c

    src/Setup/GameDataSetup.h
    src/Setup/GameDataSetup.cpp
    src/Setup/GameDataCopy.h
    src/Setup/GameDataCopy.cpp
    src/Setup/ImGuiSoftware.h
    src/Setup/ImGuiSoftware.cpp
)

target_include_directories(toy2setup PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${TOY2_IMGUI_DIR}
    ${TOY2_IMGUI_DIR}/backends
    ${TOY2_FILEBROWSER_DIR}
    ${TOY2_LIB9660_DIR}
)

target_compile_definitions(toy2setup PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(toy2setup PRIVATE /W3 /EHsc /utf-8 /MP $<$<COMPILE_LANGUAGE:C>:/std:c11>)
target_link_libraries(toy2setup PUBLIC windowscodecs ole32 shell32)

# Build the game
add_executable(toy2decomp WIN32 
    ${TOY2_SOURCES}
    resources/toy2.rc
)

# DirectX 6 era headers and import libraries ship with the Windows 10/11 SDK
target_compile_definitions(toy2decomp PRIVATE
    DIRECT3D_VERSION=0x0600
    DIRECTINPUT_VERSION=0x0600
    DIRECTSOUND_VERSION=0x0600
    _CRT_SECURE_NO_WARNINGS
    _CRT_NONSTDC_NO_WARNINGS
    # The debug console and the version stamp in the top left: not in Release, what gets packaged
    $<$<CONFIG:Debug,RelWithDebInfo>:TOY2_DEV_BUILD>
)

target_compile_options(toy2decomp PRIVATE /W3 /EHsc /permissive /Zc:forScope- /MP)

# The original is a fixed-base EXE that assumes it can't be relocated; ASLR/SAFESEH/DEP stay off to keep 1999-era behaviour
target_link_options(toy2decomp PRIVATE /SAFESEH:NO /DYNAMICBASE:NO /LARGEADDRESSAWARE)

target_link_libraries(toy2decomp PRIVATE
    ddraw
    dxguid
    winmm
    dinput8 # only for the c_dfDIKeyboard/c_dfDIJoystick data formats, see src/Compat/DInputShim.cpp
    dsound
    amstrmid
    toy2setup
)

set_target_properties(toy2decomp PROPERTIES OUTPUT_NAME "toy2")

# ---------------------------------------------------------------------------------------------------------------------
# Playable game folder
#
# The game is portable: toy2.exe looks for everything in its own folder (see FileUtils::ValidateInstall), so the build
# assembles a ready to run folder at ${TOY2_GAME_DIR}:
#
#   toy2.exe                 this build
#   DDraw.dll, D3DImm.dll    dgVoodoo2 (DirectDraw/Direct3D 6 -> Direct3D 11), downloaded at configure time
#   dgVoodooCpl.exe          dgVoodoo2 control panel
#   dgVoodoo.conf            resources/dgVoodoo.conf
#   setup_wallpaper.jpg      resources/setup_wallpaper.jpg, behind the game data setup screen
#   data\                    HD data from the disc   \
#   audio\, rtlibs\          CD data from the disc    > only with TOY2_WITH_GAME_DATA: from TOY2_GAME_DATA_DIR,
#   validate.tta             CD check file           /  filled in by extract_assets.bat
#
# Without the game data, toy2.exe asks for the disc, its setup.exe or an ISO when it starts and copies the data itself.
# ---------------------------------------------------------------------------------------------------------------------

set(TOY2_GAME_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/game_data" CACHE PATH "Game data extracted from the disc by extract_assets.bat")
set(TOY2_GAME_DIR "${CMAKE_BINARY_DIR}/game" CACHE PATH "Where the playable game folder is assembled")
option(TOY2_WITH_GAME_DATA "Copy the game data from TOY2_GAME_DATA_DIR into the game folder and the package zip" OFF)

# Put the EXE straight into the game folder, without the per-config subfolder of multi-config generators
set_target_properties(toy2decomp PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<1:${TOY2_GAME_DIR}>")

# Game data
if(NOT TOY2_WITH_GAME_DATA)
    message(STATUS "TOY2_WITH_GAME_DATA is off: toy2.exe will ask for the disc or an ISO when it starts")
elseif(EXISTS "${TOY2_GAME_DATA_DIR}/data" AND EXISTS "${TOY2_GAME_DATA_DIR}/validate.tta")
    add_custom_target(toy2_game_data ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${TOY2_GAME_DATA_DIR}/data" "${TOY2_GAME_DIR}/data"
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${TOY2_GAME_DATA_DIR}/audio" "${TOY2_GAME_DIR}/audio"
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${TOY2_GAME_DATA_DIR}/rtlibs" "${TOY2_GAME_DIR}/rtlibs"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TOY2_GAME_DATA_DIR}/validate.tta" "${TOY2_GAME_DIR}/validate.tta"
        COMMENT "Copying game data into ${TOY2_GAME_DIR}"
        VERBATIM
    )
    add_dependencies(toy2decomp toy2_game_data)
else()
    message(WARNING "TOY2_WITH_GAME_DATA is on but there is no game data in ${TOY2_GAME_DATA_DIR}: run extract_assets.bat, then re-run CMake")
endif()

# dgVoodoo2 (https://github.com/dege-diosg/dgVoodoo2) translates DirectDraw/Direct3D 6 to Direct3D 11.
# A pinned release is downloaded at configure time and verified by hash. To use another copy, point
# TOY2_DGVOODOO_DIR at an extracted release (MS/x86/DDraw.dll) or a flat folder with DDraw.dll and D3DImm.dll.
set(TOY2_DGVOODOO_VERSION "2.87.6")
set(TOY2_DGVOODOO_SHA256 "9afa493396feec7108f42a2d97661eef96bbaac5addf0dfb5cfbc3001cd76a0a")
set(TOY2_DGVOODOO_DIR "" CACHE PATH "Optional local dgVoodoo2 release folder, used instead of downloading one")
option(TOY2_DOWNLOAD_DGVOODOO "Download dgVoodoo2 ${TOY2_DGVOODOO_VERSION} when TOY2_DGVOODOO_DIR is not set" ON)

if(NOT TOY2_DGVOODOO_DIR AND TOY2_DOWNLOAD_DGVOODOO)
    string(REPLACE "." "_" dgvoodoo_file_version "${TOY2_DGVOODOO_VERSION}")
    set(dgvoodoo_zip "${CMAKE_BINARY_DIR}/_deps/dgVoodoo${dgvoodoo_file_version}.zip")
    set(TOY2_DGVOODOO_DIR "${CMAKE_BINARY_DIR}/_deps/dgvoodoo-${TOY2_DGVOODOO_VERSION}")

    if(NOT EXISTS "${TOY2_DGVOODOO_DIR}/MS/x86/DDraw.dll")
        message(STATUS "Downloading dgVoodoo2 ${TOY2_DGVOODOO_VERSION}")
        file(DOWNLOAD
            "https://github.com/dege-diosg/dgVoodoo2/releases/download/${TOY2_DGVOODOO_VERSION}/dgVoodoo${dgvoodoo_file_version}.zip"
            "${dgvoodoo_zip}"
            EXPECTED_HASH SHA256=${TOY2_DGVOODOO_SHA256}
            TLS_VERIFY ON
            STATUS download_status
        )
        list(GET download_status 0 download_code)

        if(download_code EQUAL 0)
            file(ARCHIVE_EXTRACT INPUT "${dgvoodoo_zip}" DESTINATION "${TOY2_DGVOODOO_DIR}")
        else()
            message(WARNING "Downloading dgVoodoo2 failed: ${download_status}")
        endif()
    endif()
endif()

set(TOY2_DGVOODOO_DLL_DIR "")
foreach(candidate "${TOY2_DGVOODOO_DIR}/MS/x86" "${TOY2_DGVOODOO_DIR}")
    if(TOY2_DGVOODOO_DIR AND NOT TOY2_DGVOODOO_DLL_DIR AND EXISTS "${candidate}/DDraw.dll" AND EXISTS "${candidate}/D3DImm.dll")
        set(TOY2_DGVOODOO_DLL_DIR "${candidate}")
    endif()
endforeach()

if(TOY2_DGVOODOO_DLL_DIR)
    message(STATUS "Using dgVoodoo2 from ${TOY2_DGVOODOO_DLL_DIR}")

    set(dgvoodoo_files "${TOY2_DGVOODOO_DLL_DIR}/DDraw.dll" "${TOY2_DGVOODOO_DLL_DIR}/D3DImm.dll")

    # The control panel lets players change resolution, filtering, etc. without editing dgVoodoo.conf
    if(EXISTS "${TOY2_DGVOODOO_DIR}/dgVoodooCpl.exe")
        list(APPEND dgvoodoo_files "${TOY2_DGVOODOO_DIR}/dgVoodooCpl.exe")
    endif()

    add_custom_command(TARGET toy2decomp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${dgvoodoo_files} "${TOY2_GAME_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/resources/dgVoodoo.conf" "${TOY2_GAME_DIR}"
        VERBATIM
    )
else()
    message(WARNING "dgVoodoo2 is not available, the game will use the system DirectDraw, which is unreliable on Windows 10/11. "
                    "Enable TOY2_DOWNLOAD_DGVOODOO or set TOY2_DGVOODOO_DIR to an extracted dgVoodoo2 release.")
endif()

# The game data setup screen's wallpaper, loaded from next to toy2.exe
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/setup_wallpaper.jpg")
    add_custom_command(TARGET toy2decomp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/resources/setup_wallpaper.jpg" "${TOY2_GAME_DIR}"
        VERBATIM
    )
endif()

# Optional: a zip people can extract and play. Built from a clean copy, so saves/logs from test runs never end up in it.
# It has the game data only with TOY2_WITH_GAME_DATA. The release workflow sets TOY2_PACKAGE_NAME to toy2-<tag>.
#   cmake --build build --config Release --target package_zip
set(TOY2_PACKAGE_NAME "" CACHE STRING "Name of the package zip and its top level folder (default: toy2-<git hash>)")

if(TOY2_PACKAGE_NAME)
    set(toy2_package_name "${TOY2_PACKAGE_NAME}")
else()
    set(toy2_package_name "toy2-${TOY2_GIT_HASH}")
endif()

add_custom_target(package_zip
    COMMAND ${CMAKE_COMMAND}
        -DGAME_DIR=${TOY2_GAME_DIR}
        -DPACKAGE_DIR=${CMAKE_BINARY_DIR}/package
        -DPACKAGE_NAME=${toy2_package_name}
        -DWITH_GAME_DATA=${TOY2_WITH_GAME_DATA}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/PackageZip.cmake
    DEPENDS toy2decomp
    COMMENT "Packaging the game into ${CMAKE_BINARY_DIR}/package"
    VERBATIM
)
