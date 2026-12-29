// The size at which the game draws.

#include "render_size.h"

#include <atomic>

#include <rex/memory.h>
#include <rex/ppc/hook.h>

#include "generated/default/condemned_funcs.h"

namespace condemned {
namespace {

std::atomic<u32> g_width{kOriginalWidth};
std::atomic<u32> g_height{kOriginalHeight};

}  // namespace

void SetRenderSize(i32 width, i32 height) {
  g_width = static_cast<u32>(width);
  g_height = static_cast<u32>(height);
}

}  // namespace condemned

// Adds a video mode (width, height, format) to a list. The renderer fills its list with one mode
// when it starts, and everything else in the game takes the size from there.
REX_DETOUR(sub_82282FA0, u32, (u32 list, rex::memory::MappedPtr<rex::be_u32> mode)) {
  if (mode[0] == u32{condemned::kOriginalWidth} && mode[1] == u32{condemned::kOriginalHeight}) {
    mode[0] = condemned::g_width.load();
    mode[1] = condemned::g_height.load();
  }
  return original(list, mode);
}

namespace {

// The video mode that the game is starting with, only inside the function below.
thread_local rex::memory::MappedPtr<rex::be_u32> t_mode;
constexpr u32 kModeWidth = 132 / sizeof(u32);
constexpr u32 kModeHeight = 136 / sizeof(u32);

}  // namespace

// Start of the game's client. It writes 1280x720 into the video mode that it was given.
REX_DETOUR(sub_828E2F20, u32,
           (u32 client, rex::memory::MappedPtr<rex::be_u32> mode, u32 a, u32 b, u32 c, u32 d)) {
  t_mode = mode;
  const u32 result = original(client, mode, a, b, c, d);
  t_mode = {};
  return result;
}

// The first call after that, before anything reads the mode.
REX_DETOUR(sub_8299FA20, u32, (u32 object)) {
  if (t_mode) {
    t_mode[kModeWidth] = condemned::g_width.load();
    t_mode[kModeHeight] = condemned::g_height.load();
  }
  return original(object);
}
