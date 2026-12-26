// client/ring_buffer/ring_buffer.cpp — Ring buffer en mmap (stub Fase 0)
// memfd_create + mmap para IPC cliente → host.

#include <cstddef>
#include "types.h"

namespace agtl {

class RingBuffer {
  public:
    bool write(const void* data, size_t size) { return true; }
    bool read(void* data, size_t size) { return true; }
};

} // namespace agtl
