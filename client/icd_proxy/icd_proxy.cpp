// client/icd_proxy/icd_proxy.cpp — ICD proxy Vulkan (stub Fase 0)
// Intercepta llamadas Vulkan vía VK_ICD_FILENAMES y las serializa al ring buffer.

#include <vulkan/vulkan.h>
#include "types.h"

extern "C" {

VkResult vkEnumerateInstanceExtensionProperties(
    const char* pLayerName,
    uint32_t* pCount,
    VkExtensionProperties* pProperties) {
    return VK_SUCCESS;
}

} // extern "C"
