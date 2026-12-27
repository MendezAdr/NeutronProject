// client/icd_proxy/icd_proxy.cpp — ICD proxy Vulkan (Fase 1, T1.1/T1.2/T1.3/T1.7)
// libagtl_vulkan_proxy.so cargado vía VK_ICD_FILENAMES. Intercepta llamadas
// Vulkan del cliente y las serializa al ring buffer (capas 1 y 2 de AGTL).
//
// Entrada ICD: vkGetInstanceProcAddr / vkGetDeviceProcAddr. El loader del
// cliente obtiene punteros a nuestras funciones wrapper y las invoca en lugar
// del driver real.

#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#include "types.h"
#include "protocol.h"
#include "ring_buffer.h"

namespace agtl {

void log_call(const char* name) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    const long long ts_ns = static_cast<long long>(ts.tv_sec) * 1000000000LL +
                            static_cast<long long>(ts.tv_nsec);
    const long tid = syscall(SYS_gettid);
    std::fprintf(stderr, "[AGTL-ICD] %s tid=%ld ts=%lld\n", name, tid, ts_ns);
}

// Handles fabricados: prefijo "AGTL" + id secuencial (no colisionan con
// punteros reales del driver y permiten al host identificar el objeto).
constexpr uint64_t kHandleTag = 0x4147544C00000000ULL;

std::mutex g_instance_mutex;
std::unordered_map<uint64_t, uint64_t> g_instance_table;
uint64_t g_next_instance_id = 1;

std::mutex g_device_mutex;
std::unordered_map<uint64_t, uint64_t> g_device_table;
uint64_t g_next_device_id = 1;

uint64_t register_handle(std::mutex& mutex,
                         std::unordered_map<uint64_t, uint64_t>& table,
                         uint64_t& next_id) {
    std::lock_guard<std::mutex> lock(mutex);
    const uint64_t id = next_id++;
    table[kHandleTag | id] = id;
    return kHandleTag | id;
}

std::once_flag g_ring_init_flag;
bool g_ring_init_ok = false;

// Publica "<pid> <fd>" una sola vez para que el daemon pueda conectarse.
bool ensure_ring_initialized() {
    std::call_once(g_ring_init_flag, []() {
        const char* path = std::getenv("AGTL_RING_PATH");
        g_ring_init_ok = agtl_ring_publish(
            (path != nullptr && path[0] != '\0') ? path : AGTL_RING_INFO_DEFAULT);
    });
    return g_ring_init_ok;
}

// Wrapper para vkEnumerateInstanceExtensionProperties. Fase mínima: reporta
// cero extensiones y devuelve VK_SUCCESS. En fases posteriores aquí se listan
// las extensiones que AGTL soporta / intercepta.
VKAPI_ATTR VkResult VKAPI_CALL wrapper_EnumerateInstanceExtensionProperties(
    const char* pLayerName,
    uint32_t* pPropertyCount,
    VkExtensionProperties* pProperties) {
    log_call("vkEnumerateInstanceExtensionProperties");
    if (pPropertyCount == nullptr) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    *pPropertyCount = 0;
    if (pProperties != nullptr) {
        // No hay propiedades que escribir todavía.
    }
    return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL wrapper_CreateInstance(
    const VkInstanceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkInstance* pInstance) {
    log_call("vkCreateInstance");
    if (pInstance == nullptr) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    if (!ensure_ring_initialized()) {
        std::fprintf(stderr, "[AGTL-ICD] ring init failed\n");
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    const uint64_t client_handle = register_handle(
        g_instance_mutex, g_instance_table, g_next_instance_id);
    *pInstance = reinterpret_cast<VkInstance>(static_cast<uintptr_t>(client_handle));
    return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL wrapper_CreateDevice(
    VkPhysicalDevice physicalDevice,
    const VkDeviceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDevice* pDevice) {
    log_call("vkCreateDevice");
    if (pDevice == nullptr) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    const uint64_t client_handle = register_handle(
        g_device_mutex, g_device_table, g_next_device_id);
    *pDevice = reinterpret_cast<VkDevice>(static_cast<uintptr_t>(client_handle));
    return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL wrapper_QueueSubmit(
    VkQueue queue,
    uint32_t submitCount,
    const VkSubmitInfo* pSubmits,
    VkFence fence) {
    log_call("vkQueueSubmit");
    if (submitCount > 0 && pSubmits == nullptr) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }

    constexpr size_t kHeaderSize = 5;
    bool ok = true;
    uint32_t frames_written = 0;
    for (uint32_t i = 0; i < submitCount; ++i) {
        const std::vector<uint8_t> payload = serialize_submit_info(&pSubmits[i]);
        std::vector<uint8_t> frame(kHeaderSize + payload.size());
        write_frame_header(frame.data(),
                           static_cast<uint8_t>(Opcode::VK_QUEUE_SUBMIT),
                           static_cast<uint32_t>(payload.size()));
        std::memcpy(frame.data() + kHeaderSize, payload.data(), payload.size());
        if (!ring_buffer_write(frame.data(), static_cast<uint32_t>(frame.size()))) {
            std::fprintf(stderr, "[AGTL-ICD] vkQueueSubmit ring_buffer_write failed\n");
            ok = false;
            break;
        }
        ++frames_written;
    }
    if (frames_written > 0) {
        ring_buffer_signal_consumer();
    }
    return ok ? VK_SUCCESS : VK_ERROR_OUT_OF_HOST_MEMORY;
}

} // namespace agtl

extern "C" {

// Punto de entrada del ICD. El loader de Vulkan llama a esta función para
// obtener punteros a todas las funciones de Vulkan.
//
// Elección de exposición: vkCreateInstance solo con instance == VK_NULL_HANDLE
// (función de instancia global); vkCreateDevice y vkQueueSubmit se devuelven
// siempre (el loader las consulta tanto con NULL como con una instancia válida).
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(
    VkInstance instance,
    const char* pName) {
    if (pName == nullptr) {
        return nullptr;
    }
    if (std::strcmp(pName, "vkEnumerateInstanceExtensionProperties") == 0) {
        return reinterpret_cast<PFN_vkVoidFunction>(
            agtl::wrapper_EnumerateInstanceExtensionProperties);
    }
    if (instance == VK_NULL_HANDLE &&
        std::strcmp(pName, "vkCreateInstance") == 0) {
        return reinterpret_cast<PFN_vkVoidFunction>(agtl::wrapper_CreateInstance);
    }
    if (std::strcmp(pName, "vkCreateDevice") == 0) {
        return reinterpret_cast<PFN_vkVoidFunction>(agtl::wrapper_CreateDevice);
    }
    if (std::strcmp(pName, "vkQueueSubmit") == 0) {
        return reinterpret_cast<PFN_vkVoidFunction>(agtl::wrapper_QueueSubmit);
    }
    return nullptr;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetDeviceProcAddr(
    VkDevice device,
    const char* pName) {
    if (pName != nullptr && std::strcmp(pName, "vkQueueSubmit") == 0) {
        return reinterpret_cast<PFN_vkVoidFunction>(agtl::wrapper_QueueSubmit);
    }
    return nullptr;
}

// Símbolos exportados directamente (además de vía vkGetInstanceProcAddr).
VKAPI_ATTR VkResult VKAPI_CALL vkCreateInstance(
    const VkInstanceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkInstance* pInstance) {
    return agtl::wrapper_CreateInstance(pCreateInfo, pAllocator, pInstance);
}

VKAPI_ATTR VkResult VKAPI_CALL vkCreateDevice(
    VkPhysicalDevice physicalDevice,
    const VkDeviceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDevice* pDevice) {
    return agtl::wrapper_CreateDevice(physicalDevice, pCreateInfo, pAllocator, pDevice);
}

VKAPI_ATTR VkResult VKAPI_CALL vkQueueSubmit(
    VkQueue queue,
    uint32_t submitCount,
    const VkSubmitInfo* pSubmits,
    VkFence fence) {
    return agtl::wrapper_QueueSubmit(queue, submitCount, pSubmits, fence);
}

} // extern "C"
