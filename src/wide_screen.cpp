// Pictures wider than 16:9.

#include "wide_screen.h"

#include <atomic>
#include <chrono>
#include <cmath>

#include <rex/memory.h>
#include <rex/ppc/hook.h>

#include "generated/default/condemned_funcs.h"

namespace condemned {
namespace {

using Clock = std::chrono::steady_clock;

std::atomic<f32> g_scale{1.0f};
std::atomic<Clock::rep> g_last_camera{0};
// The camera behind the main menu keeps its shape.
thread_local bool t_in_interface = false;

}  // namespace

void SetScreenShape(const ScreenShape& shape) { g_scale = shape.scale; }

bool IsShowingLevel() {
  const Clock::duration last{g_last_camera.load(std::memory_order_relaxed)};
  return Clock::now().time_since_epoch() - last < std::chrono::milliseconds(250);
}

}  // namespace condemned

// Gives the horizontal and vertical angle of a camera, in radians, for its vertical angle and a
// scale. Every camera of the game uses it. The scale multiplies the angle and not the width of the
// view, so it cannot be used for the shape of the screen.
REX_DETOUR(sub_828F8DE0, u32,
           (rex::memory::MappedPtr<rex::be_f32> angles, u32 screen, f32 vertical, f32 scale)) {
  const u32 result = original(angles, screen, vertical, scale);
  const f32 wide = condemned::g_scale.load(std::memory_order_relaxed);
  if (wide != 1.0f && !condemned::t_in_interface) {
    angles[0] = 2 * std::atan(std::tan(f32(angles[0]) / 2) * wide);
  }
  return result;
}

// Sets up the interface and its camera.
REX_DETOUR(sub_829789E8, u32, (u32 interface)) {
  condemned::t_in_interface = true;
  const u32 result = original(interface);
  condemned::t_in_interface = false;
  return result;
}

// Update of the camera of a level in every mode, once per frame.
REX_DETOUR(sub_82997E30, void, (u32 camera)) {
  condemned::g_last_camera.store(condemned::Clock::now().time_since_epoch().count(),
                                 std::memory_order_relaxed);
  original(camera);
}
