// The window shown before the game: installs the disc, changes settings and starts the game.

#pragma once

#include <array>
#include <filesystem>
#include <string>

#include <rex/hid/input_system.h>
#include <rex/setting.h>
#include <rex/settings_registry.h>
#include <rex/types.h>
#include <rex/ui/ui_system.h>

#include "game_config.h"
#include "screen_copies.h"
#include "game_build.h"
#include "game_install.h"
#include "launcher_art.h"
#include "text.h"

namespace condemned {

class ControlSettings;

class LauncherSettings : public rex::SettingOwner {
 public:
  LauncherSettings() : SettingOwner("launcher") {}

  REX_SETTING(bool, show, true, "Show the launcher before the game");
  REX_SETTING(std::string, player_name, "", "Name of the player, up to 15 letters, empty for \"User\"");
  REX_SETTING(std::string, graphics_card, "",
              "Name of the graphics card, empty for the dedicated one");
  REX_SETTING(i32, resolution, 1,
              "Resolution: 1 is 1280x720, 2 is 2560x720, 3 is 2560x1440, 4 is 3840x2160, "
              "5 is 1024x576, 6 is 896x504",
              rex::Range{1, 6});
  REX_SETTING(bool, antialiasing, kDefaultAntialiasing, "Smooth the edges, as the game does");
  REX_SETTING(bool, layered_effects, kDefaultLayeredEffects,
              "Veils of light and shadow bend the ones behind them, as the game does");
  REX_SETTING(i32, frame_rate, kOriginalFrameRate, "Frame rate limit of the game",
              rex::Range{30, 240});
  REX_SETTING(i32, field_of_view, kOriginalFieldOfView,
              "Field of view in degrees, from side to side in 16:9", rex::Range{80, 120});
  REX_SETTING(i32, screen_shape, 1, "Shape of the picture: 1 is 16:9, 2 is 21:9, 3 is 32:9",
              rex::Range{1, 3});
};

// The size that the game draws, and how many times the driver draws its width and its height.
struct Resolution {
  i32 width;
  i32 height;
  i32 scale_x;
  i32 scale_y;
};
// Doubling only the width removes most of the jagged edges for half the work of doubling both.
inline constexpr std::array<Resolution, 6> kResolutions = {{{1280, 720, 1, 1},
                                                            {1280, 720, 2, 1},
                                                            {1280, 720, 2, 2},
                                                            {1280, 720, 3, 3},
                                                            {1024, 576, 1, 1},
                                                            {896, 504, 1, 1}}};
// The choices from the smallest to the largest. Their numbers are in the config files of players.
// The two small ones are for tests: the menus and the borders of the picture still expect 1280x720.
inline constexpr std::array<i32, 4> kResolutionOrder = {1, 2, 3, 4};

class Launcher final : public rex::ui::DialogBase {
 public:
  // The folder is where the game is, or where it will be installed.
  Launcher(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input, art::Fonts fonts, LauncherSettings& settings, ControlSettings& controls,
           std::filesystem::path game_folder);
  ~Launcher() override;

  // Installs from this image at once, as if the player had chosen it.
  void Install(const std::filesystem::path& image);

  // True once the player started the game, or the setup program made it.
  bool IsFinished() const { return finished_; }

  bool Draw(ImGuiIO& io) override;
  // Exclusive input would hide the pads from us as well, and no game runs behind this window.
  bool WantsExclusiveInput() const override { return false; }

 private:
  enum class Page { kInstall, kMain, kGraphics, kSettings, kControls, kBuild, kTouch, kRestore };

  void DrawInstall(f32 width);
  void DrawBuild(f32 width);
  void DrawProgress(f32 progress, f32 width);
  void DrawError(const std::string& error, f32 width);
  void DrawMain(f32 width);
  void DrawGraphics(f32 width);
  void DrawSettings(f32 width);
  // The pages of settings: a label and its control on each row.
  void BeginRows();
  void Label(Text text, f32 width);
  void FollowItem();
  void Help(Text text, f32 width);
  void EndRows(f32 width);
  void DrawControls(f32 width);
  void DrawTouch(f32 width);
  // Full screen, without the notice.
  void DrawArrange(ImGuiIO& io, f32 scale);
  void DrawRestore(f32 width);
  void BackUp();
  void ChooseBackup();
  void DrawKey(size_t action, f32 width);
  // Gives the pressed key to the action that waits for one.
  void TakeKey();
  // Off while an action waits for its key: the arrows and Enter can be that key.
  void SetNavigation(bool on);
  void ChooseImage();
  art::Light MoveLight(ImGuiIO& io, f32 scale);
  // A line of the notice that can be chosen. It turns light when selected.
  bool Item(Text text, f32 width);
  void Save();

  rex::ui::IUISystem& ui_;
  rex::hid::IInputSystem& input_;
  LauncherSettings& settings_;
  ControlSettings& controls_;
  std::filesystem::path game_folder_;
  GameInstall install_;
  GameBuild build_;
  art::Fonts fonts_;
  art::Wall wall_;
  f32 scale_ = 1.0f;
  // Height of the words on each page, from the last frame, for a scale of 1. The first values are
  // close, so that a page does not jump when it opens.
  std::array<f32, 8> height_{400.0f, 460.0f, 470.0f, 430.0f, 560.0f, 400.0f, 400.0f, 330.0f};
  ImVec2 light_{0, 0};
  f32 age_ = 0;                  // Seconds since the window opened.
  f32 selected_y_ = 0;           // Middle of the item that has the keyboard.
  bool by_mouse_ = false;        // The last input came from the mouse.
  Page page_ = Page::kMain;
  ImGuiConfigFlags flags_before_ = 0;
  // A list was open or a slider held in the last frame: Escape and B leave that, not the page.
  bool was_busy_ = false;
  bool choosing_ = false;
  bool arranging_ = false;       // The player moves the touch buttons.
  std::filesystem::path backup_;  // Waits for the answer to the question.
  bool finished_ = false;
  f32 key_offset_ = 0;           // Left of the column of keys being drawn.
  i32 waiting_action_ = -1;      // The action that gets the next key.
  i32 changed_action_ = -1;      // Gets the keyboard focus back.
  bool was_working_ = false;
  bool focus_ = true;  // Move the keyboard focus to the first item of the page.
};

}  // namespace condemned
