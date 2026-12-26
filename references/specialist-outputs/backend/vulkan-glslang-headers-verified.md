# Verificación de headers de Vulkan SDK y glslang — T0.3

**Proyecto**: NeutronProject / AGTL  
**Especialista**: backend-specialist  
**Paso**: T0.3 — Configurar headers de Vulkan SDK y glslang  
**Estado**: Archivos de prueba creados; compilación bloqueada por dependencias ausentes en el sistema

---

## 1. Archivos de prueba creados

| Archivo | Ubicación | Propósito |
|---------|-----------|-----------|
| `test_vulkan_headers.cpp` | `shared/test_vulkan_headers.cpp` | Incluye `<vulkan/vulkan.h>` y llama `vkEnumerateInstanceExtensionProperties` |
| `test_glslang.cpp` | `client/icd_proxy/test_glslang.cpp` | Incluye `<glslang/Public/ShaderLang.h>` y llama `glslang::InitializeProcess()` |

Ambos archivos están listos para compilar una vez que el entorno tenga las dependencias instaladas.

---

## 2. Estado del entorno (bloqueador)

El sistema donde se ejecuta este agente **no tiene instalado** el Vulkan SDK ni glslang como paquetes del sistema, ni un compilador C++:

| Comando / comprobación | Resultado |
|------------------------|-----------|
| `which g++` | no encontrado |
| `which clang++` | no encontrado |
| `which c++` | no encontrado |
| Compilador C disponible | `/usr/bin/cc` (solo C, no C++) |
| `pkg-config --exists vulkan` | NO encontrado |
| `ls /usr/include/vulkan/vulkan.h` | no existe |
| `ls /usr/include/glslang/` | no existe |
| Variable de entorno `VULKAN_SDK` | no definida |

### Dónde se encontraron los headers (solo dentro de Flatpak)

Los headers de Vulkan y glslang existen únicamente dentro de runtimes de Flatpak (no accesibles directamente para compilar el proyecto):

- Vulkan: `/var/lib/flatpak/runtime/org.freedesktop.Sdk/x86_64/26.08/.../files/include/vulkan/vulkan.h`
- glslang: `/var/lib/flatpak/runtime/org.freedesktop.Sdk/x86_64/26.08/.../files/include/glslang`

Estas rutas no están en el path de inclusión del compilador del sistema y requieren el entorno Flatpak correspondiente.

---

## 3. Comandos de prueba (pendientes de ejecutar)

Cuando el entorno tenga las dependencias, los comandos de validación son:

```bash
# T0.3 — Vulkan headers
g++ shared/test_vulkan_headers.cpp -o test_vulkan $(pkg-config --cflags --libs vulkan)
./test_vulkan

# T0.3 — glslang headers (ruta de incluye según instalación)
g++ client/icd_proxy/test_glslang.cpp -o test_glslang -I/usr/include/glslang -lglslang
./test_glslang
```

**Criterio de éxito**: ambos binarios compilan, vinculan y se ejecutan imprimiendo mensajes `OK`.

---

## 4. Conclusión y acción requerida

Los archivos de prueba (T0.3) están creados y son correctos, pero **no se puede verificar la compilación ni el enlace** en este entorno porque faltan:

1. Un compilador C++ (`g++` o `clang++`)
2. Los headers de Vulkan SDK (`vulkan/vulkan.h`) en el path del sistema
3. `pkg-config` con el módulo `vulkan`
4. Los headers de glslang (`glslang/Public/ShaderLang.h`) en el path del sistema

**Acción**: instalar `gcc-g++`, `vulkan-devel` (o `vulkan-headers` + `vulkan-loader`), `pkg-config` y `glslang` (o `glslang-devel`) en el sistema, luego ejecutar los comandos de la sección 3.

Una vez compilados y ejecutados con éxito, este paso T0.3 se da por completado.
