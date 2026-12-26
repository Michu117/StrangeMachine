// One line per frame: microseconds since the log was opened, and 1 during play or 0 in
// menus and loading. tools/lab/frames.py reads it.

#include "frame_log.h"

#include <chrono>
#include <cstdio>
#include <mutex>

#include <rex/ppc/hook.h>

#include "generated/default/condemned_funcs.h"
#include "mouse_look.h"

namespace condemned {
namespace {

std::mutex g_mutex;
std::FILE* g_file = nullptr;
std::chrono::steady_clock::time_point g_start;

void LogFrame() {
  std::lock_guard lock(g_mutex);
  if (g_file) {
    const auto elapsed = std::chrono::steady_clock::now() - g_start;
    std::fprintf(g_file, "%lld %d\n",
                 static_cast<long long>(
                     std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count()),
                 IsPlaying() ? 1 : 0);
  }
}

}  // namespace

void OpenFrameLog(const std::string& path) {
  if (path.empty()) {
    return;
  }
  std::lock_guard lock(g_mutex);
  g_file = std::fopen(path.c_str(), "w");
  g_start = std::chrono::steady_clock::now();
}

void CloseFrameLog() {
  std::lock_guard lock(g_mutex);
  if (g_file) {
    std::fclose(g_file);
    g_file = nullptr;
  }
}

}  // namespace condemned

// The Direct3D present of the game, the only caller of VdSwap.
REX_DETOUR(sub_826CA558, u32, (u32 a, u32 b, u32 c, u32 d, u32 e, u32 f)) {
  condemned::LogFrame();
  return original(a, b, c, d, e, f);
}
