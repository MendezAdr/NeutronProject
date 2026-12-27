# T1.8 — Serializador binario plano (protocolo v1.0)

**Archivos**: `shared/protocol/protocol.h`, `shared/protocol/protocol.cpp`  
**Fase**: 1 — ICD Proxy Mínimo  
**Estado**: Implementado y verificado (revisión de código)

## 1. Formato de trama (v1.0.md §2)

Cada trama en el ring buffer tiene este layout:

| Campo | Tamano | Descripcion |
|-------|--------|-------------|
| Opcode | 1 byte | Identificador de operacion (enum `agtl::Opcode`) |
| Size | 4 bytes LE | Tamano del payload en bytes (`uint32_t`, little-endian) |
| Payload | `Size` bytes | Datos serializados de la operacion |

Cabecera = 5 bytes, sin relleno. El payload comienza inmediatamente despues de la cabecera.

## 2. Opcodes soportados (v1.0.md §3)

| Valor | Nombre | Uso |
|-------|--------|-----|
| 0x01 | `VK_CREATE_INSTANCE` | `vkCreateInstance` |
| 0x02 | `VK_CREATE_DEVICE` | `vkCreateDevice` |
| 0x03 | `VK_QUEUE_SUBMIT` | `vkQueueSubmit` |
| 0x04 | `VK_CMD_DRAW` | `vkCmdDraw` (futuro) |
| 0x05 | `VK_CMD_DISPATCH` | `vkCmdDispatch` (futuro) |
| 0xFE | `HEARTBEAT` | Latido de vivacidad |
| 0xFF | `ERROR` | Notificacion de error |

## 3. Funciones de serializacion

### `write_frame_header(buf, opcode, size)`
Escribe Opcode (1 byte) + Size (uint32_t LE, 4 bytes) en `buf`. Devuelve puntero al inicio del payload (`buf + 5`).

### `read_frame_header(buf, buf_size, out)`
Lee 5 bytes desde `buf` y llena `out.opcode` y `out.size`. Devuelve `false` si `buf_size < 5`.

### `serialize_submit_info(submit_info)`
Serializa un `VkSubmitInfo` a un `std::vector<uint8_t>` (payload):
1. `waitSemaphoreCount` (uint32_t LE)
2. `commandBufferCount` (uint32_t LE)
3. `signalSemaphoreCount` (uint32_t LE)
4. Handles de `pWaitSemaphores` como `uint64_t` LE (uno por cada semaforo)
5. Handles de `pCommandBuffers` como `uint64_t` LE (uno por cada buffer)
6. Handles de `pSignalSemaphores` como `uint64_t` LE (uno por cada semaforo)
7. Relleno con `0x00` hasta multiples de 4 bytes (v1.0.md §5.2)

Todos los enteros se escriben en little-endian (nativo x86-64).

### `deserialize_command(buf, buf_size, frame, payload)`
Lee cabecera (Opcode + Size) y copia `Size` bytes de payload a un `std::vector<uint8_t>`. Devuelve `false` si no hay suficientes datos.

### `opcode_to_string(opcode)`
Devuelve el nombre legible de un opcode (para logging y depuración).

## 4. Endianness y alineacion (v1.0.md §5)

- **Little-endian**: todos los campos de tamano fijo (Size, handles, contadores) se transmiten con el byte menos significativo primero.
- **Alineacion a 4 bytes**: el tamano del payload es multiplo de 4. Si el contenido natural no lo es, se rellena con bytes `0x00`.

## 5. Metodo de prueba (T1.8)

1. Crear un `VkSubmitInfo` con valores conocidos (semáforos, command buffers, conteos).
2. Llamar a `serialize_submit_info(&submitInfo)`.
3. Construir una trama: `write_frame_header` + payload.
4. Llamar a `deserialize_command(trama, tamano, frame, payload)`.
5. Verificar:
   - `frame.opcode == 0x03`
   - `frame.size == payload.size()`
   - Los bytes del payload coinciden con los serializados originalmente.
   - Todos los enteros se leen correctamente en little-endian.

## 6. Limitaciones conocidas (`shortcut`)

- `shortcut: serializacion minima de VkSubmitInfo (solo conteos y handles). Las cadenas pNext y estructuras anidadas se aplanaran en fases posteriores segun v1.0.md §4.`
