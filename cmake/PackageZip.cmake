# Builds a zip of the playable game folder. Run through the package_zip target, which passes:
#   GAME_DIR      the assembled game folder (build/game)
#   PACKAGE_DIR   where the zip is written
#   PACKAGE_NAME  zip name and the top level folder inside it

foreach(var GAME_DIR PACKAGE_DIR PACKAGE_NAME)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "${var} is not set")
    endif()
endforeach()

if(NOT EXISTS "${GAME_DIR}/toy2.exe")
    message(FATAL_ERROR "${GAME_DIR}/toy2.exe is missing. Build before packaging.")
endif()

# Without the disc's data the zip is just the game: it asks for the disc or an ISO when it starts
set(with_game_data TRUE)

foreach(game_data validate.tta data audio rtlibs)
    if(NOT EXISTS "${GAME_DIR}/${game_data}")
        set(with_game_data FALSE)
    endif()
endforeach()

if(NOT EXISTS "${GAME_DIR}/DDraw.dll")
    message(WARNING "Packaging without dgVoodoo2, the game may not display correctly on Windows 10/11")
endif()

set(staging "${PACKAGE_DIR}/${PACKAGE_NAME}")
file(REMOVE_RECURSE "${staging}")
file(MAKE_DIRECTORY "${staging}")

# Only what the game needs: no PDBs, saves (Toy2NN.sav), toy2.cfg, toy2.log or toy2.err from local test runs
if(with_game_data)
    file(COPY "${GAME_DIR}/data" "${GAME_DIR}/audio" "${GAME_DIR}/rtlibs" "${GAME_DIR}/validate.tta" DESTINATION "${staging}")
else()
    message(STATUS "Packaging without the game data: the game will ask for the disc or an ISO")
endif()

foreach(file toy2.exe DDraw.dll D3DImm.dll dgVoodoo.conf dgVoodooCpl.exe setup_wallpaper.jpg)
    if(EXISTS "${GAME_DIR}/${file}")
        file(COPY "${GAME_DIR}/${file}" DESTINATION "${staging}")
    endif()
endforeach()

set(zip "${PACKAGE_DIR}/${PACKAGE_NAME}.zip")
file(REMOVE "${zip}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E tar cf "${zip}" --format=zip "${PACKAGE_NAME}"
    WORKING_DIRECTORY "${PACKAGE_DIR}"
    RESULT_VARIABLE result
)

if(NOT result EQUAL 0)
    message(FATAL_ERROR "Failed to create ${zip}")
endif()

file(REMOVE_RECURSE "${staging}")
message(STATUS "Wrote ${zip}")
