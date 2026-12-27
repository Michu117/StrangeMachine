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
rexglue_project(condemned OUTPUT_DIR generated/default)

# Host sources. src/main.cpp stays on the executable.
set(CONDEMNED_HOST_SOURCES src/condemned_hooks.cpp src/frame_log.cpp src/game_install.cpp src/graphics_card.cpp src/frame_rate.cpp src/key_bindings.cpp src/launcher.cpp src/launcher_art.cpp src/menu_input.cpp src/menu_overlay.cpp src/mouse_look.cpp src/save_fix.cpp src/text.cpp src/xui.cpp)

# OBJECT and never STATIC, an archive drops the REX_EXPORT symbols.
add_library(condemned_common OBJECT ${CONDEMNED_HOST_SOURCES})
rexglue_setup_host_library(condemned_common)

# The launcher lists the graphics cards. The SDK checkout has the headers, not its package.
find_path(VULKAN_HEADERS_DIR vulkan/vulkan.h REQUIRED
  HINTS "${CMAKE_SOURCE_DIR}/refs/rexglue-sdk/thirdparty/Vulkan-Headers/include")
target_include_directories(condemned_common SYSTEM PRIVATE "${VULKAN_HEADERS_DIR}")

if (WIN32)
  add_executable(condemned WIN32 src/main.cpp)
else ()
  add_executable(condemned src/main.cpp)
endif ()

rexglue_setup_target(condemned)
target_link_libraries(condemned PRIVATE condemned_common)
