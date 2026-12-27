// shared/protocol/protocol.cpp — Serializador binario plano (Fase 1, T1.8)
// Formato: Opcode (1 byte) | Size (uint32_t LE, 4 bytes) | Payload (variable)

#include "protocol.h"
#include <cstring>
#include <cstdio>
#include <vulkan/vulkan.h>

namespace agtl {

uint8_t* write_frame_header(uint8_t* buf, uint8_t opcode, uint32_t size) {
    buf[0] = opcode;
    // Size como uint32_t little-endian (x86-64 nativo)
    buf[1] = static_cast<uint8_t>(size        & 0xFF);
    buf[2] = static_cast<uint8_t>((size >> 8) & 0xFF);
    buf[3] = static_cast<uint8_t>((size >> 16) & 0xFF);
    buf[4] = static_cast<uint8_t>((size >> 24) & 0xFF);
    return buf + 5; // apunta al inicio del payload
}

bool read_frame_header(const uint8_t* buf, size_t buf_size, CommandFrame& out) {
    if (buf_size < 5) return false;
    out.opcode = buf[0];
    out.size = static_cast<uint32_t>(buf[1]) |
               (static_cast<uint32_t>(buf[2]) << 8) |
               (static_cast<uint32_t>(buf[3]) << 16) |
               (static_cast<uint32_t>(buf[4]) << 24);
    return true;
}

std::vector<uint8_t> serialize_submit_info(const void* submit_info) {
    const VkSubmitInfo* si = static_cast<const VkSubmitInfo*>(submit_info);
    std::vector<uint8_t> payload;

    auto append_u32 = [&payload](uint32_t v) {
        const uint8_t* b = reinterpret_cast<const uint8_t*>(&v);
        payload.insert(payload.end(), b, b + 4);
    };
    auto append_u64 = [&payload](uint64_t v) {
        const uint8_t* b = reinterpret_cast<const uint8_t*>(&v);
        payload.insert(payload.end(), b, b + 8);
    };

    // Conteo de semaforos de espera
    append_u32(si->waitSemaphoreCount);
    // Conteo de command buffers
    append_u32(si->commandBufferCount);
    // Conteo de semaforos de senal
    append_u32(si->signalSemaphoreCount);

    // Semaforos de espera (handles como uint64_t)
    for (uint32_t i = 0; i < si->waitSemaphoreCount; ++i)
        append_u64(reinterpret_cast<uint64_t>(si->pWaitSemaphores[i]));

    // Command buffers (handles como uint64_t)
    for (uint32_t i = 0; i < si->commandBufferCount; ++i)
        append_u64(reinterpret_cast<uint64_t>(si->pCommandBuffers[i]));

    // Semaforos de senal (handles como uint64_t)
    for (uint32_t i = 0; i < si->signalSemaphoreCount; ++i)
        append_u64(reinterpret_cast<uint64_t>(si->pSignalSemaphores[i]));

    // Alinear tamano del payload a 4 bytes (v1.0.md seccion 5.2)
    size_t pad = (4 - (payload.size() % 4)) % 4;
    payload.insert(payload.end(), pad, 0x00);

    return payload;
}

bool deserialize_command(const uint8_t* buf, size_t buf_size,
                         CommandFrame& frame, std::vector<uint8_t>& payload) {
    if (!read_frame_header(buf, buf_size, frame)) return false;
    if (buf_size < 5 + frame.size) return false;
    payload.assign(buf + 5, buf + 5 + frame.size);
    return true;
}

const char* opcode_to_string(uint8_t opcode) {
    switch (opcode) {
        case 0x01: return "VK_CREATE_INSTANCE";
        case 0x02: return "VK_CREATE_DEVICE";
        case 0x03: return "VK_QUEUE_SUBMIT";
        case 0x04: return "VK_CMD_DRAW";
        case 0x05: return "VK_CMD_DISPATCH";
        case 0xFE: return "HEARTBEAT";
        case 0xFF: return "ERROR";
        default:   return "UNKNOWN";
    }
}

} // namespace agtl
