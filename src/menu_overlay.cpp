// The pointer drawn over the menus and the quit question.

#include "menu_overlay.h"

#include "mouse_look.h"
#include "pad_navigation.h"

#include <algorithm>

#include <imgui.h>

#include <rex/app/app.h>

#include "text.h"
#include "touch_controls.h"

namespace condemned {
namespace {

constexpr ImU32 kPaper = IM_COL32(196, 186, 160, 255);
constexpr ImU32 kInk = IM_COL32(30, 26, 22, 255);
constexpr ImU32 kShade = IM_COL32(0, 0, 0, 170);

void DrawCentered(ImDrawList* list, ImFont* font, ImVec2 center, f32 size, ImU32 color,
                  const char* text) {
  const ImVec2 extent = font->CalcTextSizeA(size, 10000.0f, 0.0f, text);
  list->AddText(font, size, {center.x - extent.x / 2, center.y - extent.y / 2}, color, text);
}

}  // namespace

void MenuOverlay::ShowPointer(f32 x, f32 y) {
  x_ = x;
  y_ = y;
  pointer_visible_ = true;
}

bool MenuOverlay::Draw(ImGuiIO& io) {
  // The picture keeps 16:9 and is centered in the window.
  const f32 scale = std::min(io.DisplaySize.x / kCanvasWidth, io.DisplaySize.y / kCanvasHeight);
  const f32 left = (io.DisplaySize.x - kCanvasWidth * scale) / 2;
  const f32 top = (io.DisplaySize.y - kCanvasHeight * scale) / 2;
  picture_width_ = kCanvasWidth * scale * io.DisplayFramebufferScale.x;
  left_share_ = left / io.DisplaySize.x;
  top_share_ = top / io.DisplaySize.y;
  canvas_width_ = io.DisplaySize.x / scale;
  canvas_height_ = io.DisplaySize.y / scale;
  if (quit_open_) {
    DrawQuit(io, left, top, scale);
  } else if (const ControlSettings* settings = AttachedSettings(); touch::IsActive() && settings) {
    touch::Draw(ImGui::GetForegroundDrawList(), io.DisplaySize,
                static_cast<f32>(settings->touch_size.Get()),
                static_cast<f32>(settings->touch_opacity.Get()));
  } else if (pointer_visible_) {
    DrawPointer(left + x_ * scale, top + y_ * scale, scale);
  }
  return true;
}

void MenuOverlay::DrawPointer(f32 x, f32 y, f32 scale) {
  ImDrawList* list = ImGui::GetForegroundDrawList();
  const f32 s = std::max(scale, 0.75f);
  // An arrow in two convex parts, with its tip at the position.
  const ImVec2 tip{x, y};
  const ImVec2 bottom{x, y + 22 * s};
  const ImVec2 notch{x + 5.5f * s, y + 17 * s};
  const ImVec2 right{x + 16 * s, y + 16 * s};
  list->AddTriangleFilled(tip, notch, bottom, kPaper);
  list->AddTriangleFilled(tip, right, notch, kPaper);
  const ImVec2 outline[] = {tip, right, notch, bottom};
  list->AddPolyline(outline, 4, kInk, ImDrawFlags_Closed, 1.8f * s);
}

void MenuOverlay::DrawQuit(ImGuiIO& io, f32 left, f32 top, f32 scale) {
  bool pad_held = false;
  if (auto* input = AttachedInput(); input && by_pad_) {
    FeedPad(io, *input);
    const auto reading = input->GetState(0);
    pad_held = reading && reading->state.buttons != 0;
    if (input->IsAnyKeyDown() || input->IsAnyButtonDown()) {
      by_pad_ = false;  // The player took the keyboard or the mouse.
    }
  }
  // Wait for the release of the key that opened the question.
  if (!quit_ready_) {
    quit_ready_ = !ImGui::IsKeyDown(ImGuiKey_Escape) && !ImGui::IsKeyDown(ImGuiKey_Enter) &&
                  !pad_held && !ImGui::IsKeyDown(ImGuiKey_GamepadFaceRight);
    quit_choice_ = QuitChoice::kQuit;
  }

  const auto at = [&](f32 x, f32 y) { return ImVec2{left + x * scale, top + y * scale}; };
  const auto inside = [&](ImVec2 a, ImVec2 b) {
    return io.MousePos.x >= a.x && io.MousePos.x < b.x && io.MousePos.y >= a.y &&
           io.MousePos.y < b.y;
  };
  ImDrawList* list = ImGui::GetForegroundDrawList();
  list->AddRectFilled({0, 0}, io.DisplaySize, kShade);
  const ImVec2 a = at(370, 252);
  const ImVec2 b = at(910, 468);
  art::DrawNotice(list, a, b, scale, {at(640, 330), 500 * scale});
  const ImU32 bone = ImGui::GetColorU32(art::kBone);
  const ImU32 red = ImGui::GetColorU32(art::kNotice);
  DrawCentered(list, fonts_.bold, at(640, 318), 44 * scale, bone, GetText(Text::kQuitQuestion));

  bool accepted = false;
  const auto button = [&](f32 x, Text text, QuitChoice choice) {
    const ImVec2 a = at(x, 376);
    const ImVec2 b = at(x + 152, 428);
    const bool hovered = inside(a, b);
    if (hovered && (io.MouseDelta.x != 0 || io.MouseDelta.y != 0)) {
      quit_choice_ = choice;
    }
    if (hovered && quit_ready_ && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      quit_choice_ = choice;
      accepted = true;
    }
    const bool selected = quit_choice_ == choice;
    if (selected) {
      list->AddRectFilled(a, b, bone);
    }
    DrawCentered(list, fonts_.bold, at(x + 76, 401), 32 * scale, selected ? red : bone,
                 GetText(text));
  };
  button(402, Text::kQuit, QuitChoice::kQuit);
  button(564, Text::kLauncher, QuitChoice::kLauncher);
  button(726, Text::kCancel, QuitChoice::kCancel);

  if (!quit_ready_) {
    return;
  }
  const int choice = static_cast<int>(quit_choice_);
  const auto pressed = [](auto... keys) { return (ImGui::IsKeyPressed(keys, false) || ...); };
  if (pressed(ImGuiKey_LeftArrow, ImGuiKey_A, ImGuiKey_GamepadDpadLeft)) {
    quit_choice_ = static_cast<QuitChoice>(std::max(choice - 1, 0));
  }
  if (pressed(ImGuiKey_RightArrow, ImGuiKey_D, ImGuiKey_GamepadDpadRight)) {
    quit_choice_ = static_cast<QuitChoice>(std::min(choice + 1, 2));
  }
  if (pressed(ImGuiKey_Enter, ImGuiKey_GamepadFaceDown)) {
    accepted = true;
  }
  if (pressed(ImGuiKey_Escape, ImGuiKey_GamepadFaceRight)) {
    quit_choice_ = QuitChoice::kCancel;
    accepted = true;
  }
  if (accepted) {
    quit_ready_ = false;
    ReleasePad(io);
    switch (quit_choice_) {
      case QuitChoice::kQuit: rex::app::RequestShutdown(0); break;
      case QuitChoice::kLauncher: open_launcher_(); break;
      case QuitChoice::kCancel: quit_open_ = false; break;
    }
  }
}

}  // namespace condemned
