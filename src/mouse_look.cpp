// Mouse look and the PC control layout.
//
// The Xbox build kept the mouse path of the PC version. The camera update adds
// the "Pitch" and "Yaw" commands to the stick rotation, with no speed limit,
// but nothing on the console feeds them. The detours below do.

#include "mouse_look.h"

#include <atomic>
#include <chrono>
#include <utility>

#include <rex/ppc/hook.h>

#include "touch_controls.h"
#include "generated/default/condemned_funcs.h"

namespace condemned {
namespace {

using Clock = std::chrono::steady_clock;

constexpr u32 kCommandPitch = 11;
constexpr u32 kCommandYaw = 12;

// Rotation for one count of mouse motion at sensitivity 1, in radians.
constexpr f64 kRadiansPerCount = 0.0012;

// Motion older than this was made in a menu or a cutscene and is dropped.
constexpr auto kMaxGap = std::chrono::milliseconds(250);

std::atomic<rex::hid::IInputSystem*> g_input{nullptr};
std::atomic<const ControlSettings*> g_settings{nullptr};
std::atomic<Clock::rep> g_last_update{0};

// Used by the thread that updates the camera only.
thread_local bool t_in_camera = false;
thread_local f32 t_pitch = 0.0f;
thread_local f32 t_yaw = 0.0f;

void BeginCameraUpdate() {
  t_in_camera = true;
  t_pitch = 0.0f;
  t_yaw = 0.0f;
  const bool stale = !IsPlaying();
  g_last_update.store(Clock::now().time_since_epoch().count(), std::memory_order_relaxed);
  auto* input = g_input.load(std::memory_order_acquire);
  const auto* settings = g_settings.load(std::memory_order_acquire);
  if (!input || !settings) {
    return;
  }
  const auto motion = input->TakeMotion();
  const auto [touch_yaw, touch_pitch] = touch::TakeLook();
  if (touch::IsActive()) {
    // The motion of the mouse is that of the first finger, whatever it does.
    if (!stale) {
      const f32 speed = static_cast<f32>(settings->touch_sensitivity.Get());
      t_yaw = touch_yaw * speed;
      t_pitch = touch_pitch * speed;
    }
    return;
  }
  if (stale || !settings->mouse_look.Get()) {
    return;
  }
  const f64 scale = settings->mouse_sensitivity.Get() * kRadiansPerCount;
  t_pitch = static_cast<f32>(motion.dy * scale);
  t_yaw = static_cast<f32>(motion.dx * scale);
}

}  // namespace

void AttachMouseLook(rex::hid::IInputSystem* input, const ControlSettings* settings) {
  g_settings.store(settings, std::memory_order_release);
  g_input.store(input, std::memory_order_release);
}

rex::hid::IInputSystem* AttachedInput() {
  return g_input.load(std::memory_order_acquire);
}

const ControlSettings* AttachedSettings() {
  return g_settings.load(std::memory_order_acquire);
}

bool IsPlaying() {
  const Clock::duration last{g_last_update.load(std::memory_order_relaxed)};
  return Clock::now().time_since_epoch() - last < kMaxGap;
}

}  // namespace condemned

// Camera rotation update, once per frame during play.
REX_DETOUR(sub_8295A730, void, (u32 camera)) {
  condemned::BeginCameraUpdate();
  original(camera);
  condemned::t_in_camera = false;
}

// Value of an analog command.
REX_DETOUR(sub_8292D758, f32, (u32 bindings, u32 command)) {
  const f32 value = original(bindings, command);
  if (!condemned::t_in_camera) {
    return value;
  }
  if (command == condemned::kCommandPitch) {
    return value + condemned::t_pitch;
  }
  if (command == condemned::kCommandYaw) {
    return value + condemned::t_yaw;
  }
  return value;
}
