cmake_minimum_required(VERSION 3.20)
project(MonoRealm LANGUAGES CXX VERSION 0.3.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(local.cmake OPTIONAL)

# --- ventty dependency ---
include(FetchContent)
FetchContent_Declare(ventty
    GIT_REPOSITORY https://github.com/0xf07ce/ventty.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
)
set(VENTTY_BUILD_GFX      ON  CACHE BOOL "" FORCE)
set(VENTTY_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(VENTTY_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(ventty)

add_executable(MonoRealm
    src/world/DungeonMap.cpp
    src/world/DungeonGen.cpp
    src/world/OverworldMap.cpp
    src/world/Fov.cpp
    src/actor/Enemy.cpp
    src/actor/Npc.cpp
    src/Game.cpp
    src/main.cpp
)
target_link_libraries(MonoRealm PRIVATE ventty_gfx)

# --- Release: macOS app bundle / Debug: plain executable ---
if (CMAKE_BUILD_TYPE STREQUAL "Release")
    set_target_properties(MonoRealm PROPERTIES MACOSX_BUNDLE TRUE)

    set(MONOREALM_ICON "${CMAKE_CURRENT_SOURCE_DIR}/platform/macos/MonoRealm.icns")
    set_source_files_properties(${MONOREALM_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
    target_sources(MonoRealm PRIVATE ${MONOREALM_ICON})

    set_target_properties(MonoRealm PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME          "MonoRealm"
        MACOSX_BUNDLE_GUI_IDENTIFIER       "studio.ventty.MonoRealm"
        MACOSX_BUNDLE_BUNDLE_VERSION       "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE            "MonoRealm.icns"
        MACOSX_BUNDLE_INFO_PLIST           "${CMAKE_CURRENT_SOURCE_DIR}/platform/macos/Info.plist.in"
    )

    # SDL_GetBasePath() returns Contents/Resources/ in a macOS bundle.
    add_custom_command(TARGET MonoRealm POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_BUNDLE_CONTENT_DIR:MonoRealm>/Resources/assets"
    )
else ()
    # Plain executable: copy assets next to the binary.
    add_custom_command(TARGET MonoRealm POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:MonoRealm>/assets"
    )
endif ()
