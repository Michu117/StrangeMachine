// condemned - ReXGlue Recompiled Project

#include <filesystem>

#include <rex/app/app.h>
#include <rex/app/title_app.h>
#include <rex/kernel/title_paths.h>
#include <rex/string/text.h>

#include "generated/default/condemned_init.h"
#include "frame_log.h"
#include "launcher.h"
#include "menu_input.h"
#include "menu_overlay.h"
#include "mouse_look.h"

class CondemnedApp : public rex::app::TitleApp {
 public:
  CondemnedApp() : TitleApp("condemned", GetRecompiledModule()) {}

  // Shows the launcher, then runs the game, until the player quits from either.
  void RunAll() {
    bool show = launcher_settings_.show.Get();
    do {
      open_launcher_ = false;
      RunLauncher(show);
      show = true;
      if (!LaunchTitle()) {
        return;
      }
      if (!rex::app::IsShutdownRequested()) {
        AttachControls();
      }
      while (!open_launcher_ && RunFrame()) {
      }
      DetachControls();
      if (open_launcher_) {
        UnloadTitle();
      }
    } while (open_launcher_ && !rex::app::IsShutdownRequested());
  }

 protected:
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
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
    return condemned::SetPcControlDefaults(settings);
  }

  rex::Result<void> OnInit() override {
    if (auto result = TitleApp::OnInit(); !result) {
      return result;
    }
    condemned::OpenFrameLog(stats_.frame_log.Get());
    return {};
  }

  void OnShutdown() override {
    DetachControls();
    condemned::CloseFrameLog();
    TitleApp::OnShutdown();
  }

 private:
  void RunLauncher(bool show) {
    const std::filesystem::path folder = GetTitleRuntime().GetTitlePaths().game_root.Get();
    if (!GetUI().HasWindow() || (!show && condemned::IsGameFolder(folder))) {
      return;
    }
    condemned::Launcher launcher(GetUI(), launcher_settings_, controls_, folder);
    if (!GetArgs().empty()) {
      launcher.Install(rex::string::to_path(GetArgs().front()));
    }
    auto guard = GetUI().AddDialog(launcher);
    while (!launcher.IsFinished() && RunFrame()) {
    }
  }

  void DetachControls() {
    condemned::AttachMenuInput(nullptr, nullptr);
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
      condemned::AttachMenuInput(&GetUI(), &overlay_);
    }
  }

  condemned::ControlSettings controls_;
  condemned::LauncherSettings launcher_settings_;
  condemned::StatsSettings stats_;
  bool open_launcher_ = false;  // UI thread. The player asked for it in the quit question.
  condemned::MenuOverlay overlay_{[this] { open_launcher_ = true; }};
  rex::ScopeGuard overlay_guard_;
};

static int CondemnedMain(CondemnedApp& app, const rex::CLIArgList& args) {
  if (app.Init(args)) {
    app.RunAll();
  }
  return app.Shutdown();
}
REX_TITLE_APP_MAIN(CondemnedApp, CondemnedMain)
