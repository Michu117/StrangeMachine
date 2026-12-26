// An optional log of the time of every frame the game hands over, to measure performance.

#pragma once

#include <string>

#include <rex/setting.h>
#include <rex/types.h>

namespace condemned {

class StatsSettings : public rex::SettingOwner {
 public:
  StatsSettings() : SettingOwner("stats") {}

  REX_SETTING(std::string, frame_log, "", "File that gets the time of every frame, empty for none",
              rex::kInitOnly);
};

// Starts the log. Does nothing when the path is empty.
void OpenFrameLog(const std::string& path);
void CloseFrameLog();

}  // namespace condemned
