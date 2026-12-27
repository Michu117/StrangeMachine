// The graphics cards of the computer and the one the game runs on.

#include "graphics_card.h"

#include <algorithm>
#include <charconv>

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

#include <rex/logging/log_category.h>
#include <rex/platform.h>
#include <rex/platform/dynlib.h>

namespace condemned {
namespace {

std::vector<GraphicsCard> ListCards() {
  std::vector<GraphicsCard> cards;
  rex::platform::DynamicLibrary library;
#if REX_PLATFORM_WIN32
  const char* const name = "vulkan-1.dll";
#else
  const char* const name = "libvulkan.so.1";
#endif
  if (!library.Load(name)) {
    return cards;
  }
  const auto get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(
      library.GetRawSymbol("vkGetInstanceProcAddr"));
  if (!get) {
    return cards;
  }
  const auto create = reinterpret_cast<PFN_vkCreateInstance>(get(nullptr, "vkCreateInstance"));
  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.apiVersion = VK_API_VERSION_1_0;
  VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  info.pApplicationInfo = &app;
  VkInstance instance = VK_NULL_HANDLE;
  if (!create || create(&info, nullptr, &instance) != VK_SUCCESS) {
    return cards;
  }
  const auto enumerate = reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(
      get(instance, "vkEnumeratePhysicalDevices"));
  const auto properties = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(
      get(instance, "vkGetPhysicalDeviceProperties"));
  const auto destroy =
      reinterpret_cast<PFN_vkDestroyInstance>(get(instance, "vkDestroyInstance"));
  u32 count = 0;
  if (enumerate && properties && enumerate(instance, &count, nullptr) == VK_SUCCESS) {
    std::vector<VkPhysicalDevice> devices(count);
    if (enumerate(instance, &count, devices.data()) >= VK_SUCCESS) {
      for (u32 i = 0; i < count; ++i) {
        VkPhysicalDeviceProperties p{};
        properties(devices[i], &p);
        if (p.deviceType != VK_PHYSICAL_DEVICE_TYPE_CPU) {
          cards.push_back({static_cast<i32>(i), p.deviceName,
                           p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU,
                           p.vendorID == 0x10DE});
        }
      }
    }
  }
  if (destroy) {
    destroy(instance, nullptr);
  }
  return cards;
}

}  // namespace

const std::vector<GraphicsCard>& GetGraphicsCards() {
  static const std::vector<GraphicsCard> cards = ListCards();
  return cards;
}

const GraphicsCard* FindGraphicsCard(std::string_view name) {
  const auto& cards = GetGraphicsCards();
  auto found = std::ranges::find(cards, name, &GraphicsCard::name);
  if (found == cards.end()) {
    found = std::ranges::find(cards, true, &GraphicsCard::dedicated);
  }
  if (found == cards.end()) {
    found = cards.begin();
  }
  return found == cards.end() ? nullptr : &*found;
}

void ApplyGraphicsCard(rex::SettingsRegistry& settings, const rex::CLIArgList& args,
                       std::string_view name) {
  const GraphicsCard* card = FindGraphicsCard(name);
  if (const auto given = args.Get("gpu.vulkan.device")) {
    i32 index = -1;
    std::from_chars(given->data(), given->data() + given->size(), index);
    const auto& cards = GetGraphicsCards();
    const auto found = std::ranges::find(cards, index, &GraphicsCard::index);
    card = found == cards.end() ? nullptr : &*found;
  }
  // These calls fail for a value from a higher layer and while a driver runs. Both are right: the
  // player's value stays, and the next start of the driver reads the new one.
  const auto set = [&](std::string_view setting, std::string_view value) {
    if (auto result = settings.SetText(rex::SettingLayer::kTitle, setting, value); !result) {
      REXLOG_DEBUG("{}", result.error().GetDescription());
    }
  };
  set("gpu.vulkan.device", std::to_string(card ? card->index : -1));
  // With the fast shader math, the shadows of volumetric lights break into blocks on NVIDIA. The
  // exact math costs about 14 % there. See docs/progress.md.
  const bool exact = card && card->nvidia;
  set("gpu.xenos.texture_fetch", exact ? "exact" : "fast");
  set("gpu.xenos.depth_float24_round", exact ? "true" : "false");
  set("gpu.xenos.depth_float24_convert_in_pixel_shader", exact ? "true" : "false");
}

}  // namespace condemned
