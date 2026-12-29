// The side of the program for players on Windows and Android, see game_module.h. It stands in for the generated code:
// it loads the game library when the player's computer or phone has made it, and is the setup program until then.

#include "game_module.h"

#include <fstream>
#include <iterator>
#include <string>

#include <rex/kernel/recompiled_module.h>
#include <rex/platform.h>
#include <rex/platform/dynlib.h>

#if REX_PLATFORM_WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include "generated/default/condemned_funcs.h"
#include "package.h"

namespace condemned {
namespace {

#if REX_PLATFORM_WIN32
constexpr const char* kLibrary = "game.dll";
HMODULE g_library = nullptr;

HMODULE Open(const std::filesystem::path& file) { return LoadLibraryW(file.c_str()); }
void* Find(const char* name) { return reinterpret_cast<void*>(GetProcAddress(g_library, name)); }
#else
constexpr const char* kLibrary = "libgame.so";
void* g_library = nullptr;

void* Open(const std::filesystem::path& file) { return dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL); }
void* Find(const char* name) { return dlsym(g_library, name); }
#endif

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
  const std::string version = GetPackageVersion();
  if (version.empty() || version != ReadText(package->program / "version")) {
    return;
  }
  g_library = Open(package->program / kLibrary);
  if (!g_library) {
    return;
  }
  auto* game = static_cast<GameModule*>(Find(kGameModuleSymbol));
  if (!game || game->image_size != sizeof(rex::ppc::PPCImage)) {
    return;
  }
#define CONDEMNED_CONNECT(name) game->replacement_##name = name;
  CONDEMNED_REPLACED_FUNCTIONS(CONDEMNED_CONNECT)
#undef CONDEMNED_CONNECT
  g_game = game;
}

rex::ppc::PPCImage GetImage() {
  rex::ppc::PPCImage image = *g_game->image;
#if REX_PLATFORM_WIN32
  // Not the function of the library: the two compilers have different standard libraries.
  image.recompiled_code = [] { return rex::platform::FindImageSection(g_library, "rexguest"); };
#endif
  return image;
}

}  // namespace
}  // namespace condemned

extern "C" bool condemned_is_setup_program() {
  return condemned::g_game == nullptr;
}

rex::kernel::RecompiledModule& GetRecompiledModule() {
  // Android starts the systems again in the same process after the game is made.
  if (!condemned::g_game) {
    condemned::Load();
  }
  if (!condemned::g_game) {
    static rex::kernel::RecompiledModule nothing("condemned", condemned::kNoImage);
    return nothing;
  }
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
