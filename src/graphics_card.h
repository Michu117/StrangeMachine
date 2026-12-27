// The graphics cards of the computer and the one the game runs on.

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <rex/cli.h>
#include <rex/platform.h>
#include <rex/settings_registry.h>
#include <rex/types.h>

namespace condemned {

// The SDK draws with Direct3D 12 on Windows and with Vulkan elsewhere, and each counts the cards its own way.
#if REX_PLATFORM_WIN32
inline constexpr const char* kCardSetting = "gpu.d3d12.adapter";
#else
inline constexpr const char* kCardSetting = "gpu.vulkan.device";
#endif

struct GraphicsCard {
  i32 index = -1;  // The number that kCardSetting takes.
  std::string name;
  bool dedicated = false;
  bool nvidia = false;
};

// The cards with a driver, without software renderers. Asks the system once.
const std::vector<GraphicsCard>& GetGraphicsCards();

// The card for a launcher.graphics_card value: the one with that name, or else the first
// dedicated card, or else the first card. Null when there is none.
const GraphicsCard* FindGraphicsCard(std::string_view name);

// Makes the driver use that card, with the shader settings it needs. Takes effect when the
// driver starts. A card given on the command line wins.
void ApplyGraphicsCard(rex::SettingsRegistry& settings, const rex::CLIArgList& args,
                       std::string_view name);

}  // namespace condemned
