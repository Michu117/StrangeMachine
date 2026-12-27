// Stands in for the generated game in the setup program, see game_build.h. Nothing here is ever called:
// it only has to link.

#include <cstdlib>

#include <rex/kernel/recompiled_module.h>
#include <rex/ppc/context.h>
#include <rex/ppc/image.h>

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

// The functions of the game that our code calls or replaces. The linker names one that is missing.
NO_FUNCTION(__imp__sub_821D9AD8)
NO_FUNCTION(__imp__sub_826BB5E0)
NO_FUNCTION(__imp__sub_826BB640)
NO_FUNCTION(__imp__sub_826CA558)
NO_FUNCTION(__imp__sub_828F8DE0)
NO_FUNCTION(__imp__sub_8292D758)
NO_FUNCTION(__imp__sub_8295A730)
NO_FUNCTION(__imp__sub_829789E8)
NO_FUNCTION(__imp__sub_82997E30)
NO_FUNCTION(__imp__sub_82B5A670)
NO_FUNCTION(__imp__sub_82C86208)
NO_FUNCTION(sub_82C7F340)
NO_FUNCTION(sub_82C7F3E8)
NO_FUNCTION(sub_82C8CE08)
NO_FUNCTION(sub_82C8D140)
NO_FUNCTION(sub_82C8EF28)
NO_FUNCTION(sub_82C92918)
