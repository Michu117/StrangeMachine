#include "xui.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include <rex/ppc/hook.h>

#include "generated/default/condemned_funcs.h"

namespace condemned::xui {
namespace {

// The class handle given to each class when it registered.
constexpr u32 kClassElement = 0x832156B0;
constexpr u32 kClassVisual = 0x832156C0;
constexpr u32 kClassScene = 0x832156C4;
constexpr u32 kClassNavButton = 0x832156CC;
constexpr u32 kClassBackButton = 0x832156D0;
constexpr u32 kClassCheckbox = 0x832156D4;
constexpr u32 kClassRadioButton = 0x832156D8;
constexpr u32 kClassListItem = 0x832156F0;
constexpr u32 kClassSlider = 0x832166D4;

// Element fields.
constexpr u32 kOwner = 0;
constexpr u32 kId = 4;  // UTF-16 string.
constexpr u32 kWidth = 12;
constexpr u32 kHeight = 16;
constexpr u32 kOpacity = 20;
constexpr u32 kFirstChild = 24;
constexpr u32 kNextSibling = 32;
constexpr u32 kParent = 40;
constexpr u32 kWorldMatrix = 160;  // 4 by 4, row vectors.
constexpr u32 kFlags = 236;

// Slider fields, all whole numbers.
constexpr u32 kSliderMinimum = 16;
constexpr u32 kSliderMaximum = 20;
constexpr u32 kSliderValue = 24;
constexpr u32 kSliderStep = 28;

constexpr u32 kFlagShown = 0x1;
constexpr u32 kFlagDisabled = 0x4;

constexpr u32 kAnyUser = 0xFF;
constexpr int kMaxDepth = 16;

REX_IMPORT(sub_82C7F340, FindClass, u32(u32, u32));       // Nonzero when a handle is of a class.
REX_IMPORT(sub_82C8CE08, GetObject, u32(u32, u32));       // The object of a handle as a class.
REX_IMPORT(sub_82C7F3E8, GetHandle, u32(u32));            // The handle of an owner.
REX_IMPORT(sub_82C8D140, GetFocus, u32(u32));             // The focused element of a user.
REX_IMPORT(sub_82C92918, SetFocus, u32(u32, u32));        // Element, user.
REX_IMPORT(sub_82C8EF28, SetSliderValue, u32(u32, u32));  // Tells the menu about the change.

}  // namespace

Menu::Menu(u8* memory) : memory_(memory) {
  user_ = kAnyUser;
  focus_ = GetFocus(user_);
  if (!focus_) {
    user_ = 0;
    focus_ = GetFocus(user_);
  }
  if (!focus_) {
    return;
  }
  u32 element = GetObject(focus_, Read(kClassElement));
  for (int depth = 0; element && depth < kMaxDepth; ++depth) {
    if (Is(GetHandle(Read(element + kOwner)), kClassScene)) {
      scene_ = element;
      break;
    }
    element = Read(element + kParent);
  }
  if (scene_) {
    Walk(scene_, 0, [&](u32, u32, bool item) { has_items_ |= item; });
  }
}

u32 Menu::Read(u32 address) const {
  return *reinterpret_cast<const rex::be_u32*>(memory_ + address);
}

f32 Menu::ReadFloat(u32 address) const {
  return *reinterpret_cast<const rex::be_f32*>(memory_ + address);
}

bool Menu::Is(u32 handle, u32 class_address) const {
  return FindClass(handle, Read(class_address)) != 0;
}

template <typename Visitor>
void Menu::Walk(u32 element, int depth, const Visitor& visit) {
  const u32 flags = Read(element + kFlags);
  if (depth > kMaxDepth || !(flags & kFlagShown) || (flags & kFlagDisabled) ||
      ReadFloat(element + kOpacity) < 0.05f) {
    return;
  }
  const u32 handle = GetHandle(Read(element + kOwner));
  // A visual is the drawing of a control and has nothing to select.
  if (!handle || Is(handle, kClassVisual)) {
    return;
  }
  const bool item = !Is(handle, kClassBackButton) &&
                    (Is(handle, kClassNavButton) || Is(handle, kClassCheckbox) ||
                     Is(handle, kClassRadioButton) || Is(handle, kClassListItem) ||
                     Is(handle, kClassSlider));
  visit(element, handle, item);
  for (u32 child = Read(element + kFirstChild); child; child = Read(child + kNextSibling)) {
    Walk(child, depth + 1, visit);
  }
}

bool Menu::Contains(u32 element, f32 x, f32 y) const {
  // Into the space of the element. The menus rotate and scale on the canvas plane only.
  const u32 matrix = element + kWorldMatrix;
  const f32 a = ReadFloat(matrix);
  const f32 b = ReadFloat(matrix + 4);
  const f32 c = ReadFloat(matrix + 16);
  const f32 d = ReadFloat(matrix + 20);
  const f32 determinant = a * d - b * c;
  if (std::abs(determinant) < 1e-6f) {
    return false;
  }
  const f32 dx = x - ReadFloat(matrix + 48);
  const f32 dy = y - ReadFloat(matrix + 52);
  const f32 local_x = (dx * d - dy * c) / determinant;
  const f32 local_y = (dy * a - dx * b) / determinant;
  return local_x >= 0 && local_x < ReadFloat(element + kWidth) && local_y >= 0 &&
         local_y < ReadFloat(element + kHeight);
}

bool Menu::HasId(u32 element, std::string_view id) const {
  const u32 text = Read(element + kId);
  if (!text) {
    return false;
  }
  const auto* units = reinterpret_cast<const rex::be_u16*>(memory_ + text);
  for (size_t i = 0; i < id.size(); ++i) {
    if (units[i] != static_cast<u8>(id[i])) {
      return false;
    }
  }
  return units[id.size()] == 0;
}

u32 Menu::FindChild(u32 element, std::string_view id, int depth) const {
  if (depth > kMaxDepth) {
    return 0;
  }
  for (u32 child = Read(element + kFirstChild); child; child = Read(child + kNextSibling)) {
    if (HasId(child, id)) {
      return child;
    }
    if (const u32 found = FindChild(child, id, depth + 1)) {
      return found;
    }
  }
  return 0;
}

f32 Menu::GetCenterX(u32 element) const {
  const u32 matrix = element + kWorldMatrix;
  return ReadFloat(matrix + 48) + ReadFloat(element + kWidth) / 2 * ReadFloat(matrix) +
         ReadFloat(element + kHeight) / 2 * ReadFloat(matrix + 16);
}

f32 Menu::GetCenterY(u32 element) const {
  const u32 matrix = element + kWorldMatrix;
  return ReadFloat(matrix + 52) + ReadFloat(element + kWidth) / 2 * ReadFloat(matrix + 4) +
         ReadFloat(element + kHeight) / 2 * ReadFloat(matrix + 20);
}

bool Menu::IsOnSliderLine(u32 handle, f32 x, f32 y) {
  const u32 element = GetObject(handle, Read(kClassElement));
  const u32 body = element ? FindChild(element, "SliderBody") : 0;
  const u32 thumb = body ? FindChild(body, "Bar") : 0;
  return body && (Contains(body, x, y) || (thumb && Contains(thumb, x, y)));
}

void Menu::DragSlider(u32 handle, f32 x) {
  const u32 element = GetObject(handle, Read(kClassElement));
  const u32 slider = GetObject(handle, Read(kClassSlider));
  const u32 body = element ? FindChild(element, "SliderBody") : 0;
  const u32 thumb = body ? FindChild(body, "Bar") : 0;
  if (!slider || !thumb) {
    return;
  }
  const f32 minimum = static_cast<f32>(static_cast<i32>(Read(slider + kSliderMinimum)));
  const f32 maximum = static_cast<f32>(static_cast<i32>(Read(slider + kSliderMaximum)));
  const f32 value = static_cast<f32>(static_cast<i32>(Read(slider + kSliderValue)));
  const f32 step = std::max(1.0f, static_cast<f32>(static_cast<i32>(Read(slider + kSliderStep))));

  // An animation of the skin places the thumb, so its exact ends are not known. Scale by
  // where the thumb is now: any error goes to zero as the thumb gets to the pointer.
  const f32 start =
      ReadFloat(body + kWorldMatrix + 48) + ReadFloat(thumb + kWidth) / 2;
  const f32 thumb_x = GetCenterX(thumb);
  f32 per_pixel = (maximum - minimum) / std::max(1.0f, ReadFloat(body + kWidth));
  if (value > minimum && thumb_x > start + 1) {
    per_pixel = (value - minimum) / (thumb_x - start);
  }
  const f32 wanted = std::clamp((x - start) * per_pixel, 0.0f, maximum - minimum);
  const f32 next = std::min(maximum, minimum + std::round(wanted / step) * step);
  if (next != value) {
    SetSliderValue(handle, static_cast<u32>(static_cast<i32>(next)));
  }
}

int Menu::GetListSteps(u32 list, u32 target) {
  const u32 focus = GetObject(focus_, Read(kClassElement));
  if (!focus || Read(focus + kParent) != list) {
    return 0;
  }
  const f32 from = GetCenterY(focus);
  const f32 to = GetCenterY(target);
  int steps = 0;
  Walk(list, 0, [&](u32 element, u32, bool item) {
    if (!item || Read(element + kParent) != list) {
      return;
    }
    const f32 y = GetCenterY(element);
    steps += y > from + 1 && y < to + 1 ? 1 : y < from - 1 && y > to - 1 ? -1 : 0;
  });
  return steps;
}

bool Menu::HasOneItem() {
  int count = 0;
  if (scene_) {
    Walk(scene_, 0, [&](u32, u32, bool item) { count += item; });
  }
  return count == 1;
}

Item Menu::GetItemAt(f32 x, f32 y) {
  Item best;
  f32 best_distance = 0.0f;
  if (!scene_) {
    return best;
  }
  Walk(scene_, 0, [&](u32 element, u32 handle, bool item) {
    if (!item) {
      return;
    }
    const bool slider = Is(handle, kClassSlider);
    // A list with arrows at its sides shows one choice at a time.
    const u32 parent = Read(element + kParent);
    const bool choice = parent && Is(handle, kClassListItem) &&
                        (FindChild(parent, "ScrollLeft") || FindChild(parent, "control_ScrollLeft"));
    if (!Contains(element, x, y) && !(slider && IsOnSliderLine(handle, x, y)) &&
        !(choice && Contains(parent, x, y))) {
      return;
    }
    // The buttons are taller than the space between them, so take the nearest one.
    const f32 distance = std::abs(y - GetCenterY(element));
    if (best.handle && distance >= best_distance) {
      return;
    }
    best_distance = distance;
    best.handle = handle;
    best.center_x = GetCenterX(choice ? parent : element);
    best.in_list = !choice && parent && Is(handle, kClassListItem);
    best.steps = best.in_list ? GetListSteps(parent, element) : 0;
    best.kind = slider ? ItemKind::kSlider : choice ? ItemKind::kChoice : ItemKind::kPlain;
  });
  return best;
}

bool Menu::IsBackAt(f32 x, f32 y) {
  bool found = false;
  if (scene_) {
    Walk(scene_, 0, [&](u32 element, u32 handle, bool) {
      found |= Is(handle, kClassBackButton) && Contains(element, x, y);
    });
  }
  return found;
}

void Menu::Select(const Item& item) {
  if (item.handle && item.handle != focus_ && SetFocus(item.handle, user_) == 0) {
    focus_ = item.handle;
  }
}

}  // namespace condemned::xui
