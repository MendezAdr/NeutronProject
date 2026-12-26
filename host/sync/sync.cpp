// host/sync/sync.cpp — Timeline semaphores (stub Fase 0)
// Sincronización sin bloqueos entre cliente y host.

#include <vulkan/vulkan.h>
#include "types.h"

namespace agtl {

bool signal_timeline_semaphore(VkSemaphore sem, uint64_t value) {
    return true;
}

} // namespace agtl
