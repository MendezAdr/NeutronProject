// host/sync/sync.cpp — Sincronizacion futex del ring buffer (T1.9) + stub timeline semaphore
// FUTEX_WAIT_PRIVATE / FUTEX_WAKE_PRIVATE sobre las palabras atomicas del header
// compartido. Timeouts acotados: el daemon sale en SIGTERM sin deadlock.

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "sync.h"
#include "../../client/ring_buffer/ring_buffer.h" // host/sync/meson.build no incluye client/ring_buffer

#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <vulkan/vulkan.h>
#include "types.h"

namespace agtl {
namespace {

int futex_wait(const uint32_t* word, uint32_t expected, uint32_t timeout_ms) {
    struct timespec ts{};
    ts.tv_sec = timeout_ms / 1000;
    ts.tv_nsec = (timeout_ms % 1000) * 1000000L;
    return static_cast<int>(syscall(SYS_futex, word, FUTEX_WAIT_PRIVATE, expected,
                                    &ts, nullptr, 0));
}

int futex_wake(const uint32_t* word) {
    return static_cast<int>(syscall(SYS_futex, word, FUTEX_WAKE_PRIVATE, 1,
                                    nullptr, nullptr, 0));
}

} // namespace

void agtl_ring_signal_producer() {
    RingHeader* h = agtl_ring_header();
    if (h == nullptr) {
        return;
    }
    // El productor espera sobre read_index; al liberar espacio lo despertamos.
    futex_wake(reinterpret_cast<const uint32_t*>(&h->read_index));
}

bool agtl_ring_wait_data(uint32_t timeout_ms) {
    RingHeader* h = agtl_ring_header();
    if (h == nullptr) {
        return false;
    }
    const uint32_t r = h->read_index.load(std::memory_order_relaxed);
    const uint32_t w = h->write_index.load(std::memory_order_acquire);
    if (w != r) {
        return true;
    }
    if (timeout_ms == 0) {
        return false;
    }
    // Si write_index cambio entre el load y FUTEX_WAIT, el kernel devuelve EAGAIN
    // (no hay lost wakeup). EINTR/ETIMEDOUT devuelven false para rechequear g_running.
    futex_wait(reinterpret_cast<const uint32_t*>(&h->write_index), w, timeout_ms);
    return h->write_index.load(std::memory_order_acquire) != r;
}

bool agtl_ring_wait_consumer(uint32_t timeout_ms) {
    return agtl_ring_wait_data(timeout_ms);
}

void agtl_ring_wait_space(uint32_t min_free, uint32_t timeout_ms) {
    RingHeader* h = agtl_ring_header();
    if (h == nullptr) {
        return;
    }
    const uint32_t cap = agtl_ring_capacity();
    if (cap == 0 || min_free > cap) {
        return;
    }
    const uint32_t w = h->write_index.load(std::memory_order_relaxed);
    const uint32_t r = h->read_index.load(std::memory_order_acquire);
    if (cap - (w - r) >= min_free || timeout_ms == 0) {
        return;
    }
    futex_wait(reinterpret_cast<const uint32_t*>(&h->read_index), r, timeout_ms);
}

bool signal_timeline_semaphore(VkSemaphore sem, uint64_t value) {
    (void)sem;
    (void)value;
    return true;
}

} // namespace agtl
