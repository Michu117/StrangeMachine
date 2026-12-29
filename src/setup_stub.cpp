// Stands in for the generated game in the setup program, see game_build.h. Nothing here is ever called:
// it only has to link.

#include <cstdlib>

#include <rex/kernel/recompiled_module.h>
#include <rex/ppc/context.h>
#include <rex/ppc/image.h>

#include "game_module.h"

extern "C" bool condemned_is_setup_program() {
  return true;
}

namespace {
constexpr PPCFuncMapping kNoFunctions[] = {{0, nullptr}};
constexpr rex::ppc::PPCImage kNoImage{
    .code_base = 0x82170000,
    .code_size = 0x1000,
    .image_base = 0x82000000,
    .image_size = 0x1000,
    .func_mappings = kNoFunctions,
};
}  // namespace

rex::kernel::RecompiledModule& GetRecompiledModule() {
  static rex::kernel::RecompiledModule module("condemned", kNoImage);
  return module;
}

#define NO_FUNCTION(name) \
  extern "C" void name(PPCContext& __restrict, u8*) { std::abort(); }

// The functions of the game that our code calls or replaces. The linker names one that is missing in the list.
#define NO_ORIGINAL(name) NO_FUNCTION(__imp__##name)
CONDEMNED_REPLACED_FUNCTIONS(NO_ORIGINAL)
CONDEMNED_CALLED_FUNCTIONS(NO_FUNCTION)
