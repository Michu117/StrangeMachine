// The window shown before the game: installs the disc, changes settings and starts the game.

#pragma once

#include <array>
#include <filesystem>
#include <string>

#include <rex/setting.h>
#include <rex/settings_registry.h>
#include <rex/types.h>
#include <rex/ui/ui_system.h>

#include "game_install.h"
#include "launcher_art.h"
#include "text.h"

namespace condemned {

class ControlSettings;

class LauncherSettings : public rex::SettingOwner {
 public:
  LauncherSettings() : SettingOwner("launcher") {}

  REX_SETTING(bool, show, true, "Show the launcher before the game");
  REX_SETTING(std::string, graphics_card, "",
              "Name of the graphics card, empty for the dedicated one");
};

class Launcher final : public rex::ui::DialogBase {
 public:
  // The folder is where the game is, or where it will be installed.
  Launcher(rex::ui::IUISystem& ui, art::Fonts fonts, LauncherSettings& settings, ControlSettings& controls,
           std::filesystem::path game_folder);
  ~Launcher() override;

  // Installs from this image at once, as if the player had chosen it.
  void Install(const std::filesystem::path& image);

  // True once the player started the game.
  bool IsFinished() const { return finished_; }

  bool Draw(ImGuiIO& io) override;
  bool WantsExclusiveInput() const override { return true; }

 private:
  enum class Page { kInstall, kMain, kSettings };

  void DrawInstall(f32 width);
  void DrawMain(f32 width);
  void DrawSettings(f32 width);
  void ChooseImage();
  art::Light MoveLight(ImGuiIO& io, f32 scale);
  // A line of the notice that can be chosen. It turns light when selected.
  bool Item(Text text, f32 width);
  void Save();

  rex::ui::IUISystem& ui_;
  LauncherSettings& settings_;
  ControlSettings& controls_;
  std::filesystem::path game_folder_;
  GameInstall install_;
  art::Fonts fonts_;
  art::Wall wall_;
  f32 scale_ = 1.0f;
  // Height of the words on each page, from the last frame, for a scale of 1. The first values are
  // close, so that a page does not jump when it opens.
  std::array<f32, 3> height_{400.0f, 340.0f, 476.0f};
  ImVec2 light_{0, 0};
  f32 age_ = 0;                  // Seconds since the window opened.
  f32 selected_y_ = 0;           // Middle of the item that has the keyboard.
  bool by_mouse_ = false;        // The last input came from the mouse.
  Page page_ = Page::kMain;
  bool keyboard_was_on_ = false;
  bool choosing_ = false;
  bool finished_ = false;
  bool focus_ = true;  // Move the keyboard focus to the first item of the page.
};

}  // namespace condemned
