// The window shown before the game: installs the disc, changes settings and starts the game.

#pragma once

#include <filesystem>
#include <string>

#include <rex/setting.h>
#include <rex/settings_registry.h>
#include <rex/types.h>
#include <rex/ui/ui_system.h>

#include "game_install.h"

struct ImFont;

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
  // Adds the launcher's font. Once for each start of the UI system.
  static ImFont* AddFont(rex::ui::IUISystem& ui);

  // The folder is where the game is, or where it will be installed.
  Launcher(rex::ui::IUISystem& ui, ImFont* font, LauncherSettings& settings, ControlSettings& controls,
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
  void Save();

  rex::ui::IUISystem& ui_;
  LauncherSettings& settings_;
  ControlSettings& controls_;
  std::filesystem::path game_folder_;
  GameInstall install_;
  ImFont* font_;
  Page page_ = Page::kMain;
  bool keyboard_was_on_ = false;
  bool choosing_ = false;
  bool finished_ = false;
  bool focus_ = true;  // Move the keyboard focus to the first item of the page.
};

}  // namespace condemned
