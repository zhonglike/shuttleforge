// B115 lifecycle probe: repeated create/destroy cycles over ALL enumerated
// physical devices (default dual enumeration or isolated single source).
// Each cycle: create instance, for each device create logical device+fence,
// submit empty, wait; destroy in reverse order; destroy instance.
// Software-device environment only; not real-GPU evidence.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc, char** argv) {
  int cycles = argc > 1 ? std::atoi(argv[1]) : 10;
  int fails = 0;
  uint32_t seen_devices = 0;
  for (int c = 0; c < cycles; ++c) {
    VkApplicationInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{}; ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &ai;
    VkInstance inst = VK_NULL_HANDLE;
    VkResult r = vkCreateInstance(&ici, nullptr, &inst);
    if (r != VK_SUCCESS) { std::printf("cycle=%d vkCreateInstance=%d FAIL\n", c, (int)r); ++fails; continue; }
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(inst, &n, nullptr);
    std::vector<VkPhysicalDevice> pds(n);
    if (n) vkEnumeratePhysicalDevices(inst, &n, pds.data());
    seen_devices = n;
    std::vector<VkDevice> devs;
    int cycle_fail = 0;
    for (uint32_t i = 0; i < n; ++i) {
      float prio = 1.0f;
      VkDeviceQueueCreateInfo qci{}; qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
      qci.queueFamilyIndex = 0; qci.queueCount = 1; qci.pQueuePriorities = &prio;
      VkDeviceCreateInfo dci{}; dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
      dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
      VkDevice dev = VK_NULL_HANDLE;
      r = vkCreateDevice(pds[i], &dci, nullptr, &dev);
      if (r != VK_SUCCESS) { std::printf("cycle=%d dev[%u] vkCreateDevice=%d FAIL\n", c, i, (int)r); ++cycle_fail; continue; }
      VkQueue q = VK_NULL_HANDLE; vkGetDeviceQueue(dev, 0, 0, &q);
      VkFenceCreateInfo fci{}; fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
      VkFence fence = VK_NULL_HANDLE;
      r = vkCreateFence(dev, &fci, nullptr, &fence);
      if (r == VK_SUCCESS) {
        VkSubmitInfo si{}; si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        r = vkQueueSubmit(q, 1, &si, fence);
        if (r == VK_SUCCESS) r = vkWaitForFences(dev, 1, &fence, VK_TRUE, 5000000000ull);
        vkDestroyFence(dev, fence, nullptr);
      }
      if (r != VK_SUCCESS) { std::printf("cycle=%d dev[%u] submit/wait=%d FAIL\n", c, i, (int)r); ++cycle_fail; }
      devs.push_back(dev);
    }
    for (auto it = devs.rbegin(); it != devs.rend(); ++it) vkDestroyDevice(*it, nullptr);
    vkDestroyInstance(inst, nullptr);
    if (cycle_fail) ++fails;
    std::printf("cycle=%d devices=%u logical_created=%zu destroy_order=reverse result=%s\n",
                c, n, devs.size(), cycle_fail ? "FAIL" : "PASS");
  }
  std::printf("LIFECYCLE cycles=%d devices_per_cycle=%u fails=%d result=%s\n",
              cycles, seen_devices, fails, fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
