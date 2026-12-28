// The side of the game library, see game_module.h. Built with the generated code.

#include "condemned_init.h"

#include "../../src/game_module.h"

#define CONDEMNED_DECLARE(name)                           \
  extern "C" PPCFunc __imp__##name;                       \
  extern "C" PPCFunc name;
CONDEMNED_REPLACED_FUNCTIONS(CONDEMNED_DECLARE)
CONDEMNED_CALLED_FUNCTIONS(CONDEMNED_DECLARE)

// The program fills in the replacements before the game runs.
#if defined(_WIN32)
#define CONDEMNED_EXPORT __declspec(dllexport)
#else
#define CONDEMNED_EXPORT __attribute__((visibility("default"), used))
#endif
extern "C" CONDEMNED_EXPORT constinit condemned::GameModule condemned_game_module{
    .image_size = sizeof(rex::ppc::PPCImage),
    .image = &kPPCImageConfig,
#define CONDEMNED_VALUE(name) .original_##name = __imp__##name, .replacement_##name = nullptr,
    CONDEMNED_REPLACED_FUNCTIONS(CONDEMNED_VALUE)
#undef CONDEMNED_VALUE
#define CONDEMNED_VALUE(name) .called_##name = name,
    CONDEMNED_CALLED_FUNCTIONS(CONDEMNED_VALUE)
#undef CONDEMNED_VALUE
};

// The generated code calls these names, which are weak there.
#define CONDEMNED_REPLACE(name)                                                      \
  extern "C" void name(PPCContext& __restrict context, u8* base) {                   \
    [[clang::musttail]] return condemned_game_module.replacement_##name(context, base); \
  }
CONDEMNED_REPLACED_FUNCTIONS(CONDEMNED_REPLACE)

#if defined(_WIN32)
// The program makes the module object itself. The generated function that would is never called.
#define CONDEMNED_UNUSED(name, symbol) extern "C" { [[gnu::used]] void* name __asm__(symbol) = nullptr; }
CONDEMNED_UNUSED(g_unused_constructor,
                 "__imp__ZN3rex6kernel16RecompiledModuleC1ENSt3__117basic_string_viewIcNS2_11char_"
                 "traitsIcEEEERKNS_3ppc8PPCImageE")
CONDEMNED_UNUSED(g_unused_destructor, "__imp__ZN3rex6kernel16RecompiledModuleD1Ev")
CONDEMNED_UNUSED(g_unused_section,
                 "__imp__ZN3rex8platform16FindImageSectionEPKvNSt3__117basic_string_viewIcNS3_11char_"
                 "traitsIcEEEE")
#endif
