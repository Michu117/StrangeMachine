// The side of the program for Windows players, see game_module.h. It stands in for the generated code:
// it loads the game library when the player's computer has made it, and is the setup program until then.

#include "game_module.h"

#include <fstream>
#include <iterator>
#include <string>

#include <windows.h>

#include <rex/kernel/recompiled_module.h>
#include <rex/platform/dynlib.h>

#include "generated/default/condemned_funcs.h"
#include "package.h"

namespace condemned {
namespace {

HMODULE g_library = nullptr;
GameModule* g_game = nullptr;

constexpr PPCFuncMapping kNoFunctions[] = {{0, nullptr}};
constexpr rex::ppc::PPCImage kNoImage{
    .code_base = 0x82170000,
    .code_size = 0x1000,
    .image_base = 0x82000000,
    .image_size = 0x1000,
    .func_mappings = kNoFunctions,
};

std::string ReadText(const std::filesystem::path& file) {
  std::ifstream in(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), {}};
}

void Load() {
  const auto package = GetPackage();
  if (!package) {
    return;
  }
  // A new version of the package makes the game again: the library belongs to one version of our code.
  const std::string version = ReadText(package->kit / "version");
  std::error_code ec;
  if (version.empty() || version != ReadText(package->program / "version") ||
      !std::filesystem::exists(package->program.parent_path() / "game" / "default.xex", ec)) {
    return;
  }
  g_library = LoadLibraryW((package->program / "game.dll").c_str());
  if (!g_library) {
    return;
  }
  auto* game = reinterpret_cast<GameModule*>(GetProcAddress(g_library, kGameModuleSymbol));
  if (!game || game->image_size != sizeof(rex::ppc::PPCImage)) {
    return;
  }
#define CONDEMNED_CONNECT(name) game->replacement_##name = name;
  CONDEMNED_REPLACED_FUNCTIONS(CONDEMNED_CONNECT)
#undef CONDEMNED_CONNECT
  g_game = game;
}

rex::ppc::PPCImage GetImage() {
  Load();
  if (!g_game) {
    return kNoImage;
  }
  rex::ppc::PPCImage image = *g_game->image;
  // Not the function of the library: the two compilers have different standard libraries.
  image.recompiled_code = [] { return rex::platform::FindImageSection(g_library, "rexguest"); };
  return image;
}

}  // namespace
}  // namespace condemned

extern "C" bool condemned_is_setup_program() {
  return condemned::g_game == nullptr;
}

rex::kernel::RecompiledModule& GetRecompiledModule() {
  static rex::kernel::RecompiledModule module("condemned", condemned::GetImage());
  return module;
}

#define CONDEMNED_ORIGINAL(name)                                               \
  extern "C" void __imp__##name(PPCContext& __restrict context, u8* base) {    \
    [[clang::musttail]] return condemned::g_game->original_##name(context, base); \
  }
CONDEMNED_REPLACED_FUNCTIONS(CONDEMNED_ORIGINAL)

#define CONDEMNED_CALL(name)                                                 \
  extern "C" void name(PPCContext& __restrict context, u8* base) {           \
    [[clang::musttail]] return condemned::g_game->called_##name(context, base); \
  }
CONDEMNED_CALLED_FUNCTIONS(CONDEMNED_CALL)
