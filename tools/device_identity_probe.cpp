// B110 device identity probe: enumerate physical devices and print identity
// fields (name/vendor/device/type/api/driver, deviceUUID/driverUUID via
// VkPhysicalDeviceIDProperties, driverName/driverInfo via
// VkPhysicalDeviceDriverProperties) so duplicate enumeration across ICD
// sources can be identified field-by-field. Read-only; no device creation.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>

static void print_uuid(const char* label, const uint8_t uuid[VK_UUID_SIZE]) {
  std::printf(" %s=", label);
  for (int i = 0; i < VK_UUID_SIZE; ++i) std::printf("%02x", uuid[i]);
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
  if (count > 16) count = 16;
  vkEnumeratePhysicalDevices(inst, &count, devs);
  for (uint32_t i = 0; i < count; ++i) {
    VkPhysicalDeviceIDProperties id{};
    id.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
    VkPhysicalDeviceDriverProperties drv{};
    drv.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;
    drv.pNext = &id;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p2.pNext = &drv;
    vkGetPhysicalDeviceProperties2(devs[i], &p2);
    const VkPhysicalDeviceProperties& p = p2.properties;
    std::printf("dev[%u] name=\"%s\" vendorID=0x%04x deviceID=0x%04x type=%d api=%u.%u.%u driverVersion=%u",
                i, p.deviceName, p.vendorID, p.deviceID, static_cast<int>(p.deviceType),
                VK_API_VERSION_MAJOR(p.apiVersion), VK_API_VERSION_MINOR(p.apiVersion),
                VK_API_VERSION_PATCH(p.apiVersion), p.driverVersion);
    print_uuid("deviceUUID", id.deviceUUID);
    print_uuid("driverUUID", id.driverUUID);
    std::printf(" deviceLUIDValid=%u driverID=%d driverName=\"%s\" driverInfo=\"%s\"",
                id.deviceLUIDValid, static_cast<int>(drv.driverID), drv.driverName, drv.driverInfo);
    // B111: queue families + extension count for RHI capability comparison.
    uint32_t qcount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(devs[i], &qcount, nullptr);
    VkQueueFamilyProperties qf[16];
    uint32_t qn = qcount > 16 ? 16 : qcount;
    vkGetPhysicalDeviceQueueFamilyProperties(devs[i], &qn, qf);
    uint32_t ext = 0;
    vkEnumerateDeviceExtensionProperties(devs[i], nullptr, &ext, nullptr);
    std::printf(" queueFamilies=%u queueFlags=", qcount);
    for (uint32_t q = 0; q < qn; ++q)
      std::printf("%s0x%x:%u", q ? "," : "", qf[q].queueFlags, qf[q].queueCount);
    std::printf(" extensions=%u\n", ext);
  }
  vkDestroyInstance(inst, nullptr);
  return 0;
}
