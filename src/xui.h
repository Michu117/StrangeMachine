// The parts of XUI, the Xbox 360 menu toolkit, that the port reads. The library is
// linked into the game. Offsets and addresses come from the recompiled code.

#pragma once

#include <string_view>

#include <rex/types.h>

namespace condemned::xui {

enum class ItemKind {
  kPlain,   // Accept uses it.
  kChoice,  // Left and right change its value.
  kSlider,
};

struct Item {
  u32 handle = 0;
  ItemKind kind = ItemKind::kPlain;
  f32 center_x = 0.0f;
};

// The menu that has the focus. Use it on the thread that runs the menus only.
class Menu {
 public:
  // memory is the host address of guest address 0.
  explicit Menu(u8* memory);

  // False when no menu element has the focus.
  explicit operator bool() const { return scene_ != 0; }

  // True when the menu has something to point at.
  bool HasItems() const { return has_items_; }

  // The selectable item under a position on the canvas. The handle is 0 when there is none.
  Item GetItemAt(f32 x, f32 y);

  // True when the position is over the legend that goes back.
  bool IsBackAt(f32 x, f32 y);

  void Select(const Item& item);

  // Moves the value of a slider toward a position on the canvas. Call it again while
  // the button is held. The thumb follows on the next frame.
  void DragSlider(u32 handle, f32 x);

  // True when the position is on the line or the thumb of a slider, not on its label.
  bool IsOnSliderLine(u32 handle, f32 x, f32 y);

 private:
  template <typename Visitor>
  void Walk(u32 element, int depth, const Visitor& visit);
  u32 Read(u32 address) const;
  f32 ReadFloat(u32 address) const;
  bool Is(u32 handle, u32 class_address) const;
  bool Contains(u32 element, f32 x, f32 y) const;
  bool HasId(u32 element, std::string_view id) const;
  u32 FindChild(u32 element, std::string_view id, int depth = 0) const;
  f32 GetCenterX(u32 element) const;
  f32 GetCenterY(u32 element) const;

  u8* memory_;
  u32 user_ = 0;
  u32 focus_ = 0;
  u32 scene_ = 0;
  bool has_items_ = false;
};

}  // namespace condemned::xui
