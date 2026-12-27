// client/ring_buffer/ring_buffer.cpp — Ring buffer SPSC en memfd + mmap (T1.5/T1.6)
// Productor: ICD proxy (cliente). Consumidor: daemon renderer (host).
// memfd_create + ftruncate + mmap(MAP_SHARED); frame = Opcode(1) | Size(4 LE) | Payload.

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "ring_buffer.h"

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sstream>
#include <string>
#include <linux/futex.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace agtl {
namespace {

struct RingState {
    uint8_t* base = nullptr;
    int fd = -1;
    size_t map_size = 0;
    uint32_t capacity = 0;
    bool owns_fd = false;
};

RingState g_ring;

bool is_power_of_two(uint32_t v) {
    return v != 0 && (v & (v - 1)) == 0;
}

uint32_t read_le32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

// Copia len bytes a la data area starting en pos (ya enmascarada), partiendo
// en dos memcpy si la trama cruza el final de la capacidad.
void copy_to_data(const uint8_t* src, uint32_t pos, uint32_t len) {
    uint8_t* data = g_ring.base + kRingHeaderSize;
    const uint32_t first = std::min(len, g_ring.capacity - pos);
    std::memcpy(data + pos, src, first);
    if (len > first) {
        std::memcpy(data, src + first, len - first);
    }
}

void copy_from_data(uint8_t* dst, uint32_t pos, uint32_t len) {
    const uint8_t* data = g_ring.base + kRingHeaderSize;
    const uint32_t first = std::min(len, g_ring.capacity - pos);
    std::memcpy(dst, data + pos, first);
    if (len > first) {
        std::memcpy(dst + first, data, len - first);
    }
}

} // namespace

int agtl_ring_export_fd() {
    if (g_ring.base != nullptr) {
        return g_ring.fd;
    }

    const size_t map_size = static_cast<size_t>(kRingHeaderSize) + kRingDefaultCapacity;
    const int fd = memfd_create("agtl_ring", MFD_CLOEXEC);
    if (fd < 0) {
        return -1;
    }
    if (ftruncate(fd, static_cast<off_t>(map_size)) != 0) {
        close(fd);
        return -1;
    }
    void* mapped = mmap(nullptr, map_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mapped == MAP_FAILED) {
        close(fd);
        return -1;
    }

    g_ring.base = static_cast<uint8_t*>(mapped);
    g_ring.fd = fd;
    g_ring.map_size = map_size;
    g_ring.capacity = kRingDefaultCapacity;
    g_ring.owns_fd = true;

    RingHeader* h = reinterpret_cast<RingHeader*>(g_ring.base);
    h->write_index.store(0, std::memory_order_relaxed);
    h->read_index.store(0, std::memory_order_relaxed);
    h->capacity = kRingDefaultCapacity;
    return fd;
}

bool agtl_ring_attach(int fd) {
    if (fd < 0) {
        return false;
    }
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < static_cast<off_t>(kRingHeaderSize + kRingFrameHeaderSize)) {
        return false;
    }
    const size_t map_size = static_cast<size_t>(st.st_size);
    void* mapped = mmap(nullptr, map_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mapped == MAP_FAILED) {
        return false;
    }

    RingHeader* h = reinterpret_cast<RingHeader*>(mapped);
    const uint32_t cap = h->capacity;
    if (!is_power_of_two(cap) || cap > map_size - kRingHeaderSize) {
        munmap(mapped, map_size);
        return false;
    }

    agtl_ring_detach();
    g_ring.base = static_cast<uint8_t*>(mapped);
    g_ring.fd = fd; // no es dueno: el llamador conserva su fd
    g_ring.map_size = map_size;
    g_ring.capacity = cap;
    g_ring.owns_fd = false;
    return true;
}

void agtl_ring_detach() {
    if (g_ring.base != nullptr) {
        munmap(g_ring.base, g_ring.map_size);
    }
    if (g_ring.owns_fd && g_ring.fd >= 0) {
        close(g_ring.fd);
    }
    g_ring.base = nullptr;
    g_ring.fd = -1;
    g_ring.map_size = 0;
    g_ring.capacity = 0;
    g_ring.owns_fd = false;
}

bool agtl_ring_publish(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    const int fd = agtl_ring_export_fd();
    if (fd < 0) {
        return false;
    }

    char buf[64];
    const int len = std::snprintf(buf, sizeof(buf), "%ld %d\n",
                                  static_cast<long>(getpid()), fd);
    if (len <= 0 || static_cast<size_t>(len) >= sizeof(buf)) {
        return false;
    }

    // tmp + rename: el consumidor nunca lee un fichero a medias.
    const std::string tmp = std::string(path) + ".tmp." + std::to_string(getpid());
    const int out = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (out < 0) {
        return false;
    }
    bool ok = (write(out, buf, static_cast<size_t>(len)) == static_cast<ssize_t>(len));
    if (close(out) != 0) {
        ok = false;
    }
    if (!ok) {
        unlink(tmp.c_str());
        return false;
    }
    if (rename(tmp.c_str(), path) != 0) {
        unlink(tmp.c_str());
        return false;
    }
    return true;
}

bool agtl_ring_connect(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    const int info = open(path, O_RDONLY | O_CLOEXEC);
    if (info < 0) {
        return false;
    }
    char buf[128];
    const ssize_t n = read(info, buf, sizeof(buf) - 1);
    close(info);
    if (n <= 0) {
        return false;
    }
    buf[n] = '\0';

    std::istringstream iss(buf);
    long pid = 0;
    long fd = -1;
    std::string extra;
    if (!(iss >> pid >> fd) || static_cast<bool>(iss >> extra) ||
        pid <= 0 || fd < 0 || fd > INT_MAX) {
        return false;
    }

    char proc_path[64];
    const int plen = std::snprintf(proc_path, sizeof(proc_path),
                                   "/proc/%ld/fd/%ld", pid, fd);
    if (plen <= 0 || static_cast<size_t>(plen) >= sizeof(proc_path)) {
        return false;
    }
    const int opened = open(proc_path, O_RDWR | O_CLOEXEC);
    if (opened < 0) {
        return false;
    }
    const bool attached = agtl_ring_attach(opened);
    close(opened);
    if (attached) {
        g_ring.fd = -1; // el mapeo sobrevive al close; no hay fd propio que cerrar
    }
    return attached;
}

uint8_t* agtl_ring_base() {
    return g_ring.base;
}

RingHeader* agtl_ring_header() {
    return reinterpret_cast<RingHeader*>(g_ring.base);
}

uint32_t agtl_ring_capacity() {
    return g_ring.capacity;
}

bool agtl_ring_write(const uint8_t* data, uint32_t size) {
    if (g_ring.base == nullptr || data == nullptr ||
        size < kRingFrameHeaderSize || size > g_ring.capacity ||
        read_le32(data + 1) != size - kRingFrameHeaderSize) {
        return false; // data ya es la trama completa: Opcode | Size(LE) | Payload
    }
    const uint32_t frame_size = size;
    RingHeader* h = agtl_ring_header();

    const uint32_t w = h->write_index.load(std::memory_order_relaxed);
    const uint32_t r = h->read_index.load(std::memory_order_acquire);
    const uint32_t free_bytes = g_ring.capacity - (w - r);
    if (frame_size > free_bytes) {
        return false;
    }

    copy_to_data(data, w & (g_ring.capacity - 1), frame_size);
    h->write_index.store(w + frame_size, std::memory_order_release);
    return true;
}

bool agtl_ring_read(uint8_t* out, uint32_t capacity, uint32_t& out_size) {
    out_size = 0;
    if (g_ring.base == nullptr || out == nullptr) {
        return false;
    }
    RingHeader* h = agtl_ring_header();

    const uint32_t r = h->read_index.load(std::memory_order_relaxed);
    const uint32_t w = h->write_index.load(std::memory_order_acquire);
    const uint32_t used = w - r;
    if (used < kRingFrameHeaderSize) {
        return false;
    }

    uint8_t hdr[kRingFrameHeaderSize];
    copy_from_data(hdr, r & (g_ring.capacity - 1), kRingFrameHeaderSize);
    const uint32_t payload_size = read_le32(hdr + 1);
    if (payload_size > g_ring.capacity - kRingFrameHeaderSize ||
        kRingFrameHeaderSize + payload_size > used) {
        return false; // trama incompleta o cabecera corrupta: no avanzar read_index
    }

    const uint32_t frame_size = kRingFrameHeaderSize + payload_size;
    out_size = frame_size;
    if (capacity < frame_size) {
        return false; // el llamador puede reintentar con un buffer mayor
    }

    copy_from_data(out, r & (g_ring.capacity - 1), frame_size);
    h->read_index.store(r + frame_size, std::memory_order_release);
    return true;
}

uint32_t agtl_ring_used() {
    if (g_ring.base == nullptr) {
        return 0;
    }
    RingHeader* h = agtl_ring_header();
    const uint32_t r = h->read_index.load(std::memory_order_relaxed);
    const uint32_t w = h->write_index.load(std::memory_order_acquire);
    return w - r;
}

void agtl_ring_signal_consumer() {
    RingHeader* h = agtl_ring_header();
    if (h == nullptr) {
        return;
    }
    // El consumidor espera sobre write_index con el valor que vio antes del store(release).
    syscall(SYS_futex, reinterpret_cast<uint32_t*>(&h->write_index),
            FUTEX_WAKE_PRIVATE, 1, nullptr, nullptr, 0);
}

} // namespace agtl
