// The graphics cards of the computer and the one the game runs on.

#include "graphics_card.h"

#include <algorithm>
#include <charconv>

#include <rex/logging/log_category.h>
#include <rex/platform.h>

#if REX_PLATFORM_WIN32
#include <dxgi1_6.h>
#include <windows.h>
#include <wrl/client.h>

#include <rex/string/text.h>
#else
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

#include <rex/platform/dynlib.h>
#endif

namespace condemned {
namespace {

#if REX_PLATFORM_WIN32

std::vector<GraphicsCard> ListCards() {
  using Microsoft::WRL::ComPtr;
  std::vector<GraphicsCard> cards;
  ComPtr<IDXGIFactory1> factory;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
    return cards;
  }
  // Windows knows which card is the fast one. An integrated one can have memory of its own too.
  DXGI_ADAPTER_DESC1 fast{};
  ComPtr<IDXGIFactory6> chooser;
  ComPtr<IDXGIAdapter1> adapter;
  const bool known = SUCCEEDED(factory.As(&chooser)) &&
                     SUCCEEDED(chooser->EnumAdapterByGpuPreference(
                         0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter))) &&
                     SUCCEEDED(adapter->GetDesc1(&fast));
  for (UINT i = 0; factory->EnumAdapters1(i, adapter.ReleaseAndGetAddressOf()) == S_OK; ++i) {
    DXGI_ADAPTER_DESC1 card{};
    if (FAILED(adapter->GetDesc1(&card)) || (card.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
      continue;
    }
    cards.push_back({static_cast<i32>(i),
                     rex::string::ToUTF8(reinterpret_cast<const char16_t*>(card.Description)),
                     known && card.AdapterLuid.LowPart == fast.AdapterLuid.LowPart &&
                         card.AdapterLuid.HighPart == fast.AdapterLuid.HighPart,
                     card.VendorId == 0x10DE});
  }
  return cards;
}

#else

std::vector<GraphicsCard> ListCards() {
  std::vector<GraphicsCard> cards;
  rex::platform::DynamicLibrary library;
#if REX_PLATFORM_ANDROID
  constexpr const char* kLoader = "libvulkan.so";
#else
  constexpr const char* kLoader = "libvulkan.so.1";
#endif
  if (!library.Load(kLoader)) {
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

#endif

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
  if (const auto given = args.Get(kCardSetting)) {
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
#if REX_PLATFORM_WIN32
  // Without a card, -2 is the software renderer of Windows: slow, but the launcher can say so.
  constexpr i32 kNoCard = -2;
#else
  constexpr i32 kNoCard = -1;
#endif
  set(kCardSetting, std::to_string(card ? card->index : kNoCard));
  // With the fast shader math, the shadows of volumetric lights break into blocks on NVIDIA. The
  // exact math costs about 14 % there. See docs/progress.md.
  const bool exact = card && card->nvidia;
  set("gpu.xenos.texture_fetch", exact ? "exact" : "fast");
  set("gpu.xenos.depth_float24_round", exact ? "true" : "false");
  set("gpu.xenos.depth_float24_convert_in_pixel_shader", exact ? "true" : "false");
}

}  // namespace condemned
