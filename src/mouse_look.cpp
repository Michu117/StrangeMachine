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
  if (stale || !settings->mouse_look.Get()) {
    return;
  }
  const f64 scale = settings->mouse_sensitivity.Get() * kRadiansPerCount;
  t_pitch = static_cast<f32>(motion.dy * scale);
  t_yaw = static_cast<f32>(motion.dx * scale);
}

}  // namespace

rex::Result<void> SetPcControlDefaults(rex::SettingsRegistry& settings) {
  // From ProfileDatabase\Defaults.Gamdb00p of the PC version, through the button
  // that has the same action in the Xbox version. Leaning (Q, E) has no button.
  // Arrows, Enter, Backspace and Escape are for the menus.
  static constexpr std::pair<const char*, const char*> kDefaults[] = {
      {"hid.mnk_mode", "true"},
      {"hid.keybind_lstick_up", "W"},
      {"hid.keybind_lstick_down", "S"},
      {"hid.keybind_lstick_left", "A"},
      {"hid.keybind_lstick_right", "D"},
      {"hid.keybind_right_trigger", "LMB"},      // Fire
      {"hid.keybind_left_trigger", "RMB"},       // Block
      {"hid.keybind_left_shoulder", "MMB"},      // Taser
      {"hid.keybind_right_shoulder", "Tab"},     // Toggle melee
      {"hid.keybind_rstick_press", "Space"},     // Kick
      {"hid.keybind_lstick_press", "Shift"},     // Run
      {"hid.keybind_a", "E,Return"},             // Activate
      {"hid.keybind_b", "F,Backspace"},          // Flashlight
      {"hid.keybind_x", "T"},                    // Tools
      {"hid.keybind_y", "R"},                    // Ammo check
      {"hid.keybind_dpad_up", "1,Up"},           // Finishing moves
      {"hid.keybind_dpad_right", "2,Right"},
      {"hid.keybind_dpad_down", "3,Down"},
      {"hid.keybind_dpad_left", "4,Left"},
      {"hid.keybind_start", "Escape"},
      {"hid.keybind_back", "Z"},
      {"hid.keybind_rstick_up", ""},
      {"hid.keybind_rstick_down", ""},
      {"hid.keybind_rstick_left", ""},
      {"hid.keybind_rstick_right", ""},
  };
  for (const auto& [name, value] : kDefaults) {
    if (auto result = settings.SetText(rex::SettingLayer::kTitle, name, value); !result) {
      return result;
    }
  }
  return {};
}

void AttachMouseLook(rex::hid::IInputSystem* input, const ControlSettings* settings) {
  g_settings.store(settings, std::memory_order_release);
  g_input.store(input, std::memory_order_release);
}

rex::hid::IInputSystem* AttachedInput() {
  return g_input.load(std::memory_order_acquire);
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
