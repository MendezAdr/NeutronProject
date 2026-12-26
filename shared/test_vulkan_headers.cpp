// T0.3 — Verifica que los headers de Vulkan SDK estén disponibles y compilan.
// Compilación esperada:
//   g++ shared/test_vulkan_headers.cpp -o test_vulkan $(pkg-config --cflags --libs vulkan)
//
// Nota: este archivo solo valida que los HEADERS se encuentren y que la API
// de Vulkan se llame correctamente. La ejecución requiere un driver Vulkan
// cargado en el sistema (no es requisito de este paso).
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstdlib>

int main() {
    // vkEnumerateInstanceExtensionProperties no requiere instancia ni device;
    // consulta las extensiones de instancia disponibles.
    uint32_t extensionCount = 0;
    VkResult result = vkEnumerateInstanceExtensionProperties(
        nullptr,          // pLayerName: nullptr => extensiones globales de instancia
        &extensionCount,  // pPropertyCount: salida, número de extensiones
        nullptr           // pProperties: nullptr => solo devuelve el conteo
    );

    if (result != VK_SUCCESS) {
        std::printf("FAIL: vkEnumerateInstanceExtensionProperties devolvió %d\n", result);
        return 1;
    }

    std::printf("OK: <vulkan/vulkan.h> compilado y vinculado\n");
    std::printf("OK: vkEnumerateInstanceExtensionProperties llamada correctamente\n");
    std::printf("OK: conteo de extensiones de instancia (con pProperties=nullptr): %u\n", extensionCount);
    return 0;
}
