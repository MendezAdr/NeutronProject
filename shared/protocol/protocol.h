#ifndef AGTL_PROTOCOL_H
#define AGTL_PROTOCOL_H

#include <cstdint>
#include <cstddef>
#include <vector>

namespace agtl {

// Opcodes definidos en v1.0.md (seccion 3).
enum class Opcode : uint8_t {
    VK_CREATE_INSTANCE = 0x01,
    VK_CREATE_DEVICE   = 0x02,
    VK_QUEUE_SUBMIT    = 0x03,
    VK_CMD_DRAW        = 0x04,
    VK_CMD_DISPATCH    = 0x05,
    HEARTBEAT          = 0xFE,
    ERROR              = 0xFF,
};

// Trama binaria (v1.0, seccion 2):
//   Opcode (1 byte) | Size (uint32_t little-endian, 4 bytes) | Payload (Size bytes)
// Cabecera = 5 bytes, sin relleno. El payload comienza inmediatamente despues.
struct CommandFrame {
    uint8_t  opcode;   // identificador de operacion
    uint32_t size;     // tamano del payload en bytes (little-endian)
};

// Escribe la cabecera de una trama en buf. Devuelve puntero al inicio del payload.
uint8_t* write_frame_header(uint8_t* buf, uint8_t opcode, uint32_t size);

// Lee la cabecera de una trama desde buf. Devuelve false si no hay suficientes datos.
bool read_frame_header(const uint8_t* buf, size_t buf_size, CommandFrame& out);

// Serializa un VkSubmitInfo a un payload binario (little-endian, alineado a 4 bytes).
std::vector<uint8_t> serialize_submit_info(const void* submit_info);

// Deserializa una trama completa (cabecera + payload) desde buf.
bool deserialize_command(const uint8_t* buf, size_t buf_size,
                         CommandFrame& frame, std::vector<uint8_t>& payload);

const char* opcode_to_string(uint8_t opcode);

} // namespace agtl

#endif // AGTL_PROTOCOL_H
