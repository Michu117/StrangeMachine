// The icons of the touch controls. Coordinates go from -1 to 1 inside the circle of a button.

#include "touch_icons.h"

#include <initializer_list>

namespace condemned::touch {
namespace {

class Pen {
 public:
  Pen(ImDrawList* list, ImVec2 center, f32 radius, ImU32 color)
      : list_(list), center_(center), radius_(radius), color_(color) {}

  ImVec2 At(f32 x, f32 y) const { return {center_.x + x * radius_, center_.y + y * radius_}; }

  // A line with round ends through the points.
  void Line(std::initializer_list<ImVec2> points, f32 width) const {
    const ImVec2* last = nullptr;
    for (const ImVec2& point : points) {
      if (last) {
        list_->AddLine(At(last->x, last->y), At(point.x, point.y), color_, width * radius_);
      }
      Dot(point.x, point.y, width / 2);
      last = &point;
    }
  }
  void Dot(f32 x, f32 y, f32 radius) const {
    list_->AddCircleFilled(At(x, y), radius * radius_, color_);
  }
  void Ring(f32 x, f32 y, f32 radius, f32 width) const {
    list_->AddCircle(At(x, y), radius * radius_, color_, 0, width * radius_);
  }
  void Arc(f32 x, f32 y, f32 radius, f32 from, f32 to, f32 width) const {
    list_->PathArcTo(At(x, y), radius * radius_, from, to);
    list_->PathStroke(color_, 0, width * radius_);
  }
  void Box(f32 x0, f32 y0, f32 x1, f32 y1, f32 rounding = 0,
           ImDrawFlags corners = ImDrawFlags_RoundCornersAll) const {
    list_->AddRectFilled(At(x0, y0), At(x1, y1), color_, rounding * radius_, corners);
  }
  // Clockwise and convex.
  void Shape(std::initializer_list<ImVec2> points) const {
    for (const ImVec2& point : points) {
      list_->PathLineTo(At(point.x, point.y));
    }
    list_->PathFillConvex(color_);
  }

 private:
  ImDrawList* list_;
  ImVec2 center_;
  f32 radius_;
  ImU32 color_;
};

}  // namespace

void DrawIcon(ImDrawList* list, Icon icon, ImVec2 center, f32 radius, ImU32 color, ImU32 ink) {
  const Pen pen(list, center, radius, color);
  const Pen hole(list, center, radius, ink);
  switch (icon) {
    case Icon::kAttack:  // A pipe with an elbow and a flange, in a swing.
      pen.Line({{-0.58f, 0.62f}, {0.24f, -0.44f}, {-0.14f, -0.62f}}, 0.22f);
      pen.Line({{-0.24f, -0.46f}, {-0.10f, -0.76f}}, 0.16f);
      pen.Arc(-0.35f, 0.35f, 0.95f, -0.55f, 0.30f, 0.09f);
      pen.Arc(-0.35f, 0.35f, 0.72f, -0.35f, 0.25f, 0.07f);
      break;
    case Icon::kBlock:  // A shield.
      pen.Shape({{0, -0.72f}, {0.58f, -0.52f}, {0.54f, 0.10f}, {0.30f, 0.50f}, {0, 0.74f},
                 {-0.30f, 0.50f}, {-0.54f, 0.10f}, {-0.58f, -0.52f}});
      hole.Shape({{0, -0.50f}, {0.38f, -0.36f}, {0.36f, 0.06f}, {0.20f, 0.35f}, {0, 0.51f}});
      break;
    case Icon::kKick:  // A boot.
      pen.Box(-0.42f, -0.70f, 0.06f, 0.22f, 0.06f);
      pen.Shape({{-0.42f, 0.10f}, {0.06f, -0.02f}, {0.62f, 0.22f}, {0.70f, 0.42f}, {-0.42f, 0.42f}});
      pen.Box(-0.42f, 0.50f, 0.72f, 0.64f, 0.04f);
      hole.Box(-0.10f, -0.42f, 0.06f, -0.34f);
      hole.Box(-0.10f, -0.20f, 0.06f, -0.12f);
      break;
    case Icon::kUse:  // An open hand.
      pen.Box(-0.36f, -0.02f, 0.38f, 0.66f, 0.20f);
      pen.Line({{-0.27f, 0.10f}, {-0.31f, -0.44f}}, 0.17f);
      pen.Line({{-0.07f, 0.10f}, {-0.08f, -0.62f}}, 0.17f);
      pen.Line({{0.13f, 0.10f}, {0.15f, -0.58f}}, 0.17f);
      pen.Line({{0.31f, 0.10f}, {0.37f, -0.36f}}, 0.15f);
      pen.Line({{-0.26f, 0.46f}, {-0.62f, 0.08f}}, 0.17f);
      break;
    case Icon::kFlashlight:
      pen.Box(-0.76f, -0.15f, -0.08f, 0.15f, 0.05f);
      pen.Shape({{-0.12f, -0.15f}, {0.14f, -0.34f}, {0.14f, 0.34f}, {-0.12f, 0.15f}});
      hole.Box(-0.52f, -0.06f, -0.34f, 0.04f);
      pen.Line({{0.32f, 0}, {0.76f, 0}}, 0.09f);
      pen.Line({{0.30f, -0.22f}, {0.66f, -0.44f}}, 0.09f);
      pen.Line({{0.30f, 0.22f}, {0.66f, 0.44f}}, 0.09f);
      break;
    case Icon::kTaser:  // A bolt.
      pen.Shape({{0.22f, -0.76f}, {0.06f, 0.12f}, {-0.44f, 0.12f}});
      pen.Shape({{-0.06f, -0.14f}, {0.44f, -0.14f}, {-0.22f, 0.76f}});
      break;
    case Icon::kTools:  // A fingerprint under a magnifying glass.
      pen.Ring(-0.14f, -0.14f, 0.50f, 0.13f);
      pen.Line({{0.28f, 0.28f}, {0.64f, 0.64f}}, 0.20f);
      pen.Arc(-0.14f, -0.02f, 0.28f, -2.9f, -0.25f, 0.07f);
      pen.Arc(-0.14f, 0.00f, 0.14f, -3.0f, 0.10f, 0.07f);
      break;
    case Icon::kAmmo:  // Three rounds.
      for (const f32 x : {-0.46f, 0.0f, 0.46f}) {
        pen.Box(x - 0.15f, -0.08f, x + 0.15f, 0.50f);
        pen.Box(x - 0.15f, 0.56f, x + 0.15f, 0.66f);
        pen.Box(x - 0.13f, -0.62f, x + 0.13f, -0.14f, 0.13f, ImDrawFlags_RoundCornersTop);
      }
      break;
    case Icon::kMelee:  // A gun, and an arrow that turns it around.
      pen.Box(-0.62f, -0.40f, 0.52f, -0.12f, 0.04f);
      pen.Shape({{-0.60f, -0.14f}, {-0.26f, -0.14f}, {-0.40f, 0.42f}, {-0.72f, 0.42f}});
      pen.Arc(-0.18f, -0.04f, 0.17f, 0.0f, 1.9f, 0.07f);
      pen.Arc(0.22f, 0.20f, 0.36f, 0.1f, 2.0f, 0.10f);
      pen.Shape({{0.58f, 0.00f}, {0.76f, 0.28f}, {0.40f, 0.28f}});
      break;
    case Icon::kRun:
      pen.Dot(0.26f, -0.60f, 0.16f);
      pen.Line({{0.12f, -0.30f}, {-0.08f, 0.14f}}, 0.22f);
      pen.Line({{0.12f, -0.30f}, {0.36f, -0.06f}, {0.60f, -0.18f}}, 0.12f);
      pen.Line({{0.08f, -0.32f}, {-0.30f, -0.34f}, {-0.46f, -0.06f}}, 0.12f);
      pen.Line({{-0.06f, 0.14f}, {0.26f, 0.34f}, {0.16f, 0.72f}}, 0.15f);
      pen.Line({{-0.08f, 0.14f}, {-0.24f, 0.48f}, {-0.62f, 0.52f}}, 0.15f);
      break;
    case Icon::kPause:
      pen.Box(-0.40f, -0.52f, -0.12f, 0.52f, 0.05f);
      pen.Box(0.12f, -0.52f, 0.40f, 0.52f, 0.05f);
      break;
    case Icon::kFinish:  // A skull.
      pen.Dot(0, -0.16f, 0.52f);
      pen.Box(-0.30f, 0.20f, 0.30f, 0.62f, 0.08f);
      hole.Dot(-0.21f, -0.10f, 0.14f);
      hole.Dot(0.21f, -0.10f, 0.14f);
      hole.Shape({{0, 0.08f}, {0.08f, 0.24f}, {-0.08f, 0.24f}});
      hole.Box(-0.13f, 0.40f, -0.08f, 0.62f);
      hole.Box(0.08f, 0.40f, 0.13f, 0.62f);
      break;
    case Icon::kUp:
      pen.Shape({{0, -0.50f}, {0.52f, 0.34f}, {-0.52f, 0.34f}});
      break;
    case Icon::kRight:
      pen.Shape({{0.50f, 0}, {-0.34f, 0.52f}, {-0.34f, -0.52f}});
      break;
    case Icon::kDown:
      pen.Shape({{0, 0.50f}, {-0.52f, -0.34f}, {0.52f, -0.34f}});
      break;
    case Icon::kAccept:
      pen.Line({{-0.52f, 0.04f}, {-0.14f, 0.42f}, {0.54f, -0.40f}}, 0.22f);
      break;
    case Icon::kBack:  // An arrow that turns back.
      pen.Line({{-0.30f, -0.26f}, {0.22f, -0.26f}}, 0.18f);
      pen.Arc(0.22f, 0.08f, 0.34f, -1.571f, 1.571f, 0.18f);
      pen.Line({{0.22f, 0.42f}, {-0.36f, 0.42f}}, 0.18f);
      pen.Shape({{-0.70f, -0.26f}, {-0.26f, -0.60f}, {-0.26f, 0.08f}});
      break;
    case Icon::kLeft:
      pen.Shape({{-0.50f, 0}, {0.34f, -0.52f}, {0.34f, 0.52f}});
      break;
  }
}

}  // namespace condemned::touch
