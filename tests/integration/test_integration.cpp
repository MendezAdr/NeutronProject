// tests/integration/test_integration.cpp — Pruebas de integración T1.1–T1.9
// Verifica el flujo cliente → ring buffer → host sin depender de que el build
// de meson haya generado los .so (compila icd_proxy.cpp, ring_buffer.cpp,
// protocol.cpp y types.cpp directamente en el ejecutable).
//
// Métodos probados:
//   T1.1  ICD proxy expone vkGetInstanceProcAddr / vkCreateInstance /
//         vkCreateDevice / vkQueueSubmit
//   T1.2  vkCreateInstance → VK_SUCCESS + handle no nulo
//   T1.3  vkCreateDevice   → VK_SUCCESS + handle no nulo
//   T1.5  Ring buffer: productor escribe trama, consumidor la lee
//   T1.6  agtl_ring_connect conecta el lado consumidor al memfd publicado
//         (probado en proceso hijo, vía /proc/<pid>/fd/<fd>)
//   T1.7  vkQueueSubmit envía comando al ring buffer (opcode 0x03)
//   T1.9  100 iteraciones submit+read sin deadlock (futex sincronización)

#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include <vulkan/vulkan.h>
#include "protocol.h"
#include "ring_buffer.h"

namespace {

// Ruta al fichero de información del ring (sobrescribible vía AGTL_RING_PATH).
const char* ring_info_path() {
    const char* env = std::getenv("AGTL_RING_PATH");
    if (env != nullptr && env[0] != '\0') {
        return env;
    }
    return "/tmp/agtl_ring_test.info";
}

} // namespace

int main() {
    using namespace agtl;

    // =====================================================================
    // T1.1: ICD proxy expone sus puntos de entrada (compilado directamente)
    // =====================================================================
    auto get_proc = reinterpret_cast<PFN_vkVoidFunction (*)(VkInstance, const char*)>(vkGetInstanceProcAddr);
    assert(get_proc != nullptr);

    auto enum_ext = reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(
        get_proc(VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties"));
    assert(enum_ext != nullptr);

    auto create_inst = reinterpret_cast<PFN_vkCreateInstance>(
        get_proc(VK_NULL_HANDLE, "vkCreateInstance"));
    assert(create_inst != nullptr);

    auto create_dev = reinterpret_cast<PFN_vkCreateDevice>(
        get_proc(VK_NULL_HANDLE, "vkCreateDevice"));
    assert(create_dev != nullptr);

    auto queue_submit = reinterpret_cast<PFN_vkQueueSubmit>(
        get_proc(VK_NULL_HANDLE, "vkQueueSubmit"));
    assert(queue_submit != nullptr);

    // =====================================================================
    // T1.2: vkCreateInstance → VK_SUCCESS + handle no nulo
    // (inicializa el ring buffer y publica AGTL_RING_PATH)
    // =====================================================================
    // Ruta única para evitar colisiones entre procesos.
    setenv("AGTL_RING_PATH", ring_info_path(), 1);

    uint32_t ext_count = 0;
    assert(enum_ext(nullptr, &ext_count, nullptr) == VK_SUCCESS);

    VkInstance instance = VK_NULL_HANDLE;
    VkInstanceCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    assert(create_inst(&ci, nullptr, &instance) == VK_SUCCESS);
    assert(instance != VK_NULL_HANDLE);

    // El ring buffer debe estar publicado en AGTL_RING_PATH
    FILE* info = fopen(ring_info_path(), "r");
    assert(info != nullptr);
    fclose(info);

    // =====================================================================
    // T1.3: vkCreateDevice → VK_SUCCESS + handle no nulo
    // =====================================================================
    VkDevice device = VK_NULL_HANDLE;
    VkDeviceCreateInfo di{};
    di.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    assert(create_dev(VK_NULL_HANDLE, &di, nullptr, &device) == VK_SUCCESS);
    assert(device != VK_NULL_HANDLE);

    // =====================================================================
    // T1.7: vkQueueSubmit escribe trama VK_QUEUE_SUBMIT en el ring buffer
    // T1.5: Consumidor lee la trama (probado en proceso hijo vía fork)
    // =====================================================================
    VkQueue queue = reinterpret_cast<VkQueue>(0xDEADBEEFULL);
    VkSemaphore sem_wait = reinterpret_cast<VkSemaphore>(0x1111ULL);
    VkSemaphore sem_signal = reinterpret_cast<VkSemaphore>(0x2222ULL);
    VkCommandBuffer cb = reinterpret_cast<VkCommandBuffer>(0x3333ULL);

    VkSubmitInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount = 1;
    si.pWaitSemaphores = &sem_wait;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cb;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &sem_signal;

    // vkGetDeviceProcAddr también debe devolver vkQueueSubmit
    auto qsb = reinterpret_cast<PFN_vkQueueSubmit>(
        vkGetDeviceProcAddr(device, "vkQueueSubmit"));
    assert(qsb != nullptr);

    // =====================================================================
    // T1.6 + T1.5 + T1.7: fork — hijo es consumidor (agtl_ring_connect),
    // padre es productor (vkQueueSubmit). Verifica que el hijo lee lo que
    // el padre escribe, mediante memfd compartido + /proc/<pid>/fd/<fd>.
    // =====================================================================
    pid_t pid = fork();
    assert(pid >= 0);

    if (pid == 0) {
        // ---------- HIJO: consumidor ----------
        // Conectar al ring buffer publicado por el padre (ruta explícita,
        // no el valor por defecto /tmp/agtl_ring.info).
        assert(agtl_ring_connect(ring_info_path()));
        assert(agtl_ring_base() != nullptr);
        assert(agtl_ring_capacity() > 0);

        // Leer 100 tramas (una por cada submit del padre).
        for (int i = 0; i < 100; ++i) {
            assert(agtl_ring_wait_data(100));
            uint8_t read_buf[512];
            uint32_t read_size = 0;
            assert(agtl_ring_read(read_buf, sizeof(read_buf), read_size));
            assert(read_size >= 5); // al menos cabecera

            CommandFrame frame{};
            std::vector<uint8_t> payload;
            assert(deserialize_command(read_buf, read_size, frame, payload));
            assert(frame.opcode == static_cast<uint8_t>(Opcode::VK_QUEUE_SUBMIT));
            assert(payload.size() % 4 == 0); // alineación a 4 bytes (v1.0 §5.2)
        }

        agtl_ring_detach();
        _exit(0);
    }

    // ---------- PADRE: productor ----------
    // vkQueueSubmit escribe 100 tramas; el hijo las lee.
    for (int i = 0; i < 100; ++i) {
        assert(queue_submit(queue, 1, &si, VK_NULL_HANDLE) == VK_SUCCESS);
    }

    int status = 0;
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 0);

    // =====================================================================
    // T1.9: 100 iteraciones completadas sin deadlock (futex sincronización)
    // (ya verificadas arriba en el bucle padre-hijo)
    // =====================================================================

    agtl_ring_detach();

    return 0;
}
