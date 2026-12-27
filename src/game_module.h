// The game as a library apart from the program, which the player's computer makes from their disc.
//
// The program holds only our code and is built with the libraries of Microsoft. The library holds only
// the generated code and is built with a free toolchain, so everything between the two is plain data
// and functions with C names. src/game_module_dll.cpp is the side of the library,
// src/game_module_host.cpp the side of the program.

#pragma once

#include <cstddef>

#include <rex/ppc/context.h>
#include <rex/ppc/image.h>
#include <rex/types.h>

// The functions of the game that our code replaces (REX_DETOUR) and those that it only calls (REX_IMPORT).
// A missing one fails the link of the program.
#define CONDEMNED_REPLACED_FUNCTIONS(X) \
  X(sub_821D9AD8)                       \
  X(sub_826BB5E0)                       \
  X(sub_826BB640)                       \
  X(sub_826CA558)                       \
  X(sub_828F8DE0)                       \
  X(sub_8292D758)                       \
  X(sub_8295A730)                       \
  X(sub_829789E8)                       \
  X(sub_82997E30)                       \
  X(sub_82B5A670)                       \
  X(sub_82C86208)
#define CONDEMNED_CALLED_FUNCTIONS(X) \
  X(sub_82C7F340)                     \
  X(sub_82C7F3E8)                     \
  X(sub_82C8CE08)                     \
  X(sub_82C8D140)                     \
  X(sub_82C8EF28)                     \
  X(sub_82C92918)

namespace condemned {

struct GameModule {
  size_t image_size;  // Of PPCImage, to notice two versions of the SDK.
  const rex::ppc::PPCImage* image;
#define CONDEMNED_FIELD(name) PPCFunc* original_##name; PPCFunc* replacement_##name;
  CONDEMNED_REPLACED_FUNCTIONS(CONDEMNED_FIELD)
#undef CONDEMNED_FIELD
#define CONDEMNED_FIELD(name) PPCFunc* called_##name;
  CONDEMNED_CALLED_FUNCTIONS(CONDEMNED_FIELD)
#undef CONDEMNED_FIELD
};

constexpr const char* kGameModuleSymbol = "condemned_game_module";

}  // namespace condemned
