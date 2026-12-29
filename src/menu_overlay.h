// The pointer drawn over the menus and the quit question.

#pragma once

#include <atomic>
#include <functional>
#include <utility>

#include <rex/types.h>
#include <rex/ui/ui_system.h>

#include "launcher_art.h"

namespace condemned {

// The menus are laid out on a canvas of this size.
constexpr f32 kCanvasWidth = 1280.0f;
constexpr f32 kCanvasHeight = 720.0f;

class MenuOverlay final : public rex::ui::DialogBase {
 public:
  // The function runs when the player asks for the launcher in the quit question.
  explicit MenuOverlay(std::function<void()> open_launcher)
      : open_launcher_(std::move(open_launcher)) {}

  // UI thread, before the overlay is shown.
  void SetFonts(art::Fonts fonts) { fonts_ = fonts; }

  // Any thread. Position on the menu canvas.
  void ShowPointer(f32 x, f32 y);
  void HidePointer() { pointer_visible_ = false; }
  // UI thread, while the overlay is not shown.
  void Reset() {
    pointer_visible_ = false;
    quit_open_ = false;
    quit_ready_ = false;
    by_pad_ = false;
  }

  // While a pad answers, the pads must keep working, so the caller hides them from the game.
  void AskToQuit(bool by_pad) {
    by_pad_ = by_pad;
    quit_open_ = true;
  }
  bool IsPadAnswering() const { return quit_open_ && by_pad_; }

  // Width of the picture in the window, in pixels, and 0 before the first frame.
  // The picture of the game brings its own paints, and this is drawn with each of them. Painting
  // without a pause takes a whole core.
  bool NeedsContinuousPaint() const override { return quit_open_; }
  f32 GetPictureWidth() const { return picture_width_; }
  // From a place on the screen, as shares of its size, to the canvas of the menus.
  f32 ToCanvasX(f32 share) const { return (share - left_share_) * canvas_width_; }
  f32 ToCanvasY(f32 share) const { return (share - top_share_) * canvas_height_; }

  bool Draw(ImGuiIO& io) override;
  bool WantsExclusiveInput() const override { return quit_open_ && !by_pad_; }

 private:
  enum class QuitChoice { kQuit, kLauncher, kCancel };

  void DrawPointer(f32 x, f32 y, f32 scale);
  void DrawQuit(ImGuiIO& io, f32 left, f32 top, f32 scale);

  std::atomic<bool> pointer_visible_{false};
  std::atomic<f32> x_{0.0f};
  std::atomic<f32> y_{0.0f};
  std::atomic<f32> picture_width_{0.0f};
  std::atomic<f32> left_share_{0.0f};
  std::atomic<f32> top_share_{0.0f};
  std::atomic<f32> canvas_width_{0.0f};  // Of the whole screen.
  std::atomic<f32> canvas_height_{0.0f};
  std::atomic<bool> quit_open_{false};
  std::atomic<bool> by_pad_{false};

  // UI thread only.
  bool quit_ready_ = false;  // The keys that opened the question were released.
  QuitChoice quit_choice_ = QuitChoice::kQuit;
  std::function<void()> open_launcher_;
  art::Fonts fonts_;
};

}  // namespace condemned
