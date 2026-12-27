// tests/unit/test_unit.cpp — Pruebas unitarias T1.8 (protocolo binario v1.0)
// Compila protocol.cpp y types.cpp directamente para evitar el link roto
// de vulkan_dep en shared/ (entorno rootless RPM).
//
// Verifica:
//   - write_frame_header: opcode byte, tamaño LE de 4 bytes, puntero al payload
//   - serialize_submit_info + deserialize_command: ida y vuelta con VkSubmitInfo
//   - Alineación de payload a 4 bytes (v1.0 §5.2)
//   - read_frame_header / deserialize_command rechazan buffers truncados
//   - opcode_to_string para todos los opcodes definidos

#include <cassert>
#include <cstring>
#include <vector>
#include <vulkan/vulkan.h>
#include "protocol.h"

int main() {
    using namespace agtl;

    // --- write_frame_header: opcode + tamaño little-endian + puntero al payload ---
    uint8_t buf[32];
    uint8_t* payload_ptr = write_frame_header(buf, 0x03, 12);
    assert(buf[0] == 0x03);
    assert(buf[1] == static_cast<uint8_t>(12 & 0xFF));
    assert(buf[2] == static_cast<uint8_t>((12 >> 8) & 0xFF));
    assert(buf[3] == static_cast<uint8_t>((12 >> 16) & 0xFF));
    assert(buf[4] == static_cast<uint8_t>((12 >> 24) & 0xFF));
    assert(payload_ptr == buf + 5); // cabecera = 5 bytes

    // --- read_frame_header ---
    CommandFrame frame;
    assert(read_frame_header(buf, 5, frame));
    assert(frame.opcode == 0x03);
    assert(frame.size == 12);

    // Buffer truncado (menos de 5 bytes) debe devolver false
    uint8_t small[3] = {0x03, 0x00, 0x00};
    assert(!read_frame_header(small, 3, frame));

    // --- serialize_submit_info + deserialize_command: round trip (T1.8) ---
    VkSemaphore sem_wait = reinterpret_cast<VkSemaphore>(0x1234ULL);
    VkSemaphore sem_signal = reinterpret_cast<VkSemaphore>(0x5678ULL);
    VkCommandBuffer cb = reinterpret_cast<VkCommandBuffer>(0x9ABCULL);

    VkSubmitInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount = 1;
    si.pWaitSemaphores = &sem_wait;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cb;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &sem_signal;

    auto payload = serialize_submit_info(&si);
    assert(payload.size() % 4 == 0); // alineación a 4 bytes (v1.0 §5.2)
    assert(payload.size() > 0);

    // Construir trama completa: Opcode(1) | Size(4 LE) | Payload
    std::vector<uint8_t> frame_buf(5 + payload.size());
    write_frame_header(frame_buf.data(),
                       static_cast<uint8_t>(Opcode::VK_QUEUE_SUBMIT),
                       static_cast<uint32_t>(payload.size()));
    std::memcpy(frame_buf.data() + 5, payload.data(), payload.size());

    // Deserializar
    CommandFrame out_frame{};
    std::vector<uint8_t> out_payload;
    assert(deserialize_command(frame_buf.data(), frame_buf.size(), out_frame, out_payload));
    assert(out_frame.opcode == static_cast<uint8_t>(Opcode::VK_QUEUE_SUBMIT));
    assert(out_frame.size == static_cast<uint32_t>(payload.size()));
    assert(out_payload == payload);

    // --- deserialize_command con buffer insuficiente ---
    uint8_t truncated[3] = {0x03, 0xFF, 0xFF};
    assert(!deserialize_command(truncated, 3, out_frame, out_payload));

    // --- read_frame_header con buffer insuficiente (menos de 5 bytes) ---
    assert(!read_frame_header(truncated, 3, out_frame));

    // --- opcode_to_string ---
    assert(std::strcmp(opcode_to_string(0x03), "VK_QUEUE_SUBMIT") == 0);
    assert(std::strcmp(opcode_to_string(0x01), "VK_CREATE_INSTANCE") == 0);
    assert(std::strcmp(opcode_to_string(0x02), "VK_CREATE_DEVICE") == 0);
    assert(std::strcmp(opcode_to_string(0x04), "VK_CMD_DRAW") == 0);
    assert(std::strcmp(opcode_to_string(0x05), "VK_CMD_DISPATCH") == 0);
    assert(std::strcmp(opcode_to_string(0xFE), "HEARTBEAT") == 0);
    assert(std::strcmp(opcode_to_string(0xFF), "ERROR") == 0);
    assert(std::strcmp(opcode_to_string(0x00), "UNKNOWN") == 0);

    return 0;
}
