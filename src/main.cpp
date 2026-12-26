// condemned - ReXGlue Recompiled Project

#include <rex/app/title_app.h>

#include "generated/default/condemned_init.h"

class CondemnedApp : public rex::app::TitleApp {
 public:
  CondemnedApp() : TitleApp("condemned", GetRecompiledModule()) {}
};

REX_TITLE_APP(CondemnedApp)
