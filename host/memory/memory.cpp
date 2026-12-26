// host/memory/memory.cpp — dma-buf + external memory fd (stub Fase 0)
// Zero-copy entre cliente y host mediante dma-buf.

#include <vulkan/vulkan.h>
#include "types.h"

namespace agtl {

bool export_memory_fd(VkDeviceMemory mem, int* fd) {
    return true;
}

} // namespace agtl
