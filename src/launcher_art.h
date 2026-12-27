// The look of our own windows: a red condemnation notice on a tiled wall, seen by flashlight.
// Everything is drawn by code. No art of the game is used.

#pragma once

#include <vector>

#include <imgui.h>

#include <rex/types.h>
#include <rex/ui/ui_system.h>

namespace condemned::art {

struct Fonts {
  ImFont* medium = nullptr;
  ImFont* bold = nullptr;
};

// Once for each start of the UI system.
Fonts AddFonts(rex::ui::IUISystem& ui);

constexpr ImVec4 kNotice{0.545f, 0.133f, 0.094f, 1.0f};
constexpr ImVec4 kNoticeDark{0.330f, 0.070f, 0.052f, 1.0f};
constexpr ImVec4 kNoticeDeep{0.225f, 0.045f, 0.035f, 1.0f};
constexpr ImVec4 kBone{0.945f, 0.918f, 0.835f, 1.0f};
constexpr ImVec4 kInk{0.110f, 0.050f, 0.040f, 1.0f};

struct Light {
  ImVec2 center;
  f32 radius;
  f32 power = 1.0f;

  // How much light falls on a point, 0 to 1.
  f32 At(ImVec2 point) const;
};

class Wall {
 public:
  void Draw(ImDrawList* list, ImVec2 size, f32 scale, const Light& light);

 private:
  void Build(ImVec2 size, f32 tile);

  ImVec2 size_{0, 0};
  f32 tile_ = 0;
  int columns_ = 0;
  int rows_ = 0;
  std::vector<f32> grime_;  // For each corner of the cells.
  std::vector<ImU32> colors_;
};

// The notice, with its shadow. Text goes inside, at least 34 units from the edge.
void DrawNotice(ImDrawList* list, ImVec2 a, ImVec2 b, f32 scale, const Light& light);

}  // namespace condemned::art
