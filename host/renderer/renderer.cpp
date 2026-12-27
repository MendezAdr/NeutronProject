// host/renderer/renderer.cpp — Daemon renderer Vulkan (Fase 1, T1.4/T1.6/T1.9)
// Consumidor del ring buffer compartido: conecta via fichero de publicacion
// (argv[1], AGTL_RING_PATH o /tmp/agtl_ring.info), con fallback a fd heredado.
// Espera datos con futex (timeout acotado), lee tramas y muestra opcode/size.

#include <vulkan/vulkan.h>
#include <climits>
#include <cstdio>
#include <csignal>
#include <cstdlib>
#include <vector>
#include <unistd.h>
#include "types.h"
#include "protocol.h"
#include "ring_buffer.h"

namespace agtl {

volatile sig_atomic_t g_running = 1;

void handle_sigterm(int /*sig*/) {
    g_running = 0;
}

} // namespace agtl

int main(int argc, char** argv) {
    std::printf("AGTL Daemon Host v1.0 starting...\n");
    std::fflush(stdout);

    // Manejador de SIGTERM para salida limpia.
    std::signal(SIGTERM, agtl::handle_sigterm);
    std::signal(SIGINT, agtl::handle_sigterm);

    const char* ring_arg = (argc > 1) ? argv[1] : std::getenv("AGTL_RING_PATH");
    const char* path = (ring_arg != nullptr && ring_arg[0] != '\0')
                           ? ring_arg : agtl::AGTL_RING_INFO_DEFAULT;

    // Fallback: fd heredado pasado como argumento numerico o AGTL_RING_FD.
    int inherited_fd = -1;
    {
        const char* fd_str = nullptr;
        char* end = nullptr;
        std::strtol(path, &end, 10);
        if (end != path && *end == '\0') {
            fd_str = path;
        } else if (ring_arg == nullptr) {
            fd_str = std::getenv("AGTL_RING_FD");
        }
        if (fd_str != nullptr) {
            char* fd_end = nullptr;
            const long fd_num = std::strtol(fd_str, &fd_end, 10);
            if (fd_end != fd_str && *fd_end == '\0' && fd_num >= 0 && fd_num <= INT_MAX) {
                inherited_fd = static_cast<int>(fd_num);
            }
        }
    }

    // El cliente puede publicar el memfd despues de arrancar el daemon: esperar
    // hasta 30 s con rechequeo de g_running para que SIGTERM/SIGINT salga limpio.
    constexpr int kConnectTimeoutMs = 30000;
    bool connected = false;
    for (int waited_ms = 0; waited_ms < kConnectTimeoutMs && agtl::g_running; waited_ms += 100) {
        connected = agtl::agtl_ring_connect(path) ||
                    (inherited_fd >= 0 && agtl::agtl_ring_attach(inherited_fd));
        if (connected) {
            break;
        }
        usleep(100000);
    }
    if (!connected && agtl::g_running) {
        std::fprintf(stderr,
                     "AGTL Daemon Host: no se pudo conectar al ring buffer en '%s' "
                     "tras %d ms\n"
                     "  El productor debe publicar el memfd (agtl_ring_publish) antes.\n",
                     path, kConnectTimeoutMs);
        return 1;
    }

    if (connected) {
        std::vector<uint8_t> frame(agtl::agtl_ring_capacity());
        while (agtl::g_running) {
            agtl::agtl_ring_wait_data(100); // futex con timeout de 100 ms
            uint32_t frame_size = 0;
            while (agtl::g_running &&
                   agtl::agtl_ring_read(frame.data(), static_cast<uint32_t>(frame.size()), frame_size)) {
                agtl::CommandFrame header{};
                if (agtl::read_frame_header(frame.data(), frame_size, header)) {
                    std::printf("[AGTL] opcode=%s size=%u\n",
                                agtl::opcode_to_string(header.opcode), header.size);
                    std::fflush(stdout);
                }
            }
            agtl::agtl_ring_signal_producer(); // el productor puede reintentar si estaba lleno
        }
        agtl::agtl_ring_detach();
    }

    std::printf("AGTL Daemon Host shutting down...\n");
    std::fflush(stdout);
    return 0;
}
