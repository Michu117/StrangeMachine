// The look of our own windows: a red condemnation notice on a tiled wall, seen by flashlight.

#include "launcher_art.h"

#include <algorithm>
#include <cmath>

namespace condemned::art {
namespace {

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
constexpr unsigned char kMedium[] = {
#embed "fonts/BarlowCondensed-Medium.ttf"
};
constexpr unsigned char kBold[] = {
#embed "fonts/BarlowCondensed-Bold.ttf"
};
#pragma clang diagnostic pop

constexpr int kCells = 3;           // Cells along the side of a tile, for smooth light.
constexpr f32 kAmbient = 0.13f;    // Light outside the beam.

struct Rgb {
  f32 r, g, b;
};
constexpr Rgb kTile{0.58f, 0.65f, 0.52f};
constexpr Rgb kPlaster{0.40f, 0.34f, 0.27f};
constexpr Rgb kWarm{1.12f, 1.02f, 0.80f};

ImU32 Pack(Rgb color, f32 light) {
  const auto byte = [](f32 v) { return static_cast<int>(std::clamp(v, 0.0f, 1.0f) * 255.0f); };
  return IM_COL32(byte(color.r * kWarm.r * light), byte(color.g * kWarm.g * light),
                  byte(color.b * kWarm.b * light), 255);
}

f32 Hash(int x, int y) {
  u32 h = static_cast<u32>(x) * 374761393u + static_cast<u32>(y) * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return static_cast<f32>((h ^ (h >> 16)) & 0xFFFFu) / 65535.0f;
}

f32 Noise(f32 x, f32 y) {
  const f32 fx = std::floor(x);
  const f32 fy = std::floor(y);
  const int ix = static_cast<int>(fx);
  const int iy = static_cast<int>(fy);
  const auto smooth = [](f32 t) { return t * t * (3 - 2 * t); };
  const f32 u = smooth(x - fx);
  const f32 v = smooth(y - fy);
  return std::lerp(std::lerp(Hash(ix, iy), Hash(ix + 1, iy), u),
                   std::lerp(Hash(ix, iy + 1), Hash(ix + 1, iy + 1), u), v);
}

// A patch where the tiles fell off.
bool IsMissing(int x, int y) {
  return Noise(static_cast<f32>(x) * 0.42f + 31.0f, static_cast<f32>(y) * 0.42f + 5.0f) > 0.76f;
}

}  // namespace

Fonts AddFonts(rex::ui::IUISystem& ui) {
  ImFontConfig config;
  config.FontDataOwnedByAtlas = false;
  const auto add = [&](const unsigned char* data, size_t size) {
    return ui.GetFonts().AddFontFromMemoryTTF(const_cast<unsigned char*>(data),
                                              static_cast<int>(size), 24.0f, &config);
  };
  return {add(kMedium, sizeof(kMedium)), add(kBold, sizeof(kBold))};
}

f32 Light::At(ImVec2 point) const {
  const f32 dx = point.x - center.x;
  const f32 dy = point.y - center.y;
  const f32 d = std::sqrt(dx * dx + dy * dy) / radius;
  if (d >= 1.0f) {
    return 0.0f;
  }
  // A flashlight: an even middle with a soft edge, and a brighter spot inside.
  const f32 edge = (1 - d) * (1 - d) * (1 + 2 * d);
  const f32 spot = d < 0.45f ? 1 - d / 0.45f : 0.0f;
  return power * std::min(edge * 0.82f + spot * 0.18f, 1.0f);
}

void Wall::Build(ImVec2 size, f32 tile) {
  size_ = size;
  tile_ = tile;
  columns_ = static_cast<int>(std::ceil(size.x / tile)) * kCells;
  rows_ = static_cast<int>(std::ceil(size.y / tile)) * kCells;
  grime_.resize(static_cast<size_t>(columns_ + 1) * static_cast<size_t>(rows_ + 1));
  colors_.resize(grime_.size());
  for (int y = 0; y <= rows_; ++y) {
    for (int x = 0; x <= columns_; ++x) {
      const f32 u = static_cast<f32>(x) / kCells;
      const f32 v = static_cast<f32>(y) / kCells;
      const f32 dirt = Noise(u * 0.55f, v * 0.55f) * 0.6f + Noise(u * 2.3f + 9, v * 2.3f) * 0.4f;
      // Water ran down the wall: thin across, long downwards.
      const f32 drip = std::max(Noise(u * 2.6f + 40, v * 0.22f) - 0.62f, 0.0f) * 1.5f;
      grime_[static_cast<size_t>(y * (columns_ + 1) + x)] =
          std::clamp(1.12f - dirt * 0.62f - drip, 0.18f, 1.0f);
    }
  }
}

void Wall::Draw(ImDrawList* list, ImVec2 size, f32 scale, const Light& light) {
  const f32 tile = 64.0f * scale;
  if (size.x != size_.x || size.y != size_.y || tile != tile_) {
    Build(size, tile);
  }
  const f32 cell = tile / kCells;
  std::vector<f32> lit(grime_.size());
  for (int y = 0; y <= rows_; ++y) {
    for (int x = 0; x <= columns_; ++x) {
      const size_t i = static_cast<size_t>(y * (columns_ + 1) + x);
      const ImVec2 at{static_cast<f32>(x) * cell, static_cast<f32>(y) * cell};
      lit[i] = grime_[i] * (kAmbient + light.At(at));
    }
  }
  const auto corner = [&](int x, int y) {
    return lit[static_cast<size_t>(y * (columns_ + 1) + x)];
  };
  const f32 line = std::max(1.0f, 1.6f * scale);
  for (int ty = 0; ty * kCells < rows_; ++ty) {
    for (int tx = 0; tx * kCells < columns_; ++tx) {
      const bool missing = IsMissing(tx, ty);
      const f32 shade = missing ? 0.72f : 0.84f + 0.26f * Hash(tx + 7, ty + 3);
      const Rgb color = missing ? kPlaster : kTile;
      for (int cy = 0; cy < kCells; ++cy) {
        for (int cx = 0; cx < kCells; ++cx) {
          const int x = tx * kCells + cx;
          const int y = ty * kCells + cy;
          const ImVec2 a{static_cast<f32>(x) * cell, static_cast<f32>(y) * cell};
          list->AddRectFilledMultiColor(a, {a.x + cell, a.y + cell},
                                        Pack(color, corner(x, y) * shade),
                                        Pack(color, corner(x + 1, y) * shade),
                                        Pack(color, corner(x + 1, y + 1) * shade),
                                        Pack(color, corner(x, y + 1) * shade));
        }
      }
      const ImVec2 a{static_cast<f32>(tx) * tile, static_cast<f32>(ty) * tile};
      const ImVec2 b{a.x + tile, a.y + tile};
      const f32 middle = corner(tx * kCells + 1, ty * kCells + 1);
      if (missing) {
        // The edge of the tiles above and to the left throws a shadow on the plaster.
        if (!IsMissing(tx, ty - 1)) {
          list->AddRectFilledMultiColor(a, {b.x, a.y + 9 * scale}, IM_COL32(0, 0, 0, 170),
                                        IM_COL32(0, 0, 0, 170), 0, 0);
        }
        if (!IsMissing(tx - 1, ty)) {
          list->AddRectFilledMultiColor(a, {a.x + 9 * scale, b.y}, IM_COL32(0, 0, 0, 150), 0, 0,
                                        IM_COL32(0, 0, 0, 150));
        }
        continue;
      }
      // Grout, and the bevel of the tile that catches the light.
      const ImU32 grout = Pack(kPlaster, middle * 0.28f);
      list->AddRectFilled({b.x - line, a.y}, b, grout);
      list->AddRectFilled({a.x, b.y - line}, b, grout);
      const ImU32 bevel = Pack({0.80f, 0.86f, 0.72f}, middle * 0.95f);
      list->AddRectFilled({a.x + line, a.y}, {b.x - 2 * line, a.y + line * 0.8f}, bevel);
      if (Hash(tx + 90, ty + 17) > 0.90f) {
        // A crack from one side to another.
        const f32 s = tile;
        const f32 k = Hash(tx, ty + 50);
        const ImVec2 path[] = {{a.x + s * (0.15f + 0.5f * k), a.y},
                               {a.x + s * (0.35f + 0.2f * k), a.y + s * 0.38f},
                               {a.x + s * (0.55f - 0.2f * k), a.y + s * 0.61f},
                               {a.x + s * (0.70f - 0.3f * k), b.y - line}};
        list->AddPolyline(path, 4, grout, 0, line);
      }
    }
  }
}

void DrawNotice(ImDrawList* list, ImVec2 a, ImVec2 b, f32 scale, const Light& light) {
  const ImVec2 middle{(a.x + b.x) / 2, (a.y + b.y) / 2};
  // The notice hangs just off the wall, so its shadow falls away from the light.
  const auto away = [&](f32 from, f32 to) {
    return std::clamp((from - to) * 0.03f, -16.0f * scale, 16.0f * scale);
  };
  const ImVec2 off{away(middle.x, light.center.x), away(middle.y, light.center.y) + 5 * scale};
  for (int i = 0; i < 4; ++i) {
    const f32 grow = static_cast<f32>(i) * 4 * scale;
    list->AddRectFilled({a.x + off.x - grow, a.y + off.y - grow},
                        {b.x + off.x + grow, b.y + off.y + grow}, IM_COL32(0, 0, 0, 62),
                        grow + 2 * scale);
  }

  // Lit in strips, and never so dark that the words are hard to read.
  constexpr int kColumns = 12;
  constexpr int kRows = 14;
  const ImVec2 step{(b.x - a.x) / kColumns, (b.y - a.y) / kRows};
  const auto color = [&](int x, int y) {
    const ImVec2 at{a.x + static_cast<f32>(x) * step.x, a.y + static_cast<f32>(y) * step.y};
    const f32 worn = 0.90f + 0.16f * Noise(static_cast<f32>(x) * 0.7f, static_cast<f32>(y) * 0.6f);
    return Pack({kNotice.x, kNotice.y, kNotice.z}, worn * (0.66f + 0.42f * light.At(at)));
  };
  for (int y = 0; y < kRows; ++y) {
    for (int x = 0; x < kColumns; ++x) {
      const ImVec2 at{a.x + static_cast<f32>(x) * step.x, a.y + static_cast<f32>(y) * step.y};
      list->AddRectFilledMultiColor(at, {at.x + step.x, at.y + step.y}, color(x, y),
                                    color(x + 1, y), color(x + 1, y + 1), color(x, y + 1));
    }
  }
  const f32 inset = 12 * scale;
  list->AddRect({a.x + inset, a.y + inset}, {b.x - inset, b.y - inset},
                ImGui::GetColorU32({kBone.x, kBone.y, kBone.z, 0.80f}), 0, 0, 2.5f * scale);

  // A nail in each corner.
  for (const ImVec2 at : {ImVec2{a.x + inset, a.y + inset}, ImVec2{b.x - inset, a.y + inset},
                          ImVec2{a.x + inset, b.y - inset}, ImVec2{b.x - inset, b.y - inset}}) {
    const f32 shine = 0.45f + 0.55f * light.At(at);
    list->AddCircleFilled({at.x + 1.5f * scale, at.y + 2.5f * scale}, 6.5f * scale,
                          IM_COL32(0, 0, 0, 120));
    list->AddCircleFilled(at, 5.5f * scale, Pack({0.42f, 0.40f, 0.36f}, shine));
    list->AddCircleFilled({at.x - 1.4f * scale, at.y - 1.4f * scale}, 2.0f * scale,
                          Pack({0.85f, 0.83f, 0.76f}, shine));
  }
}

}  // namespace condemned::art
