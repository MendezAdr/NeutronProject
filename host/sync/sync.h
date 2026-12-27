// host/sync/sync.h — Sincronizacion futex del ring buffer compartido (T1.9)

#ifndef AGTL_SYNC_H
#define AGTL_SYNC_H

#include <cstdint>

namespace agtl {

void agtl_ring_signal_producer();
bool agtl_ring_wait_data(uint32_t timeout_ms = 100);
bool agtl_ring_wait_consumer(uint32_t timeout_ms = 100);
void agtl_ring_wait_space(uint32_t min_free = 1, uint32_t timeout_ms = 100);

} // namespace agtl

#endif // AGTL_SYNC_H
