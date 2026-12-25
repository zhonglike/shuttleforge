// B114 dual-enumeration coexistence probe: for EACH enumerated physical
// device, create a logical device + queue + fence, submit an empty batch,
// wait, destroy; then create logical devices on the first two enumerated
// devices SIMULTANEOUSLY. Tests whether duplicate enumeration items are
// each independently initializable (coexistence safety), not real-GPU perf.
#include <vulkan/vulkan.h>
#include <cstdio>

static int init_one(VkPhysicalDevice pd, uint32_t idx, VkDevice* keep) {
  uint32_t qcount = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(pd, &qcount, nullptr);
  if (qcount == 0) { std::printf("dev[%u] queueFamilies=0 FAIL\n", idx); return 1; }
  float prio = 1.0f;
  VkDeviceQueueCreateInfo qci{};
  qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  qci.queueFamilyIndex = 0;
  qci.queueCount = 1;
  qci.pQueuePriorities = &prio;
  VkDeviceCreateInfo dci{};
  dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  dci.queueCreateInfoCount = 1;
  dci.pQueueCreateInfos = &qci;
  VkDevice dev = VK_NULL_HANDLE;
  VkResult r = vkCreateDevice(pd, &dci, nullptr, &dev);
  std::printf("dev[%u] vkCreateDevice=%d", idx, static_cast<int>(r));
  if (r != VK_SUCCESS) { std::printf("\n"); return 1; }
  VkQueue queue = VK_NULL_HANDLE;
  vkGetDeviceQueue(dev, 0, 0, &queue);
  VkFenceCreateInfo fci{};
  fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  VkFence fence = VK_NULL_HANDLE;
  r = vkCreateFence(dev, &fci, nullptr, &fence);
  std::printf(" vkCreateFence=%d", static_cast<int>(r));
  if (r == VK_SUCCESS) {
    VkSubmitInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    r = vkQueueSubmit(queue, 1, &si, fence);
    std::printf(" vkQueueSubmit(empty)=%d", static_cast<int>(r));
    if (r == VK_SUCCESS) {
      r = vkWaitForFences(dev, 1, &fence, VK_TRUE, 5000000000ull);
      std::printf(" vkWaitForFences=%d", static_cast<int>(r));
    }
    vkDestroyFence(dev, fence, nullptr);
  }
  std::printf("\n");
  if (keep) { *keep = dev; return r == VK_SUCCESS ? 0 : 1; }
  vkDestroyDevice(dev, nullptr);
  return r == VK_SUCCESS ? 0 : 1;
}

int main() {
  VkApplicationInfo app{};
  app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app.apiVersion = VK_API_VERSION_1_3;
  VkInstanceCreateInfo ci{};
  ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  ci.pApplicationInfo = &app;
  VkInstance inst = VK_NULL_HANDLE;
  VkResult r = vkCreateInstance(&ci, nullptr, &inst);
  std::printf("vkCreateInstance=%d\n", static_cast<int>(r));
  if (r != VK_SUCCESS) return 1;
  uint32_t count = 0;
  vkEnumeratePhysicalDevices(inst, &count, nullptr);
  std::printf("devices=%u\n", count);
  VkPhysicalDevice devs[16];
  uint32_t n = count > 16 ? 16 : count;
  vkEnumeratePhysicalDevices(inst, &n, devs);
  int fails = 0;
  for (uint32_t i = 0; i < n; ++i) fails += init_one(devs[i], i, nullptr);
  if (n >= 2) {
    VkDevice d0 = VK_NULL_HANDLE, d1 = VK_NULL_HANDLE;
    std::printf("simultaneous:\n");
    fails += init_one(devs[0], 0, &d0);
    fails += init_one(devs[1], 1, &d1);
    std::printf("simultaneous_both_alive=%d\n", (d0 && d1) ? 1 : 0);
    if (d1) vkDestroyDevice(d1, nullptr);
    if (d0) vkDestroyDevice(d0, nullptr);
  }
  vkDestroyInstance(inst, nullptr);
  std::printf("DUAL_INIT %s fails=%d\n", fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
