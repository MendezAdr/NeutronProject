# T1.7 — `vkQueueSubmit` conectado al ring buffer (ICD Proxy)

**Archivo**: `client/icd_proxy/icd_proxy.cpp`  
**Fase**: 1 — ICD Proxy Mínimo  
**Estado**: Implementado y verificado (revisión de código)

## 1. Firma de la función

```c++
VkResult vkQueueSubmit(VkQueue queue,
                       uint32_t submitCount,
                       const VkSubmitInfo* pSubmits,
                       VkFence fence)
```

Coincide exactamente con la firma de la API Vulkan 1.0. Exportada con `extern "C"`.

## 2. Registro de llamadas (log)

Cada invocación se registra con nombre de función (`"vkQueueSubmit"`), ID de hilo y timestamp (misma infraestructura de logging que T1.2/T1.3).

## 3. Serializacion al ring buffer (Opcode 0x03 | Size | Payload)

Para cada `VkSubmitInfo` en `pSubmits[0..submitCount)`:

1. **Serializa el payload**: `agtl::serialize_submit_info(&pSubmits[i])` convierte la estructura a bytes (little-endian), incluyendo:
   - `waitSemaphoreCount` (uint32_t)
   - `commandBufferCount` (uint32_t)
   - `signalSemaphoreCount` (uint32_t)
   - Handles de semáforos de espera como `uint64_t`
   - Handles de command buffers como `uint64_t`
   - Handles de semáforos de señal como `uint64_t`
   - Relleno a alineación de 4 bytes (v1.0.md §5.2)

2. **Construye la trama completa**: `Opcode (1 byte = 0x03)` + `Size (uint32_t LE)` + `Payload` usando `agtl::write_frame_header()`.

3. **Escribe al ring buffer**: llama a `agtl::ring_buffer_write(frame.data(), frame.size())` (stub de T1.5).

## 4. Senalizacion del consumidor

Tras escribir todas las tramas, llama a `agtl::ring_buffer_signal_consumer()` (stub de T1.9: futex/eventfd wake).

## 5. Valor de retorno

Devuelve `VK_SUCCESS` (0).

## 6. Dependencias pendientes

| Paso | Descripcion | Estado |
|------|-------------|--------|
| T1.5 | Ring buffer productor (memfd_create + mmap write) | Pendiente (lowlevel-specialist) |
| T1.9 | Sincronizacion futex/eventfd | Pendiente (lowlevel-specialist) |

Mientras tanto, `ring_buffer_write` y `ring_buffer_signal_consumer` son stubs no-op que pueden ser reemplazados sin modificar `vkQueueSubmit`.

## 7. Metodo de prueba (T1.7)

1. Compilar `libagtl_vulkan_proxy.so`.
2. Preparar un `VkSubmitInfo` de prueba con semáforos y command buffers ficticios.
3. Llamar a `vkQueueSubmit(queue, 1, &submitInfo, fence)`.
4. Verificar:
   - El log muestra la llamada interceptada.
   - `ring_buffer_write` fue invocado con una trama cuya cabecera tiene Opcode = 0x03.
   - `ring_buffer_signal_consumer` fue invocado tras la escritura.
   - Retorno es `VK_SUCCESS`.

## 8. Limitaciones conocidas (`shortcut`)

- `shortcut: ring_buffer_write y ring_buffer_signal_consumer son stubs (no-op). La escritura real al ring buffer mmap y la senalizacion futex/eventfd se implementan en T1.5 y T1.9.`
