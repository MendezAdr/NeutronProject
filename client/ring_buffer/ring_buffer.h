// client/ring_buffer/ring_buffer.h — Ring buffer SPSC en memfd + mmap (T1.5/T1.6/T1.9)
// Transporte compartido cliente (ICD proxy) -> host (daemon renderer).
// Layout en memoria compartida:
//   [ RingHeader (64 bytes) ][ data area (capacity bytes, potencia de 2) ]
// Indices monotonicos uint32_t en bytes: used = write_index - read_index (mod 2^32),
// offset en la data area = index & (capacity - 1).
// Sincronizacion: productor publica con store(release) en write_index y despierta
// FUTEX_WAIT en esa palabra; consumidor publica store(release) en read_index.

#ifndef AGTL_RING_BUFFER_H
#define AGTL_RING_BUFFER_H

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace agtl {

constexpr uint32_t kRingDefaultCapacity = 1u << 20; // 1 MiB
constexpr uint32_t kRingHeaderSize = 64;
constexpr uint32_t kRingFrameHeaderSize = 5;        // Opcode (1) + Size (4 LE)
constexpr const char* AGTL_RING_INFO_DEFAULT = "/tmp/agtl_ring.info";

struct alignas(64) RingHeader {
    std::atomic<uint32_t> write_index; // productor: store(release), futex del consumidor
    std::atomic<uint32_t> read_index;  // consumidor: store(release), futex del productor
    uint32_t capacity;                 // tamano de la data area (potencia de 2)
    uint32_t reserved[13];
};

static_assert(sizeof(RingHeader) == kRingHeaderSize, "RingHeader debe ocupar 64 bytes");
static_assert(std::atomic<uint32_t>::is_always_lock_free, "indices deben ser lock-free en shared memory");
static_assert(sizeof(std::atomic<uint32_t>) == sizeof(uint32_t), "palabra futex debe ser uint32_t");

// Productor (dueno): crea memfd_create("agtl_ring", MFD_CLOEXEC), ftruncate + mmap,
// e inicializa el header. Devuelve el fd para enviarlo al host (SCM_RIGHTS / argv / env),
// o -1 en error. Llamar una sola vez por proceso productor.
int agtl_ring_export_fd();

// Consumidor: mapea un fd ya creado por el productor. Devuelve false si el fd,
// el tamano o la capacidad no son validos.
bool agtl_ring_attach(int fd);

// Productor: escribe "<pid> <fd>\n" en path (por defecto AGTL_RING_INFO_DEFAULT)
// de forma atomica (tmp + rename) para que un daemon en otro proceso pueda
// abrir /proc/<pid>/fd/<fd>. Crea el memfd con agtl_ring_export_fd() si hace falta.
bool agtl_ring_publish(const char* path = AGTL_RING_INFO_DEFAULT);

// Consumidor: lee "<pid> <fd>" de path, abre /proc/<pid>/fd/<fd> y mapea el ring.
// Cierra el fd local tras el mmap; la region compartida permanece mapeada.
bool agtl_ring_connect(const char* path = AGTL_RING_INFO_DEFAULT);

// Desmapea y cierra el fd propio (si lo habia). Seguro llamarlo aunque no haya mapeo.
void agtl_ring_detach();

// Base del mapeo (para esperar futex sobre las palabras del header) y acceso al header.
uint8_t* agtl_ring_base();
RingHeader* agtl_ring_header();
uint32_t agtl_ring_capacity();

// Escribe una trama COMPLETA ya serializada (Opcode(1) | Size(4 LE) | Payload)
// de forma atomica para el consumidor. Valida size >= 5 y que Size == size - 5.
// Devuelve false si la trama es malformada o no hay espacio.
bool agtl_ring_write(const uint8_t* data, uint32_t size);

// Lee una trama completa (cabecera + payload) y avanza read_index.
// capacity es el tamano del buffer out. Si no hay espacio en out, devuelve false
// sin avanzar el indice y escribe en out_size los bytes necesarios.
bool agtl_ring_read(uint8_t* out, uint32_t capacity, uint32_t& out_size);

uint32_t agtl_ring_used(); // bytes pendientes de leer

// Senalizacion futex (implementadas en ring_buffer.cpp / host/sync/sync.cpp):
// Despierta al consumidor tras avanzar write_index.
void agtl_ring_signal_consumer();
// Despierta al productor tras avanzar read_index (liberar espacio).
void agtl_ring_signal_producer();
// Espera datos con timeout acotado (ms); devuelve true si hay datos legibles.
// Evita deadlock si el proceso productor muere o llega SIGTERM.
bool agtl_ring_wait_data(uint32_t timeout_ms = 100);
// Alias de agtl_ring_wait_data (nombre usado por el daemon consumidor).
bool agtl_ring_wait_consumer(uint32_t timeout_ms = 100);
// Espera hasta que haya al menos min_free bytes libres, con timeout acotado.
void agtl_ring_wait_space(uint32_t min_free = 1, uint32_t timeout_ms = 100);

// Aliases del contrato con backend-specialist (client/icd_proxy/icd_proxy.cpp).
inline bool ring_buffer_write(const uint8_t* data, uint32_t size) {
    return agtl_ring_write(data, size);
}
inline void ring_buffer_signal_consumer() {
    agtl_ring_signal_consumer();
}
inline bool ring_buffer_read(uint8_t* out, uint32_t capacity, uint32_t& out_size) {
    return agtl_ring_read(out, capacity, out_size);
}

} // namespace agtl

#endif // AGTL_RING_BUFFER_H
