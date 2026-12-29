// A Vulkan layer that measures what the frames of a program cost on the graphics card.
//
// FRAMECOST_AT seconds after the start it measures FRAMECOST_FRAMES frames (default 4) and writes
// FRAMECOST_OUT: a line for each render pass, draw, dispatch, copy and barrier with its time. See
// tools/lab/framecost/run.sh and report.py. For the lab only: one device, one queue family.

#include <vulkan/vk_layer.h>
#include <vulkan/vulkan.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

constexpr uint32_t kMaxQueries = 60000;

struct Event {
  std::string text;
  uint32_t first;  // Its query. The next one marks its end.
};

struct ImageInfo {
  VkFormat format;
  VkExtent3D extent;
  VkSampleCountFlagBits samples;
};

std::recursive_mutex g_mutex;
PFN_vkGetInstanceProcAddr g_next_instance;
PFN_vkGetDeviceProcAddr g_next_device;
VkInstance g_instance;
VkDevice g_device;
VkQueue g_queue;
VkQueryPool g_pool;
float g_period = 1;
bool g_active = false;
bool g_finished = false;
int g_frames = 0;
uint32_t g_next_query = 0;
std::vector<Event> g_events;
std::unordered_map<VkImage, ImageInfo> g_images;
std::unordered_map<VkImageView, VkImage> g_views;
std::unordered_map<VkShaderModule, uint64_t> g_modules;
std::unordered_map<VkPipeline, std::string> g_pipelines;
std::unordered_map<VkCommandBuffer, VkPipeline> g_bound[2];
const auto g_start = std::chrono::steady_clock::now();

template <typename F>
F Next(const char* name) {
  return reinterpret_cast<F>(g_next_device(g_device, name));
}
#define NEXT(name) \
  static const auto next = Next<PFN_##name>(#name)

int GetNumber(const char* name, int fallback) {
  const char* text = std::getenv(name);
  return text ? std::atoi(text) : fallback;
}

// Everything the card did before this point is finished at the time that the query gets.
void Mark(VkCommandBuffer buffer, std::string text) {
  std::lock_guard lock(g_mutex);
  if (!g_active || g_next_query + 1 >= kMaxQueries) {
    return;
  }
  static const auto stamp = Next<PFN_vkCmdWriteTimestamp>("vkCmdWriteTimestamp");
  stamp(buffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, g_pool, g_next_query);
  g_events.push_back({std::move(text), g_next_query++});
}

std::string Describe(const VkRenderingAttachmentInfo* info) {
  if (!info || !info->imageView) {
    return "";
  }
  const ImageInfo image = g_images[g_views[info->imageView]];
  char text[128];
  std::snprintf(text, sizeof(text), " f%d@%dx:%s", image.format, image.samples,
                info->loadOp == VK_ATTACHMENT_LOAD_OP_LOAD ? "load" : "clear");
  return text;
}

VKAPI_ATTR void VKAPI_CALL CmdBeginRendering(VkCommandBuffer buffer, const VkRenderingInfo* info) {
  NEXT(vkCmdBeginRendering);
  std::string text = "pass " + std::to_string(info->renderArea.extent.width) + "x" +
                     std::to_string(info->renderArea.extent.height);
  {
    std::lock_guard lock(g_mutex);
    for (uint32_t i = 0; i < info->colorAttachmentCount; ++i) {
      text += Describe(&info->pColorAttachments[i]);
    }
    if (info->pDepthAttachment) {
      text += " depth" + Describe(info->pDepthAttachment);
    }
  }
  Mark(buffer, text);
  next(buffer, info);
}
VKAPI_ATTR void VKAPI_CALL CmdEndRendering(VkCommandBuffer buffer) {
  NEXT(vkCmdEndRendering);
  Mark(buffer, "endpass");
  next(buffer);
}
VKAPI_ATTR void VKAPI_CALL CmdBeginRenderPass(VkCommandBuffer buffer, const VkRenderPassBeginInfo* info,
                                              VkSubpassContents contents) {
  NEXT(vkCmdBeginRenderPass);
  Mark(buffer, "pass " + std::to_string(info->renderArea.extent.width) + "x" +
                   std::to_string(info->renderArea.extent.height) + " old");
  next(buffer, info, contents);
}
VKAPI_ATTR void VKAPI_CALL CmdEndRenderPass(VkCommandBuffer buffer) {
  NEXT(vkCmdEndRenderPass);
  Mark(buffer, "endpass");
  next(buffer);
}

VKAPI_ATTR void VKAPI_CALL CmdBindPipeline(VkCommandBuffer buffer, VkPipelineBindPoint point,
                                           VkPipeline pipeline) {
  NEXT(vkCmdBindPipeline);
  {
    std::lock_guard lock(g_mutex);
    g_bound[point == VK_PIPELINE_BIND_POINT_COMPUTE][buffer] = pipeline;
  }
  next(buffer, point, pipeline);
}
std::string Pipeline(VkCommandBuffer buffer, bool compute) {
  std::lock_guard lock(g_mutex);
  return g_pipelines[g_bound[compute][buffer]];
}
VKAPI_ATTR void VKAPI_CALL CmdDraw(VkCommandBuffer buffer, uint32_t count, uint32_t instances,
                                   uint32_t first, uint32_t first_instance) {
  NEXT(vkCmdDraw);
  if (g_active) Mark(buffer, "draw " + std::to_string(count) + " " + Pipeline(buffer, false));
  next(buffer, count, instances, first, first_instance);
}
VKAPI_ATTR void VKAPI_CALL CmdDrawIndexed(VkCommandBuffer buffer, uint32_t count, uint32_t instances,
                                          uint32_t first, int32_t offset, uint32_t first_instance) {
  NEXT(vkCmdDrawIndexed);
  if (g_active) Mark(buffer, "draw " + std::to_string(count) + " " + Pipeline(buffer, false));
  next(buffer, count, instances, first, offset, first_instance);
}
VKAPI_ATTR void VKAPI_CALL CmdDispatch(VkCommandBuffer buffer, uint32_t x, uint32_t y, uint32_t z) {
  NEXT(vkCmdDispatch);
  if (g_active) {
    Mark(buffer, "dispatch " + std::to_string(x) + "x" + std::to_string(y) + " " + Pipeline(buffer, true));
  }
  next(buffer, x, y, z);
  Mark(buffer, "other");
}
VKAPI_ATTR void VKAPI_CALL CmdCopyBuffer(VkCommandBuffer buffer, VkBuffer from, VkBuffer to,
                                         uint32_t count, const VkBufferCopy* regions) {
  NEXT(vkCmdCopyBuffer);
  if (g_active) {
    uint64_t size = 0;
    for (uint32_t i = 0; i < count; ++i) size += regions[i].size;
    Mark(buffer, "copybuffer " + std::to_string(size));
  }
  next(buffer, from, to, count, regions);
  Mark(buffer, "other");
}
VKAPI_ATTR void VKAPI_CALL CmdCopyBufferToImage(VkCommandBuffer buffer, VkBuffer from, VkImage to,
                                                VkImageLayout layout, uint32_t count,
                                                const VkBufferImageCopy* regions) {
  NEXT(vkCmdCopyBufferToImage);
  if (g_active) {
    std::lock_guard lock(g_mutex);
    Mark(buffer, "copytoimage " + std::to_string(regions[0].imageExtent.width) + "x" +
                     std::to_string(regions[0].imageExtent.height) + " f" +
                     std::to_string(g_images[to].format));
  }
  next(buffer, from, to, layout, count, regions);
  Mark(buffer, "other");
}

VKAPI_ATTR VkResult VKAPI_CALL CreateImage(VkDevice device, const VkImageCreateInfo* info,
                                           const VkAllocationCallbacks* allocator, VkImage* image) {
  NEXT(vkCreateImage);
  const VkResult result = next(device, info, allocator, image);
  std::lock_guard lock(g_mutex);
  if (result == VK_SUCCESS) g_images[*image] = {info->format, info->extent, info->samples};
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL CreateImageView(VkDevice device, const VkImageViewCreateInfo* info,
                                               const VkAllocationCallbacks* allocator, VkImageView* view) {
  NEXT(vkCreateImageView);
  const VkResult result = next(device, info, allocator, view);
  std::lock_guard lock(g_mutex);
  if (result == VK_SUCCESS) g_views[*view] = info->image;
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL CreateShaderModule(VkDevice device, const VkShaderModuleCreateInfo* info,
                                                  const VkAllocationCallbacks* allocator,
                                                  VkShaderModule* module) {
  NEXT(vkCreateShaderModule);
  const VkResult result = next(device, info, allocator, module);
  uint64_t hash = 14695981039346656037ull;
  for (size_t i = 0; i < info->codeSize / 4; ++i) hash = (hash ^ info->pCode[i]) * 1099511628211ull;
  if (const char* folder = std::getenv("FRAMECOST_SHADERS")) {
    char path[512];
    std::snprintf(path, sizeof(path), "%s/%08x.spv", folder, uint32_t(hash));
    if (FILE* file = std::fopen(path, "wb")) {
      std::fwrite(info->pCode, 1, info->codeSize, file);
      std::fclose(file);
    }
  }
  std::lock_guard lock(g_mutex);
  if (result == VK_SUCCESS) g_modules[*module] = hash;
  return result;
}
void Remember(VkPipeline pipeline, const VkPipelineShaderStageCreateInfo* stages, uint32_t count) {
  std::string text;
  for (uint32_t i = 0; i < count; ++i) {
    char part[32];
    std::snprintf(part, sizeof(part), "%s%s:%08x", i ? "," : "",
                  stages[i].stage == VK_SHADER_STAGE_FRAGMENT_BIT ? "fs"
                  : stages[i].stage == VK_SHADER_STAGE_VERTEX_BIT ? "vs"
                  : stages[i].stage == VK_SHADER_STAGE_COMPUTE_BIT ? "cs"
                                                                   : "gs",
                  uint32_t(g_modules[stages[i].module]));
    text += part;
  }
  g_pipelines[pipeline] = text;
}
VKAPI_ATTR VkResult VKAPI_CALL CreateGraphicsPipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
                                                       const VkGraphicsPipelineCreateInfo* infos,
                                                       const VkAllocationCallbacks* allocator,
                                                       VkPipeline* pipelines) {
  NEXT(vkCreateGraphicsPipelines);
  const VkResult result = next(device, cache, count, infos, allocator, pipelines);
  std::lock_guard lock(g_mutex);
  for (uint32_t i = 0; i < count; ++i) Remember(pipelines[i], infos[i].pStages, infos[i].stageCount);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL CreateComputePipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
                                                      const VkComputePipelineCreateInfo* infos,
                                                      const VkAllocationCallbacks* allocator,
                                                      VkPipeline* pipelines) {
  NEXT(vkCreateComputePipelines);
  const VkResult result = next(device, cache, count, infos, allocator, pipelines);
  std::lock_guard lock(g_mutex);
  for (uint32_t i = 0; i < count; ++i) Remember(pipelines[i], &infos[i].stage, 1);
  return result;
}

void Finish(VkQueue queue) {
  Next<PFN_vkQueueWaitIdle>("vkQueueWaitIdle")(queue);
  std::vector<uint64_t> values(2 * g_next_query);
  Next<PFN_vkGetQueryPoolResults>("vkGetQueryPoolResults")(
      g_device, g_pool, 0, g_next_query, values.size() * sizeof(uint64_t), values.data(),
      2 * sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
  const char* path = std::getenv("FRAMECOST_OUT");
  FILE* file = std::fopen(path ? path : "framecost.txt", "w");
  std::fprintf(file, "frames %d\n", g_frames);
  for (size_t i = 0; i + 1 < g_events.size(); ++i) {
    const uint32_t a = g_events[i].first, b = g_events[i + 1].first;
    const bool known = values[2 * a + 1] && values[2 * b + 1] && values[2 * b] >= values[2 * a];
    std::fprintf(file, "%.2f %s\n", known ? (values[2 * b] - values[2 * a]) * g_period / 1000.0 : 0.0,
                 g_events[i].text.c_str());
  }
  std::fclose(file);
}
VKAPI_ATTR VkResult VKAPI_CALL QueuePresentKHR(VkQueue queue, const VkPresentInfoKHR* info) {
  NEXT(vkQueuePresentKHR);
  {
    std::lock_guard lock(g_mutex);
    const auto age = std::chrono::steady_clock::now() - g_start;
    if (g_active && ++g_frames >= GetNumber("FRAMECOST_FRAMES", 4)) {
      g_active = false;
      g_finished = true;
      Finish(queue);
    } else if (!g_active && !g_finished && age > std::chrono::seconds(GetNumber("FRAMECOST_AT", 30))) {
      g_active = true;
    }
  }
  return next(queue, info);
}

VKAPI_ATTR VkResult VKAPI_CALL CreateDevice(VkPhysicalDevice physical, const VkDeviceCreateInfo* info,
                                            const VkAllocationCallbacks* allocator, VkDevice* device) {
  auto* link = const_cast<VkLayerDeviceCreateInfo*>(static_cast<const VkLayerDeviceCreateInfo*>(info->pNext));
  while (link && !(link->sType == VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO && link->function == VK_LAYER_LINK_INFO)) {
    link = const_cast<VkLayerDeviceCreateInfo*>(static_cast<const VkLayerDeviceCreateInfo*>(link->pNext));
  }
  if (!link) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }
  const auto get_instance = link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
  g_next_device = link->u.pLayerInfo->pfnNextGetDeviceProcAddr;
  link->u.pLayerInfo = link->u.pLayerInfo->pNext;
  const auto create = reinterpret_cast<PFN_vkCreateDevice>(get_instance(g_instance, "vkCreateDevice"));
  const VkResult result = create(physical, info, allocator, device);
  if (result != VK_SUCCESS) {
    return result;
  }
  g_device = *device;
  VkPhysicalDeviceProperties properties;
  reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(
      get_instance(g_instance, "vkGetPhysicalDeviceProperties"))(physical, &properties);
  g_period = properties.limits.timestampPeriod;
  VkQueryPoolCreateInfo pool{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
  pool.queryType = VK_QUERY_TYPE_TIMESTAMP;
  pool.queryCount = kMaxQueries;
  Next<PFN_vkCreateQueryPool>("vkCreateQueryPool")(g_device, &pool, nullptr, &g_pool);
  Next<PFN_vkResetQueryPool>("vkResetQueryPool")(g_device, g_pool, 0, kMaxQueries);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL CreateInstance(const VkInstanceCreateInfo* info,
                                              const VkAllocationCallbacks* allocator, VkInstance* instance) {
  auto* link = const_cast<VkLayerInstanceCreateInfo*>(static_cast<const VkLayerInstanceCreateInfo*>(info->pNext));
  while (link && !(link->sType == VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO && link->function == VK_LAYER_LINK_INFO)) {
    link = const_cast<VkLayerInstanceCreateInfo*>(static_cast<const VkLayerInstanceCreateInfo*>(link->pNext));
  }
  if (!link) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }
  g_next_instance = link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
  link->u.pLayerInfo = link->u.pLayerInfo->pNext;
  const auto create = reinterpret_cast<PFN_vkCreateInstance>(g_next_instance(nullptr, "vkCreateInstance"));
  const VkResult result = create(info, allocator, instance);
  g_instance = *instance;
  return result;
}

PFN_vkVoidFunction Find(const char* name) {
  static const std::unordered_map<std::string, PFN_vkVoidFunction> functions = {
#define ENTRY(function) {"vk" #function, reinterpret_cast<PFN_vkVoidFunction>(function)}
      ENTRY(CreateInstance), ENTRY(CreateDevice), ENTRY(CreateImage), ENTRY(CreateImageView),
      ENTRY(CreateShaderModule), ENTRY(CreateGraphicsPipelines), ENTRY(CreateComputePipelines),
      ENTRY(CmdBeginRendering), ENTRY(CmdEndRendering), ENTRY(CmdBeginRenderPass),
      ENTRY(CmdEndRenderPass), ENTRY(CmdBindPipeline), ENTRY(CmdDraw), ENTRY(CmdDrawIndexed),
      ENTRY(CmdDispatch), ENTRY(CmdCopyBuffer), ENTRY(CmdCopyBufferToImage), ENTRY(QueuePresentKHR),
      {"vkCmdBeginRenderingKHR", reinterpret_cast<PFN_vkVoidFunction>(CmdBeginRendering)},
      {"vkCmdEndRenderingKHR", reinterpret_cast<PFN_vkVoidFunction>(CmdEndRendering)},
  };
  const auto found = functions.find(name);
  return found == functions.end() ? nullptr : found->second;
}

}  // namespace

extern "C" {
__attribute__((visibility("default"))) VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
FramecostGetDeviceProcAddr(VkDevice device, const char* name) {
  if (!std::strcmp(name, "vkGetDeviceProcAddr")) {
    return reinterpret_cast<PFN_vkVoidFunction>(FramecostGetDeviceProcAddr);
  }
  const auto own = Find(name);
  return own ? own : g_next_device(device, name);
}
__attribute__((visibility("default"))) VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
FramecostGetInstanceProcAddr(VkInstance instance, const char* name) {
  if (!std::strcmp(name, "vkGetInstanceProcAddr")) {
    return reinterpret_cast<PFN_vkVoidFunction>(FramecostGetInstanceProcAddr);
  }
  if (!std::strcmp(name, "vkGetDeviceProcAddr")) {
    return reinterpret_cast<PFN_vkVoidFunction>(FramecostGetDeviceProcAddr);
  }
  const auto own = Find(name);
  return own ? own : g_next_instance(instance, name);
}
}
