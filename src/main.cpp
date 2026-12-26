// condemned - ReXGlue Recompiled Project

#include <rex/app/title_app.h>

#include "generated/default/condemned_init.h"
#include "frame_log.h"
#include "menu_input.h"
#include "menu_overlay.h"
#include "mouse_look.h"

class CondemnedApp : public rex::app::TitleApp {
 public:
  CondemnedApp() : TitleApp("condemned", GetRecompiledModule()) {}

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
    if (controls_.mouse_look.Get()) {
      GetInput().SetPointerMode(rex::PointerMode::kLocked);
    }
    condemned::AttachMouseLook(&GetInput(), &controls_);
    condemned::OpenFrameLog(stats_.frame_log.Get());
    if (GetUI().HasWindow()) {
      overlay_guard_ = GetUI().AddDialog(overlay_);
      condemned::AttachMenuInput(&GetUI(), &overlay_);
    }
    return {};
  }

  void OnShutdown() override {
    condemned::AttachMenuInput(nullptr, nullptr);
    overlay_guard_ = {};
    condemned::AttachMouseLook(nullptr, nullptr);
    condemned::CloseFrameLog();
    TitleApp::OnShutdown();
  }

 private:
  condemned::ControlSettings controls_;
  condemned::StatsSettings stats_;
  condemned::MenuOverlay overlay_;
  rex::ScopeGuard overlay_guard_;
};

REX_TITLE_APP(CondemnedApp)
