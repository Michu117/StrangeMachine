// condemned - ReXGlue Recompiled Project

#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <rex/app/app.h>
#include <rex/app/title_app.h>
#include <rex/platform.h>
#include <rex/filesystem/mount.h>
#include <rex/kernel/title_paths.h>
#include <rex/logging/log_category.h>
#include <rex/path_settings.h>
#include <rex/settings_registry.h>
#include <rex/string/text.h>

#include "away.h"
#include "generated/default/condemned_init.h"
#include "frame_log.h"
#include "game_build.h"
#include "game_config.h"
#include "graphics_card.h"
#include "key_bindings.h"
#include "launcher.h"
#include "menu_input.h"
#include "menu_overlay.h"
#include "mouse_look.h"
#include "package.h"
#include "player_name.h"
#include "render_size.h"
#include "screen_effect.h"
#include "system_name.h"
#include "touch_controls.h"
#include "version.h"
#include "wide_screen.h"

class CondemnedApp : public rex::app::TitleApp {
 public:
  CondemnedApp() : TitleApp("condemned", GetRecompiledModule()) {}

  // Shows the launcher, then runs the game, until the player quits from either.
  void RunAll() {
    if (condemned::IsSetupProgram()) {
      RunLauncher(true);
      if (rex::app::IsShutdownRequested()) {
        return;
      }
      if constexpr (REX_PLATFORM_ANDROID) {
        rex::app::RequestReload();  // Starts again in this process, now with the game library.
      } else {
        rex::app::RequestShutdown(condemned::kGameReadyExitCode);
      }
      return;
    }
    bool show = launcher_settings_.show.Get() && !std::exchange(play_now_, false);
    do {
      open_launcher_ = false;
      RunLauncher(show);
      show = true;
      if (!rex::app::IsShutdownRequested() && NeedsOtherDriver()) {
        // The graphics driver takes its card and resolution when it starts. This starts the systems again in the
        // same process, and the player already asked to play.
        play_now_ = true;
        rex::app::RequestReload();
        return;
      }
      ApplyGameConfig();
      if (!LaunchTitle()) {
        return;
      }
      if (!rex::app::IsShutdownRequested()) {
        AttachControls();
      }
      while (!open_launcher_ && RunFrame()) {
        UpdatePresentAspect();
      }
      DetachControls();
      if (open_launcher_) {
        UnloadTitle();
      }
    } while (open_launcher_ && !rex::app::IsShutdownRequested());
  }

 protected:
  void OnModules(std::vector<std::string>& modules) override {
    TitleApp::OnModules(modules);
    ResetForSecondRun([](std::string_view name) { return name.starts_with("app."); });
  }

  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    // Not the settings of the app: Init has just set their defaults.
    ResetForSecondRun([](std::string_view name) { return !name.starts_with("app."); });
    if (auto result = TitleApp::OnConfigure(settings); !result) {
      return result;
    }
    if (auto result = settings.Register(controls_); !result) {
      return result;
    }
    if (auto result = settings.Register(stats_); !result) {
      return result;
    }
    if (auto result = settings.Register(launcher_settings_); !result) {
      return result;
    }
    // The launcher installs the game here. A developer build passes its own folder.
    if (auto result = settings.SetText(rex::SettingLayer::kTitle, "title.game_root",
                                       "{app.root}/game");
        !result) {
      return result;
    }
    // The console's own dialogs, such as the choice of a storage device, answer themselves.
    condemned::touch::LetThreadSleep();
    if constexpr (REX_PLATFORM_ANDROID) {
      // Wait for the screen. Else the touch controls are drawn as often as the phone can, which takes
      // a whole core and part of the GPU, heats the phone and slows the game down.
      for (const char* mode : {"gpu.vulkan.allow_present_mode_mailbox",
                               "gpu.vulkan.allow_present_mode_immediate",
                               "gpu.vulkan.allow_present_mode_fifo_relaxed"}) {
        static_cast<void>(settings.SetText(rex::SettingLayer::kTitle, mode, "false"));
      }
      // A phone accepts six channels and mixes them down itself, and there voices, which are on the
      // center channel, can get lost. Our own mix keeps them.
      static_cast<void>(settings.SetText(rex::SettingLayer::kTitle, "apu.force_stereo", "true"));
    }
    if (auto result = settings.SetText(rex::SettingLayer::kTitle, "kernel.headless", "true");
        !result) {
      return result;
    }
    // By default the SDK shows no frame while a new pipeline compiles, which froze the
    // picture for up to a second when an effect appeared for the first time.
    if (auto result = settings.SetText(rex::SettingLayer::kTitle,
                                       "gpu.vulkan.async_skip_incomplete_frames", "false");
        !result) {
      return result;
    }
    // Players of a package get a short log: warnings, errors, crashes and what LogSession writes.
    // The files that the game looks for in vain are routine warnings of the kernel.
    if (IsPackaged()) {
      for (const auto& [name, value] : {std::pair{"log.level", "warn"},
                                        std::pair{"log.categories.kernel", "error"}}) {
        if (auto result = settings.SetText(rex::SettingLayer::kTitle, name, value); !result) {
          return result;
        }
      }
    }
    card_guard_ = launcher_settings_.graphics_card.Bind([this, &settings](const std::string& name) {
      condemned::ApplyGraphicsCard(settings, GetCommandLine(), name);
    });
    resolution_guard_ = launcher_settings_.resolution.Bind([&settings](i32 choice) {
      // Fails for a value from the command line, which wins, and while a driver runs.
      const condemned::Resolution size =
          condemned::kResolutions[static_cast<size_t>(choice - 1)];
      static_cast<void>(settings.SetText(rex::SettingLayer::kTitle, "gpu.resolution_scale_x",
                                         std::to_string(size.scale_x)));
      static_cast<void>(settings.SetText(rex::SettingLayer::kTitle, "gpu.resolution_scale_y",
                                         std::to_string(size.scale_y)));
    });
    return condemned::SetDefaultKeys(settings);
  }

  rex::Result<void> OnInit() override {
    if (auto result = TitleApp::OnInit(); !result) {
      return result;
    }
    condemned::OpenFrameLog(stats_.frame_log.Get());
    if (GetUI().HasWindow()) {
      fonts_ = condemned::art::AddFonts(GetUI());
      overlay_.SetFonts(fonts_);
    }
    resolution_ = launcher_settings_.resolution.Get();
    card_ = condemned::FindGraphicsCard(launcher_settings_.graphics_card.Get());
    LogSession();
    const auto text = [](std::string_view name) {
      const auto setting = REX_SETTINGS().Find(name);
      return setting ? (*setting)->GetText() : std::string("unknown");
    };
    REXLOG_INFO("Graphics device {}, resolution scale {}x{}, texture fetch {}, depth rounding {} and {}",
                text(condemned::kCardSetting), text("gpu.resolution_scale_x"),
                text("gpu.resolution_scale_y"),
                text("gpu.xenos.texture_fetch"),
                text("gpu.xenos.depth_float24_round"),
                text("gpu.xenos.depth_float24_convert_in_pixel_shader"));
    return {};
  }

  void OnShutdown() override {
    DetachControls();
    condemned::CloseFrameLog();
    TitleApp::OnShutdown();
  }

 private:
  static bool IsPackaged() { return condemned::GetPackage().has_value(); }

  // What a report of a problem needs first. A warning, so that the short log has it too.
  void LogSession() {
    const condemned::Resolution size =
        condemned::kResolutions[static_cast<size_t>(resolution_ - 1)];
    REXLOG_WARN("Strange Machine {}{}, {}, {}, {}x{}, {} FPS, field of view {}",
                condemned::kVersion, condemned::IsSetupProgram() ? " setup" : "", condemned::GetSystemName(),
                card_ ? card_->name : std::string("no graphics card"),
                size.width * size.scale_x, size.height * size.scale_y, launcher_settings_.frame_rate.Get(),
                launcher_settings_.field_of_view.Get());
  }

  // A second run in this process keeps the settings of the first, and setting a default then fails
  // for a setting that the command line holds. Start as the first run did: the choices of the
  // player are in the config file.
  static void ResetForSecondRun(bool (*matches)(std::string_view name)) {
    if (play_now_) {
      for (rex::SettingBase* setting : REX_SETTINGS().Enumerate()) {
        if (matches(setting->GetName())) {
          static_cast<void>(setting->Reset());
        }
      }
    }
  }

  void RunLauncher(bool show) {
    const std::filesystem::path folder = GetTitleRuntime().GetTitlePaths().game_root.Get();
    if (!GetUI().HasWindow() || (!show && condemned::IsGameFolder(folder))) {
      return;
    }
    condemned::Launcher launcher(GetUI(), GetInput(), fonts_, launcher_settings_, controls_, folder);
    if (!GetArgs().empty()) {
      launcher.Install(rex::string::to_path(GetArgs().front()));
    }
    auto guard = GetUI().AddDialog(launcher);
    while (!launcher.IsFinished() && RunFrame()) {
    }
  }

  // True when the player chose another card or resolution than the driver started with.
  bool NeedsOtherDriver() const {
    if (!GetCommandLine().Has("gpu.resolution_scale_x") &&
        launcher_settings_.resolution.Get() != resolution_) {
      return true;
    }
    return !GetCommandLine().Has(condemned::kCardSetting) &&
           condemned::FindGraphicsCard(launcher_settings_.graphics_card.Get()) != card_;
  }

  // Everything that the game takes when it starts.
  void ApplyGameConfig() {
    const condemned::GameConfig config{launcher_settings_.frame_rate.Get(),
                                       launcher_settings_.field_of_view.Get(),
                                       launcher_settings_.antialiasing.Get()};
    const condemned::Resolution size =
        condemned::kResolutions[static_cast<size_t>(launcher_settings_.resolution.Get() - 1)];
    condemned::SetRenderSize(size.width, size.height);
    condemned::SetSmoothEdges(launcher_settings_.antialiasing.Get());
    condemned::SetLayeredEffects(launcher_settings_.layered_effects.Get());
    std::vector<rex::filesystem::MountSource> overlays;
    if (config != condemned::GameConfig{}) {
      const std::filesystem::path folder = REX_PATHS().user_root.Get() / "overlay";
      if (auto written = condemned::WriteGameConfig(
              GetTitleRuntime().GetTitlePaths().game_root.Get(), folder, config);
          written) {
        overlays.push_back({folder, nullptr});
      } else {
        REXLOG_WARN("{}", written.error().message);
      }
    }
    static_cast<void>(GetTitleRuntime().SetVFSOverlays(std::move(overlays)));
    // The game waits for the vertical blank of the console, 60 times per second. A faster one does
    // not change the speed of the game.
    static_cast<void>(
        REX_SETTINGS().SetText(rex::SettingLayer::kTitle, "gpu.vblank_rate",
                               std::to_string(config.frame_rate > 60 ? config.frame_rate : 0)));
    condemned::SetScreenShape(GetScreenShape());
    condemned::SetPlayerName(launcher_settings_.player_name.Get());
  }

  const condemned::ScreenShape& GetScreenShape() const {
    return condemned::kScreenShapes[static_cast<size_t>(launcher_settings_.screen_shape.Get() - 1)];
  }

  // Menus keep 16:9, also on a wide screen.
  void UpdatePresentAspect() {
    const bool wide = condemned::IsShowingLevel() && GetScreenShape().scale != 1.0f;
    if (wide != presents_wide_) {
      presents_wide_ = wide;
      static_cast<void>(REX_SETTINGS().SetText(rex::SettingLayer::kTitle, "gpu.xenos.present_aspect",
                                               wide ? GetScreenShape().present : ""));
    }
  }

  void DetachControls() {
    condemned::AttachMenuInput(nullptr, nullptr);
    away_guard_ = {};
    touch_guard_ = {};
    overlay_guard_ = {};
    overlay_.Reset();
    condemned::AttachMouseLook(nullptr, nullptr);
    if (GetUI().HasWindow()) {
      GetInput().SetPointerMode(rex::PointerMode::kFree);
    }
  }

  void AttachControls() {
    if (controls_.mouse_look.Get()) {
      GetInput().SetPointerMode(rex::PointerMode::kLocked);
    }
    condemned::AttachMouseLook(&GetInput(), &controls_);
    if (GetUI().HasWindow()) {
      overlay_guard_ = GetUI().AddDialog(overlay_);
      condemned::touch::SetLayout(controls_.touch_layout.Get());
      touch_guard_ = condemned::touch::Listen();
      away_guard_ = condemned::away::Listen([this](bool paused) {
        GetTitleRuntime().SetAudioPaused(paused);
      });
      condemned::AttachMenuInput(&GetUI(), &overlay_);
    }
  }

  condemned::ControlSettings controls_;
  condemned::LauncherSettings launcher_settings_;
  condemned::StatsSettings stats_;
  rex::ScopeGuard card_guard_;
  rex::ScopeGuard resolution_guard_;
  rex::ScopeGuard away_guard_;
  bool presents_wide_ = false;
  i32 resolution_ = 1;  // The one the driver started with.
  condemned::art::Fonts fonts_;
  const condemned::GraphicsCard* card_ = nullptr;
  static inline bool play_now_ = false;  // Outlives the app when the systems start again.
  bool open_launcher_ = false;  // UI thread. The player asked for it in the quit question.
  condemned::MenuOverlay overlay_{[this] { open_launcher_ = true; }};
  rex::ScopeGuard overlay_guard_;
  rex::ScopeGuard touch_guard_;
};

static int CondemnedMain(CondemnedApp& app, const rex::CLIArgList& args) {
  if (app.Init(condemned::PrepareRun(args))) {
    app.RunAll();
  }
  return app.Shutdown();
}
REX_TITLE_APP_MAIN(CondemnedApp, CondemnedMain)
