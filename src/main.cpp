// condemned - ReXGlue Recompiled Project

#include <rex/app/title_app.h>

#include "generated/default/condemned_init.h"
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
    return {};
  }

  void OnShutdown() override {
    condemned::AttachMouseLook(nullptr, nullptr);
    TitleApp::OnShutdown();
  }

 private:
  condemned::ControlSettings controls_;
};

REX_TITLE_APP(CondemnedApp)
