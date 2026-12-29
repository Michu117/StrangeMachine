# condemned - ReXGlue Recompiled Project
#
# The SDK package provides rexglue_project and the rexglue_setup_* functions.

cmake_minimum_required(VERSION 3.25)
project(condemned LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (REXSDK_DIR)
  add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
else ()
  find_package(rexglue 0.16.0 REQUIRED CONFIG)
endif ()
# A build for Windows on Linux generates the code with the tool of the Linux package.
if (CMAKE_CROSSCOMPILING AND REXGLUE_HOST_TOOL)
  set_target_properties(rex::rexglue PROPERTIES IMPORTED_LOCATION "${REXGLUE_HOST_TOOL}"
                                                IMPORTED_LOCATION_RELEASE "${REXGLUE_HOST_TOOL}")
endif ()
rexglue_project(condemned OUTPUT_DIR generated/default)

# Host sources. src/main.cpp stays on the executable.
set(CONDEMNED_HOST_SOURCES src/condemned_hooks.cpp src/frame_log.cpp src/game_build.cpp src/game_install.cpp src/graphics_card.cpp src/game_config.cpp src/wide_screen.cpp src/key_bindings.cpp src/launcher.cpp src/launcher_art.cpp src/menu_input.cpp src/menu_overlay.cpp src/mouse_look.cpp src/pad_navigation.cpp src/player_name.cpp src/progress_backup.cpp src/render_size.cpp src/save_fix.cpp src/screen_copies.cpp src/screen_effect.cpp src/system_name.cpp src/text.cpp src/away.cpp src/touch_controls.cpp src/touch_icons.cpp src/xui.cpp)

if (WIN32)
  list(APPEND CONDEMNED_HOST_SOURCES src/game_build_windows.cpp src/package_windows.cpp src/windows_process.cpp)
endif ()

if (ANDROID)
  list(APPEND CONDEMNED_HOST_SOURCES src/game_build_android.cpp src/package_android.cpp)
endif ()

option(CONDEMNED_LAB_COMMANDS "Send commands from CONDEMNED_COMMANDS to the level, for tests" OFF)
if (CONDEMNED_LAB_COMMANDS)
  list(APPEND CONDEMNED_HOST_SOURCES src/lab_commands.cpp)
endif ()

# OBJECT and never STATIC, an archive drops the REX_EXPORT symbols.
add_library(condemned_common OBJECT ${CONDEMNED_HOST_SOURCES})
if (WIN32)
  target_link_libraries(condemned_common PUBLIC dxgi)  # Lists the graphics cards.
endif ()
rexglue_setup_host_library(condemned_common)
if (ANDROID)
  target_link_libraries(condemned_common PUBLIC SDL3::SDL3)  # The fingers on the screen.
endif ()

# The launcher lists the graphics cards. The SDK checkout has the headers, not its package.
find_path(VULKAN_HEADERS_DIR vulkan/vulkan.h REQUIRED
  HINTS "${CMAKE_SOURCE_DIR}/refs/rexglue-sdk/thirdparty/Vulkan-Headers/include")
target_include_directories(condemned_common SYSTEM PRIVATE "${VULKAN_HEADERS_DIR}")

if (ANDROID)
  add_library(condemned SHARED src/main.cpp)  # The activity of the app loads it.
elseif (WIN32)
  add_executable(condemned WIN32 src/main.cpp)
else ()
  add_executable(condemned src/main.cpp)
endif ()

rexglue_setup_target(condemned)
target_link_libraries(condemned PRIVATE condemned_common)

# Clang for ARM64 needs many minutes for the generated registration, see tools/android/register_table.py.
if (ANDROID)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(CONDEMNED_REGISTER "${CMAKE_SOURCE_DIR}/generated/default/condemned_register.cpp")
  set(CONDEMNED_TABLE "${CMAKE_BINARY_DIR}/condemned_register_table.cpp")
  add_custom_command(OUTPUT "${CONDEMNED_TABLE}"
    COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/android/register_table.py" "${CONDEMNED_REGISTER}"
            "${CONDEMNED_TABLE}"
    DEPENDS "${CONDEMNED_REGISTER}" "${CMAKE_SOURCE_DIR}/tools/android/register_table.py" VERBATIM)
  set_source_files_properties("${CONDEMNED_REGISTER}" PROPERTIES HEADER_FILE_ONLY ON)
  target_sources(condemned_recompiled PRIVATE "${CONDEMNED_TABLE}")
  target_include_directories(condemned_recompiled PRIVATE "${CMAKE_SOURCE_DIR}/generated/default")
endif ()

# An app with the compiled game inside, only for tests on our own phone and never for a release.
if (ANDROID)
  rexglue_add_android_apk(condemned-test TARGET condemned PACKAGE io.github.michu117.strangemachine
                          LABEL "Strange Machine")
endif ()

# The program for players. It has no code of the game, which it makes on the phone as a library. tools/android/package.sh
# makes the app.
if (ANDROID)
  add_library(strange-machine SHARED EXCLUDE_FROM_ALL src/main.cpp src/game_module_host.cpp)
  target_include_directories(strange-machine PRIVATE "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/src"
                                                     "${CMAKE_SOURCE_DIR}/generated/default")
  target_link_libraries(strange-machine PRIVATE condemned_common rex::sdk)
  rexglue_apply_target_settings(strange-machine)
endif ()

# The launcher without the game, for a package that makes the game from the player's disc.
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_executable(condemned-setup EXCLUDE_FROM_ALL src/main.cpp src/setup_stub.cpp)
  target_include_directories(condemned-setup PRIVATE "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/src"
                                                     "${CMAKE_SOURCE_DIR}/generated/default")
  target_link_libraries(condemned-setup PRIVATE condemned_common rex::sdk)
  rexglue_apply_target_settings(condemned-setup)
  rexglue_link_host_allocator(condemned-setup)
  set_target_properties(condemned-setup PROPERTIES BUILD_WITH_INSTALL_RPATH ON INSTALL_RPATH "$ORIGIN")
  add_dependencies(condemned-setup condemned)  # For the SDK libraries beside it.
endif ()

# The program for Windows players. It has no code of the game, which it makes on their computer as a library.
if (WIN32)
  enable_language(RC)
  add_executable(strange-machine WIN32 EXCLUDE_FROM_ALL src/main.cpp src/game_module_host.cpp
                                       src/windows/strange_machine.rc)
  target_include_directories(strange-machine PRIVATE "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/src"
                                                     "${CMAKE_SOURCE_DIR}/generated/default")
  target_link_libraries(strange-machine PRIVATE condemned_common rex::sdk)
  rexglue_apply_target_settings(strange-machine)
  rexglue_link_host_allocator(strange-machine)
  set_target_properties(strange-machine PROPERTIES OUTPUT_NAME strange-machine)
endif ()

# cmake --build ... --target condemned-backup-test, see tools/lab/backup-test.sh
if (NOT ANDROID)
  add_executable(condemned-backup-test EXCLUDE_FROM_ALL tools/lab/backup_test.cpp src/progress_backup.cpp)
  target_include_directories(condemned-backup-test PRIVATE src)
  rexglue_setup_host_library(condemned-backup-test)
endif ()
