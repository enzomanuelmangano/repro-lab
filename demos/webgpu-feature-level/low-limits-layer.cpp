// A Vulkan layer for tests only. It makes any Android GPU report the limits of
// a PowerVR Rogue GE8320 (vulkan.gpuinfo.org: images and framebuffers stop at
// 4096 px, the rest meets WebGPU core), so an emulator shows what such a phone
// shows. It fakes the limits, not the driver. How to use it: README.md.
#include <algorithm>
#include <android/log.h>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <sys/system_properties.h>
#include <vulkan/vk_layer.h>
#include <vulkan/vulkan.h>
#define EXP extern "C" __attribute__((visibility("default")))
static std::mutex m;
static PFN_vkGetInstanceProcAddr nextGIPA;
static PFN_vkGetDeviceProcAddr nextGDPA;
static VkInstance inst;
static const char *N = "VkLayer_fake_ge8320";
static void cap(VkPhysicalDeviceProperties *p) {
  auto &l = p->limits;
  auto c = [](uint32_t &v) { v = std::min(v, 4096u); };
  c(l.maxImageDimension1D);
  c(l.maxImageDimension2D);
  c(l.maxImageDimensionCube);
  c(l.maxFramebufferWidth);
  c(l.maxFramebufferHeight);
  c(l.maxViewportDimensions[0]);
  c(l.maxViewportDimensions[1]);
  char v[PROP_VALUE_MAX] = {0};
  __system_property_get("debug.fakegpu.vendor", v);
  if (v[0] == '1') {
    p->vendorID = 0x1010;
    strcpy(p->deviceName, "PowerVR Rogue GE8320");
  }
  __android_log_print(ANDROID_LOG_INFO, "fakegpu", "%s vendor=%x maxImage2D=%u",
                      p->deviceName, p->vendorID, l.maxImageDimension2D);
}
static VKAPI_ATTR void VKAPI_CALL GP(VkPhysicalDevice d,
                                     VkPhysicalDeviceProperties *p) {
  ((PFN_vkGetPhysicalDeviceProperties)nextGIPA(
      inst, "vkGetPhysicalDeviceProperties"))(d, p);
  cap(p);
}
static VKAPI_ATTR void VKAPI_CALL GP2(VkPhysicalDevice d,
                                      VkPhysicalDeviceProperties2 *p) {
  auto f = (PFN_vkGetPhysicalDeviceProperties2)nextGIPA(
      inst, "vkGetPhysicalDeviceProperties2");
  f(d, p);
  cap(&p->properties);
}
static VKAPI_ATTR VkResult VKAPI_CALL CI(const VkInstanceCreateInfo *ci,
                                         const VkAllocationCallbacks *a,
                                         VkInstance *o) {
  auto *l = (VkLayerInstanceCreateInfo *)ci->pNext;
  while (l && !(l->sType == VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO &&
                l->function == VK_LAYER_LINK_INFO))
    l = (VkLayerInstanceCreateInfo *)l->pNext;
  auto g = l->u.pLayerInfo->pfnNextGetInstanceProcAddr;
  l->u.pLayerInfo = l->u.pLayerInfo->pNext;
  auto r = ((PFN_vkCreateInstance)g(nullptr, "vkCreateInstance"))(ci, a, o);
  if (r == VK_SUCCESS) {
    nextGIPA = g;
    inst = *o;
  }
  return r;
}
static VKAPI_ATTR VkResult VKAPI_CALL CD(VkPhysicalDevice d,
                                         const VkDeviceCreateInfo *ci,
                                         const VkAllocationCallbacks *a,
                                         VkDevice *o) {
  auto *l = (VkLayerDeviceCreateInfo *)ci->pNext;
  while (l && !(l->sType == VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO &&
                l->function == VK_LAYER_LINK_INFO))
    l = (VkLayerDeviceCreateInfo *)l->pNext;
  auto gi = l->u.pLayerInfo->pfnNextGetInstanceProcAddr;
  nextGDPA = l->u.pLayerInfo->pfnNextGetDeviceProcAddr;
  l->u.pLayerInfo = l->u.pLayerInfo->pNext;
  return ((PFN_vkCreateDevice)gi(inst, "vkCreateDevice"))(d, ci, a, o);
}
EXP VKAPI_ATTR VkResult VKAPI_CALL
vkEnumerateInstanceLayerProperties(uint32_t *c, VkLayerProperties *p) {
  if (p && *c) {
    memset(p, 0, sizeof *p);
    strcpy(p->layerName, N);
    strcpy(p->description, "fake");
    p->specVersion = VK_API_VERSION_1_1;
    p->implementationVersion = 1;
  }
  *c = 1;
  return VK_SUCCESS;
}
EXP VKAPI_ATTR VkResult VKAPI_CALL
vkEnumerateDeviceLayerProperties(VkPhysicalDevice, uint32_t *c,
                                 VkLayerProperties *p) {
  return vkEnumerateInstanceLayerProperties(c, p);
}
EXP VKAPI_ATTR VkResult VKAPI_CALL
vkEnumerateInstanceExtensionProperties(const char *, uint32_t *c,
                                       VkExtensionProperties *) {
  *c = 0;
  return VK_SUCCESS;
}
EXP VKAPI_ATTR VkResult VKAPI_CALL
vkEnumerateDeviceExtensionProperties(VkPhysicalDevice d, const char *n,
                                     uint32_t *c, VkExtensionProperties *p) {
  if (n && !strcmp(n, N)) {
    *c = 0;
    return VK_SUCCESS;
  }
  if (!d) {
    *c = 0;
    return VK_SUCCESS;
  }
  return ((PFN_vkEnumerateDeviceExtensionProperties)nextGIPA(
      inst, "vkEnumerateDeviceExtensionProperties"))(d, n, c, p);
}
EXP VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
vkGetDeviceProcAddr(VkDevice d, const char *n) {
  if (!strcmp(n, "vkGetDeviceProcAddr"))
    return (PFN_vkVoidFunction)vkGetDeviceProcAddr;
  return nextGDPA(d, n);
}
EXP VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL
vkGetInstanceProcAddr(VkInstance i, const char *n) {
#define X(s, f)                                                                \
  if (!strcmp(n, s))                                                           \
    return (PFN_vkVoidFunction)f;
  X("vkGetInstanceProcAddr", vkGetInstanceProcAddr)
      X("vkGetDeviceProcAddr", vkGetDeviceProcAddr) X("vkCreateInstance", CI)
          X("vkCreateDevice", CD) X("vkGetPhysicalDeviceProperties",
                                    GP) X("vkGetPhysicalDeviceProperties2", GP2)
              X("vkGetPhysicalDeviceProperties2KHR", GP2)
                  X("vkEnumerateInstanceLayerProperties",
                    vkEnumerateInstanceLayerProperties)
                      X("vkEnumerateInstanceExtensionProperties",
                        vkEnumerateInstanceExtensionProperties) return nextGIPA
      ? nextGIPA(i, n)
      : nullptr;
}
