# Fase 1 — Wrappers reales implementados (backend-specialist)

## Archivos modificados
- `shared/types/types.h`: eliminado `using Opcode = uint32_t;` (colisión con `enum class Opcode : uint8_t` de `shared/protocol/protocol.h`, bloqueo de compilación en `host/renderer/renderer.cpp`). Se conserva `using Handle = uint64_t;`.
- `client/icd_proxy/icd_proxy.cpp`: implementación real de T1.2, T1.3 y T1.7.
- `client/icd_proxy/meson.build`: incluye `protocol.cpp` y `ring_buffer.cpp` como fuentes del ICD y añade `../ring_buffer` a los include dirs.

## Qué hace el código
- Log unificado a stderr: `[AGTL-ICD] <funcion> tid=<gettid> ts=<ns monotonicos>`.
- `vkCreateInstance`: tras validar `pInstance`, inicializa y publica el ring buffer **una sola vez** (`std::call_once` → `agtl_ring_publish(path)`, con `AGTL_RING_PATH` o `AGTL_RING_INFO_DEFAULT` = `/tmp/agtl_ring.info`). Si falla, registra `[AGTL-ICD] ring init failed` y devuelve `VK_ERROR_INITIALIZATION_FAILED`; si tiene éxito, registra el handle y devuelve `VK_SUCCESS`.
- `vkCreateDevice`: tabla `std::unordered_map<uint64_t, uint64_t>` protegida con `std::mutex` (`g_device_table`), ids secuenciales con prefijo `0x4147544C00000000ULL` ("AGTL"), validación de puntero de salida, devuelve `VK_SUCCESS`.
- `vkQueueSubmit`: para cada `VkSubmitInfo` serializa con `serialize_submit_info`, construye la trama `Opcode(0x03) | Size(4 LE) | Payload` con `write_frame_header`, escribe con `ring_buffer_write` y tras las escrituras llama `ring_buffer_signal_consumer()`. Devuelve `VK_ERROR_OUT_OF_HOST_MEMORY` si la escritura falla.
- `vkGetInstanceProcAddr`: expone `vkEnumerateInstanceExtensionProperties`, `vkCreateInstance` (solo `instance == VK_NULL_HANDLE`), `vkCreateDevice` y `vkQueueSubmit` (tanto con `instance == NULL` como válida, porque el loader consulta core device functions por esta vía).
- `vkGetDeviceProcAddr`: expone `vkQueueSubmit` para cubrir la ruta de despacho por dispositivo.
- Símbolos `extern "C"` exportados directamente: `vkCreateInstance`, `vkCreateDevice`, `vkQueueSubmit`, `vkGetInstanceProcAddr`, `vkGetDeviceProcAddr`.

## Decisiones
- **ICD autocontenido**: `client/icd_proxy` se procesa antes que `shared/protocol` y `client/ring_buffer` en el `meson.build` raíz, así que no puede usar `link_with` sobre esos targets. En lugar de modificar el `meson.build` raíz (fuera de scope), se compilan `../../shared/protocol/protocol.cpp` y `../ring_buffer/ring_buffer.cpp` dentro de `libagtl_vulkan_proxy.so`. Esto además evita depender de que otros `.so` estén cargados cuando el loader hace `dlopen` del ICD.
- **Ring buffer**: `#include "ring_buffer.h"` incondicional. Se usan `agtl_ring_publish` (inicialización + publicación de `<pid> <fd>`), `ring_buffer_write` → `agtl_ring_write` y `ring_buffer_signal_consumer` → `agtl_ring_signal_consumer`. Ya no hay stubs no-op.

## Verificación en este sandbox
**NO COMPILADO**: no hay compilador C++ (`g++`/`clang++` ausentes, `cc1plus` no existe) ni headers de Vulkan (`pkg-config --exists vulkan` falla). No se reclama compilación ni test exitoso.

## Comandos de compilación y prueba en Arch/CachyOS
```bash
sudo pacman -S --needed gcc vulkan-devel glslang meson ninja vulkan-tools
meson setup build
meson compile -C build

# Test mínimo de interceptación (T1.2/T1.3/T1.7):
VK_ICD_FILENAMES="$PWD/build/client/icd_proxy/libagtl_vulkan_proxy.so" \
  vkcube 2>&1 | tee /tmp/agtl-icd.log
grep -E '\[AGTL-ICD\] (vkCreateInstance|vkCreateDevice|vkQueueSubmit|ring init failed)' /tmp/agtl-icd.log
cat "${AGTL_RING_PATH:-/tmp/agtl_ring.info}"   # debe contener "<pid> <fd>"
```

## Riesgos / coordinación
- `agtl_ring_signal_consumer` está en `client/ring_buffer/ring_buffer.cpp`, que ya se compila dentro del ICD, así que no hay símbolos sin resolver en `dlopen`.
- El bug previo de `agtl_ring_write` (suma duplicada de la cabecera de 5 bytes) ya fue corregido por lowlevel-specialist; la trama construida aquí cumple la validación `read_le32(data + 1) == size - 5`.
- `shortcut: los handles fabricados son "AGTL|id" y no se traducen aún a handles reales del host; la traducción llegará con el daemon renderer (T1.4/T1.10).`
