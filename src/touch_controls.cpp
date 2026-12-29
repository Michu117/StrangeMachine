// Touch controls.
//
// The SDK turns only the first finger into a mouse and drops the others, so the fingers come from
// SDL. All positions here are in units: the height of the screen is 1080 of them.

#include "touch_controls.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <mutex>
#include <vector>

#include <rex/hid/pad.h>
#include <rex/platform.h>

#include "launcher_art.h"
#include "mouse_look.h"
#include "touch_icons.h"

#if REX_PLATFORM_ANDROID
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_hints.h>
#endif

namespace condemned::touch {
namespace {

using Clock = std::chrono::steady_clock;

constexpr f32 kUnits = 1080.0f;

// A tap shorter than a frame of the game must still reach it.
constexpr auto kShortestPress = std::chrono::milliseconds(90);
constexpr auto kFinishTime = std::chrono::seconds(6);

constexpr f32 kStickRadius = 135.0f;
constexpr f32 kRunShare = 1.45f;   // A stick pulled this far runs,
constexpr f32 kWalkShare = 1.25f;  // until it is back here.
constexpr ImVec2 kStickRest{270.0f, 270.0f};  // From the left and the bottom.
constexpr f32 kStickSide = 0.42f;  // Share of the screen where the stick appears under the finger.

// A drag over the height of the screen turns the camera by about 150 degrees.
constexpr f32 kRadiansPerUnit = 0.0024f;

enum class Group { kAlways, kFight, kFinish, kMenu };
enum class Mode { kNone, kPlay, kMenu };

struct Button {
  Icon icon;
  u16 bits;         // In the state of the pad.
  u8 left_trigger;
  u8 right_trigger;
  Group group;
  bool from_left;   // The side that x counts from.
  bool from_top;
  f32 x, y, radius;
  const char* name;  // In the setting of the layout.
  rex::VirtualKey key = rex::VirtualKey::kNone;  // The press that a menu gets.
};

// The finishing moves use the directions that the game shows. They take the place of the fight buttons.
constexpr std::array kButtons = {
    Button{Icon::kAttack, 0, 0, 255, Group::kFight, false, false, 300, 290, 108, "attack"},
    Button{Icon::kBlock, 0, 255, 0, Group::kFight, false, false, 530, 190, 80, "block"},
    Button{Icon::kTaser, rex::hid::kPadLeftShoulder, 0, 0, Group::kFight, false, false, 520, 400, 66, "taser"},
    Button{Icon::kUse, rex::hid::kPadA, 0, 0, Group::kFight, false, false, 330, 520, 78, "use"},
    Button{Icon::kKick, rex::hid::kPadRightThumb, 0, 0, Group::kAlways, false, false, 105, 420, 72, "kick"},
    Button{Icon::kFlashlight, rex::hid::kPadB, 0, 0, Group::kAlways, false, false, 120, 600, 62, "flashlight"},
    Button{Icon::kFinish, 0, 0, 0, Group::kAlways, false, false, 105, 150, 58, "finish"},
    Button{Icon::kPause, 0, 0, 0, Group::kAlways, false, true, 105, 95, 48, "pause"},
    Button{Icon::kTools, rex::hid::kPadX, 0, 0, Group::kAlways, false, true, 245, 95, 54, "tools"},
    Button{Icon::kAmmo, rex::hid::kPadY, 0, 0, Group::kAlways, false, true, 390, 95, 54, "ammo"},
    Button{Icon::kMelee, rex::hid::kPadRightShoulder, 0, 0, Group::kAlways, false, true, 535, 95, 54, "melee"},
    Button{Icon::kRun, 0, 0, 0, Group::kAlways, true, false, 130, 560, 64, "run"},
    Button{Icon::kUp, rex::hid::kPadDPadUp, 0, 0, Group::kFinish, false, false, 340, 470, 78, "up"},
    Button{Icon::kRight, rex::hid::kPadDPadRight, 0, 0, Group::kFinish, false, false, 205, 320, 78, "right"},
    Button{Icon::kDown, rex::hid::kPadDPadDown, 0, 0, Group::kFinish, false, false, 340, 170, 78, "down"},
    Button{Icon::kLeft, rex::hid::kPadDPadLeft, 0, 0, Group::kFinish, false, false, 475, 320, 78, "left"},
    Button{Icon::kUp, 0, 0, 0, Group::kMenu, true, false, 172, 392, 66, "menu_up", rex::VirtualKey::kXInputPadDPadUp},
    Button{Icon::kRight, 0, 0, 0, Group::kMenu, true, false, 286, 278, 66, "menu_right", rex::VirtualKey::kXInputPadDPadRight},
    Button{Icon::kDown, 0, 0, 0, Group::kMenu, true, false, 172, 164, 66, "menu_down", rex::VirtualKey::kXInputPadDPadDown},
    Button{Icon::kLeft, 0, 0, 0, Group::kMenu, true, false, 58, 278, 66, "menu_left", rex::VirtualKey::kXInputPadDPadLeft},
    Button{Icon::kAccept, 0, 0, 0, Group::kMenu, false, false, 160, 330, 96, "menu_accept", rex::VirtualKey::kXInputPadA},
    Button{Icon::kBack, 0, 0, 0, Group::kMenu, false, false, 160, 120, 78, "menu_back", rex::VirtualKey::kXInputPadB},
};

struct Finger {
  u64 id;
  ImVec2 start;     // Units, from the top left.
  ImVec2 position;
  i32 button = -1;
  bool stick = false;
};

std::atomic<bool> g_active{REX_PLATFORM_ANDROID != 0};
std::atomic<Clock::rep> g_last_menu{0};
std::atomic<Clock::rep> g_last_touch{0};

// Holding a direction in a menu repeats it.
constexpr auto kFirstRepeat = std::chrono::milliseconds(450);
constexpr auto kNextRepeat = std::chrono::milliseconds(110);
// How long the buttons stay after a touch in a scene.
constexpr auto kSceneTime = std::chrono::seconds(3);

std::mutex g_mutex;  // Guards everything below.
std::vector<Finger> g_fingers;
std::array<Clock::time_point, kButtons.size()> g_pressed{};
Clock::time_point g_finish_until{};
std::vector<rex::VirtualKey> g_menu_keys;
MenuFinger g_menu_finger{};
u64 g_menu_finger_id = 0;
Clock::time_point g_repeat_at{};
bool g_pause = false;

bool g_running = false;  // The player wants to run. The game decides whether it is possible.
bool g_pulled = false;   // The stick is in its outer zone.

f32 g_yaw = 0;
f32 g_pitch = 0;
std::array<ImVec2, kButtons.size()> g_moved{};  // Units, right and down.
i32 g_dragged = -1;      // While the player arranges the buttons.
f32 g_width = 1920;  // Units.
f32 g_size = 1;

ImVec2 GetCenter(size_t index) {
  const Button& button = kButtons[index];
  const f32 x = button.x * g_size;
  const f32 y = button.y * g_size;
  // A place from another screen must not leave this one.
  const f32 edge = button.radius * g_size;
  return {std::clamp((button.from_left ? x : g_width - x) + g_moved[index].x, edge, g_width - edge),
          std::clamp((button.from_top ? y : kUnits - y) + g_moved[index].y, edge, kUnits - edge)};
}

Mode GetMode() {
  if (IsPlaying()) {
    return Mode::kPlay;
  }
  const Clock::duration now = Clock::now().time_since_epoch();
  if (now - Clock::duration{g_last_menu.load(std::memory_order_relaxed)} <
      std::chrono::milliseconds(300)) {
    return Mode::kMenu;
  }
  // A film, or a scene with a fixed camera where the player can act. The first touch brings the buttons.
  return now - Clock::duration{g_last_touch.load(std::memory_order_relaxed)} < kSceneTime
             ? Mode::kPlay
             : Mode::kNone;
}

bool IsShown(const Button& button, Mode mode, Clock::time_point now) {
  if (mode != Mode::kPlay || button.group == Group::kMenu) {
    return mode == Mode::kMenu && button.group == Group::kMenu;
  }
  const bool finish = now < g_finish_until;
  return button.group == Group::kAlways || (button.group == Group::kFinish) == finish;
}

f32 Distance(ImVec2 a, ImVec2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

i32 FindButton(ImVec2 at, Mode mode, Clock::time_point now) {
  i32 best = -1;
  f32 best_share = 1.2f;  // A finger is wide: a near miss counts.
  for (size_t i = 0; i < kButtons.size(); ++i) {
    const f32 share = Distance(at, GetCenter(i)) / (kButtons[i].radius * g_size);
    if (IsShown(kButtons[i], mode, now) && share < best_share) {
      best = static_cast<i32>(i);
      best_share = share;
    }
  }
  return best;
}

bool IsHeld(size_t button) {
  return std::ranges::any_of(
      g_fingers, [&](const Finger& finger) { return finger.button == static_cast<i32>(button); });
}

const Finger* FindStick() {
  const auto found = std::ranges::find(g_fingers, true, &Finger::stick);
  return found == g_fingers.end() ? nullptr : &*found;
}

// The stick from -1 to 1, up is positive, and whether it is pulled far enough to run.
struct Stick {
  f32 x = 0;
  f32 y = 0;
  bool run = false;
};

Stick ReadStick(const Finger& finger) {
  const f32 radius = kStickRadius * g_size;
  const f32 x = (finger.position.x - finger.start.x) / radius;
  const f32 y = (finger.start.y - finger.position.y) / radius;
  const f32 length = std::hypot(x, y);
  const f32 scale = length > 1 ? 1 / length : 1;
  return {x * scale, y * scale, length > (g_pulled ? kWalkShare : kRunShare)};
}

void Down(u64 id, ImVec2 at, Mode mode) {
  const auto now = Clock::now();
  Finger finger{id, at, at};
  finger.button = FindButton(at, mode, now);
  if (finger.button >= 0) {
    const Button& button = kButtons[static_cast<size_t>(finger.button)];
    g_pressed[static_cast<size_t>(finger.button)] = now;
    if (mode == Mode::kMenu) {
      g_menu_keys.push_back(button.key);
      g_repeat_at = now + kFirstRepeat;
    }
    if (button.icon == Icon::kRun && FindStick()) {
      g_running = !g_running;
    }
    g_pause |= button.icon == Icon::kPause;
    if (button.icon == Icon::kFinish) {
      g_finish_until = now < g_finish_until ? Clock::time_point{} : now + kFinishTime;
    }
  } else if (mode == Mode::kMenu) {
    g_menu_finger = {at.x / g_width, at.y / kUnits, true, true, false, true};
    g_menu_finger_id = id;
    return;
  } else {
    finger.stick = at.x < g_width * kStickSide && !FindStick();
  }
  g_fingers.push_back(finger);
}

// Requires g_mutex.
void DrawAll(ImDrawList* list, ImVec2 screen, f32 opacity, Mode mode) {
  const f32 unit = screen.y / kUnits;
  const auto now = Clock::now();
  const auto color = [&](ImVec4 value, f32 alpha) {
    value.w = alpha * opacity;
    return ImGui::ColorConvertFloat4ToU32(value);
  };
  const auto at = [&](ImVec2 point) { return ImVec2{point.x * unit, point.y * unit}; };

  for (size_t i = 0; i < kButtons.size(); ++i) {
    const Button& button = kButtons[i];
    if (!IsShown(button, mode, now)) {
      continue;
    }
    const bool lit = IsHeld(i) || now - g_pressed[i] < kShortestPress ||
                     (button.icon == Icon::kFinish && now < g_finish_until) ||
                     (button.icon == Icon::kRun && g_running) || g_dragged == static_cast<i32>(i);
    const ImVec2 center = at(GetCenter(i));
    const f32 radius = button.radius * g_size * unit;
    const ImU32 back = lit ? color(art::kBone, 0.92f) : color(art::kInk, 0.55f);
    // The strokes of an icon overlap, so it is solid and gets darker instead of transparent.
    const f32 shade = 0.45f + 0.55f * opacity;
    const ImU32 front = lit ? ImGui::ColorConvertFloat4ToU32(art::kNotice)
                            : ImGui::ColorConvertFloat4ToU32({art::kBone.x * shade, art::kBone.y * shade,
                                                              art::kBone.z * shade, 1.0f});
    const ImU32 ink = ImGui::ColorConvertFloat4ToU32(lit ? art::kBone : art::kInk);
    list->AddCircleFilled(center, radius, back, 64);
    list->AddCircle(center, radius, color(art::kBone, lit ? 1.0f : 0.45f), 64, 3.0f * unit);
    DrawIcon(list, button.icon, center, radius * 0.72f, front, ink);
  }

  if (mode != Mode::kPlay) {
    return;
  }
  const Finger* finger = FindStick();
  const f32 radius = kStickRadius * g_size;
  const ImVec2 base =
      finger ? finger->start : ImVec2{kStickRest.x * g_size, kUnits - kStickRest.y * g_size};
  const Stick stick = finger ? ReadStick(*finger) : Stick{};
  list->AddCircleFilled(at(base), radius * unit, color(art::kInk, finger ? 0.45f : 0.30f), 64);
  list->AddCircle(at(base), radius * unit, color(g_running ? art::kNotice : art::kBone, g_running ? 1.0f : 0.45f), 64,
                  (g_running ? 7.0f : 3.0f) * unit);
  list->AddCircleFilled(at({base.x + stick.x * radius, base.y - stick.y * radius}),
                        radius * 0.42f * unit, color(art::kBone, finger ? 0.85f : 0.45f));
}

// Requires g_mutex.
void SetScreen(ImVec2 screen, f32 size) {
  g_width = screen.x / screen.y * kUnits;
  g_size = size;
}

#if REX_PLATFORM_ANDROID
bool SDLCALL OnEvent(void*, SDL_Event* event) {
  switch (event->type) {
    case SDL_EVENT_FINGER_DOWN:
      OnFinger(event->tfinger.fingerID, Phase::kDown, event->tfinger.x, event->tfinger.y);
      break;
    case SDL_EVENT_FINGER_MOTION:
      OnFinger(event->tfinger.fingerID, Phase::kMove, event->tfinger.x, event->tfinger.y);
      break;
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
      OnFinger(event->tfinger.fingerID, Phase::kUp, event->tfinger.x, event->tfinger.y);
      break;
    default:
      break;
  }
  return true;
}
#endif

}  // namespace

void OnFinger(u64 id, Phase phase, f32 x, f32 y) {
  std::lock_guard lock(g_mutex);
  const ImVec2 at{x * g_width, y * kUnits};
  const auto found = std::ranges::find(g_fingers, id, &Finger::id);
  const Mode mode = GetMode();
  if (mode != Mode::kMenu) {
    g_last_touch.store(Clock::now().time_since_epoch().count(), std::memory_order_relaxed);
  }
  if (phase == Phase::kDown) {
    g_active = true;
    if (found != g_fingers.end()) {
      g_fingers.erase(found);
    }
    // A finger that went down in a menu holds nothing when the menu closes.
    if (mode != Mode::kNone) {
      Down(id, at, mode);
    }
    return;
  }
  if (g_menu_finger.down && g_menu_finger_id == id) {
    g_menu_finger.x = x;
    g_menu_finger.y = y;
    g_menu_finger.moved = true;
    g_menu_finger.down = phase != Phase::kUp;
    g_menu_finger.released |= phase == Phase::kUp;
    return;
  }
  if (found == g_fingers.end()) {
    return;
  }
  // A finger on a button turns the camera too, so that the player can aim and hit with one thumb.
  if (!found->stick) {
    g_yaw += (at.x - found->position.x) * kRadiansPerUnit;
    g_pitch += (at.y - found->position.y) * kRadiansPerUnit;
  }
  found->position = at;
  if (phase == Phase::kUp) {
    if (found->button >= 0 &&
        kButtons[static_cast<size_t>(found->button)].group == Group::kFinish) {
      g_finish_until = {};
    }
    g_fingers.erase(found);
  }
}

void LetThreadSleep() {
#if REX_PLATFORM_ANDROID
  // SDL marks the end of a poll with an event of its own. On Android that event wakes the thread that
  // is about to wait, which then never sleeps and takes a whole core.
  SDL_SetHint(SDL_HINT_POLL_SENTINEL, "0");
#endif
}

rex::ScopeGuard Listen() {
#if REX_PLATFORM_ANDROID
  SDL_AddEventWatch(&OnEvent, nullptr);
  return rex::ScopeGuard([] {
    SDL_RemoveEventWatch(&OnEvent, nullptr);
    std::lock_guard lock(g_mutex);
    g_fingers.clear();
  });
#else
  return {};
#endif
}

bool IsActive() { return g_active; }

void Deactivate() { g_active = false; }

bool HasFinger() {
  std::lock_guard lock(g_mutex);
  return !g_fingers.empty();
}

void AddTo(rex::xam::X_INPUT_GAMEPAD& pad) {
  std::lock_guard lock(g_mutex);
  if (GetMode() != Mode::kPlay) {
    // A menu or a scene came: the fingers let go.
    std::erase_if(g_fingers, [](const Finger& finger) {
      return finger.button < 0 || kButtons[static_cast<size_t>(finger.button)].group != Group::kMenu;
    });
    g_finish_until = {};
    return;
  }
  const auto now = Clock::now();
  u16 buttons = pad.buttons;
  for (size_t i = 0; i < kButtons.size(); ++i) {
    if (IsHeld(i) || now - g_pressed[i] < kShortestPress) {
      buttons = static_cast<u16>(buttons | kButtons[i].bits);
      if (kButtons[i].left_trigger) {
        pad.left_trigger = kButtons[i].left_trigger;
      }
      if (kButtons[i].right_trigger) {
        pad.right_trigger = kButtons[i].right_trigger;
      }
    }
  }
  if (const Finger* finger = FindStick()) {
    const Stick stick = ReadStick(*finger);
    if (stick.run != g_pulled) {
      g_pulled = g_running = stick.run;
    }
    pad.thumb_lx = static_cast<i16>(stick.x * 32767);
    pad.thumb_ly = static_cast<i16>(stick.y * 32767);
  } else {
    g_running = g_pulled = false;
  }
  pad.buttons = buttons;
}

bool HasPlayButtons() { return GetMode() == Mode::kPlay; }

bool WantsRun() {
  std::lock_guard lock(g_mutex);
  return g_running && FindStick();
}

bool TakePause() {
  std::lock_guard lock(g_mutex);
  return std::exchange(g_pause, false);
}

std::vector<rex::VirtualKey> UpdateMenu() {
  const auto now = Clock::now();
  g_last_menu.store(now.time_since_epoch().count(), std::memory_order_relaxed);
  std::lock_guard lock(g_mutex);
  if (now >= g_repeat_at) {
    for (const Finger& finger : g_fingers) {
      const i32 index = finger.button;
      if (index >= 0 && kButtons[static_cast<size_t>(index)].group == Group::kMenu &&
          kButtons[static_cast<size_t>(index)].icon != Icon::kAccept &&
          kButtons[static_cast<size_t>(index)].icon != Icon::kBack) {
        g_menu_keys.push_back(kButtons[static_cast<size_t>(index)].key);
        g_repeat_at = now + kNextRepeat;
      }
    }
  }
  return std::exchange(g_menu_keys, {});
}

MenuFinger TakeMenuFinger() {
  std::lock_guard lock(g_mutex);
  const MenuFinger finger = g_menu_finger;
  g_menu_finger.moved = g_menu_finger.pressed = g_menu_finger.released = false;
  return finger;
}

bool HoldsButton() {
  std::lock_guard lock(g_mutex);
  return std::ranges::any_of(g_fingers, [](const Finger& finger) { return finger.button >= 0; });
}

std::pair<f32, f32> TakeLook() {
  std::lock_guard lock(g_mutex);
  return {std::exchange(g_yaw, 0.0f), std::exchange(g_pitch, 0.0f)};
}

void Draw(ImDrawList* list, ImVec2 screen, f32 size, f32 opacity) {
  std::lock_guard lock(g_mutex);
  SetScreen(screen, size);
  if (g_active) {
    DrawAll(list, screen, opacity, GetMode());
  }
}

void Preview(ImDrawList* list, ImVec2 screen, f32 size, f32 opacity) {
  std::lock_guard lock(g_mutex);
  SetScreen(screen, size);
  DrawAll(list, screen, opacity, Mode::kPlay);
}

bool Arrange(const ImGuiIO& io, ImDrawList* list, f32 size, f32 opacity) {
  std::lock_guard lock(g_mutex);
  SetScreen(io.DisplaySize, size);
  const f32 unit = io.DisplaySize.y / kUnits;
  bool changed = false;
  if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered()) {
    g_dragged = FindButton({io.MousePos.x / unit, io.MousePos.y / unit}, Mode::kPlay, Clock::now());
  } else if (g_dragged >= 0 && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
    g_dragged = -1;
    changed = true;
  } else if (g_dragged >= 0) {
    const auto index = static_cast<size_t>(g_dragged);
    const ImVec2 before = GetCenter(index);
    g_moved[index].x += io.MousePos.x / unit - before.x;
    g_moved[index].y += io.MousePos.y / unit - before.y;
    // Keep the limits of the screen in the stored place too.
    const ImVec2 after = GetCenter(index);
    g_moved[index].x += after.x - io.MousePos.x / unit;
    g_moved[index].y += after.y - io.MousePos.y / unit;
  }
  DrawAll(list, io.DisplaySize, opacity, Mode::kPlay);
  return changed;
}

void SetLayout(std::string_view layout) {
  std::lock_guard lock(g_mutex);
  g_moved = {};
  // name:x:y, with commas between the buttons.
  while (!layout.empty()) {
    const std::string item(layout.substr(0, layout.find(',')));
    layout.remove_prefix(std::min(item.size() + 1, layout.size()));
    const size_t colon = item.find(':');
    const auto found = std::ranges::find_if(
        kButtons, [&](const Button& button) { return item.substr(0, colon) == button.name; });
    int x = 0;
    int y = 0;
    if (colon != item.npos && found != kButtons.end() &&
        std::sscanf(item.c_str() + colon, ":%d:%d", &x, &y) == 2) {
      g_moved[static_cast<size_t>(found - kButtons.begin())] = {
          static_cast<f32>(std::clamp(x, -5000, 5000)), static_cast<f32>(std::clamp(y, -5000, 5000))};
    }
  }
}

std::string GetLayout() {
  std::lock_guard lock(g_mutex);
  std::string layout;
  for (size_t i = 0; i < kButtons.size(); ++i) {
    const int x = static_cast<int>(std::lround(g_moved[i].x));
    const int y = static_cast<int>(std::lround(g_moved[i].y));
    if (x != 0 || y != 0) {
      layout += (layout.empty() ? "" : ",") + std::string(kButtons[i].name) + ":" +
                std::to_string(x) + ":" + std::to_string(y);
    }
  }
  return layout;
}

}  // namespace condemned::touch
