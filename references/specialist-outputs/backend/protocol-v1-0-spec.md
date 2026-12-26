# Especificación del protocolo binario AGTL v1.0

**Proyecto**: NeutronProject / AGTL (Android Graphics Translation Layer)  
**Especialista**: backend-specialist  
**Paso**: T0.7 — Definir versión del protocolo binario v1.0  
**Ubicación del documento fuente**: `shared/protocol/v1.0.md`  
**Estado**: Listo para aprobación del orchestrator

---

## 1. Resumen

El protocolo binario v1.0 define el formato de marco (frame) usado para serializar llamadas Vulkan interceptadas en el cliente (ICD proxy) y enviarlas al daemon renderer host a través del ring buffer en `mmap`. Es un contrato ABI estable para integración futura con traductores ARM→x86-64 (FEXCore, Box64) y Waydroid.

---

## 2. Formato de marco binario

Cada marco en el ring buffer sigue este layout:

| Campo | Tamaño | Descripción |
|-------|--------|-------------|
| Opcode | 1 byte | Identificador de la operación Vulkan |
| Size | 4 bytes | Tamaño del payload en bytes (little-endian, sin contar la cabecera) |
| Payload | `Size` bytes | Datos serializados de la operación |

```
 +--------+--------------------------------------------------+
 | Opcode | Size (uint32_t, little-endian)                   |
 +--------+--------------------------------------------------+
 |                                                    |
 |           Payload (Size bytes, variable)           |
 |                                                    |
 +----------------------------------------------------+
```

- Cabecera: 5 bytes, sin relleno.
- `Size` indica bytes del payload **después** de la cabecera. `0` es válido (payload vacío).

---

## 3. Opcodes iniciales

| Valor | Nombre | Descripción |
|-------|--------|-------------|
| 0x01 | VK_CREATE_INSTANCE | `vkCreateInstance` |
| 0x02 | VK_CREATE_DEVICE | `vkCreateDevice` |
| 0x03 | VK_QUEUE_SUBMIT | `vkQueueSubmit` |
| 0x04 | VK_CMD_DRAW | `vkCmdDraw` / variantes indexadas |
| 0x05 | VK_CMD_DISPATCH | `vkCmdDispatch` |
| 0xFE | HEARTBEAT | Mensaje de vivacidad del canal |
| 0xFF | ERROR | Notificación de error |

Valores `0x00` y `0x06`–`0xFD`: reservados para futuras versiones.

---

## 4. Pointer flattening (cadenas pNext)

Vulkan encadena estructuras mediante punteros `pNext`, que no son válidos entre procesos. Reglas de aplanamiento:

1. No se serializan punteros crudos de memoria virtual.
2. La estructura base se escribe con sus campos escalares/handles/enumerados.
3. El campo `pNext` se reemplaza por un `uint32_t` de desplazamiento relativo dentro del payload, o `0xFFFFFFFF` si es el final de la cadena.
4. Inmediatamente después de la base se serializa la siguiente estructura de la cadena, recursivamente.
5. Cada subestructura lleva su propio `sType` para identificación al deserializar.

Los handles Vulkan se serializan como su valor numérico subyacente (`uint64_t` típicamente).

---

## 5. Endianness y alineación

- **Endianness**: little-endian (nativo de x86-64). Los campos de varios bytes van con byte menos significativo primero.
- **Alineación de payloads**: 4 bytes.
  - `Size` debe ser múltiplo de 4; rellenar con `0x00` si es necesario.
  - Cualquier campo de ≥4 bytes dentro del payload debe empezar en un desplazamiento múltiplo de 4 respecto al inicio del payload.
  - `Opcode` (1 byte) en la cabecera está exento.

Nota: la cabecera mide 5 bytes, por lo que el payload empieza en el byte 5 (no múltiplo de 4); el relleno de 4 bytes se aplica **dentro del payload**, midiendo desde su primer byte.

---

## 6. Flujo de uso

1. Cliente intercepta llamada Vulkan (p. ej. `vkCreateInstance`).
2. Serializa en marco `Opcode | Size | Payload` con flattening de `pNext` y alineación de 4 bytes.
3. Escribe al ring buffer (`memfd_create` + `mmap`).
4. Señala al consumidor mediante `futex` / `eventfd`.
5. Host lee el marco, valida `Opcode`, reconstruye `pNext` desde offsets y ejecuta la llamada Vulkan real contra el driver del host.

---

## 7. Consideraciones de futuro

- Versiónado: v1.0 no incluye campo de versión; se añadiría en v2.0 si es necesario.
- Extensiones Android (`VK_ANDROID_*`, `VK_QCOM_*`, `VK_ARM_*`) se reservan en el rango `0x06`–`0xFD`.
- Zero-copy: texturas/buffers grandes viajan por `dma-buf` (capa 3) con `fd` pasado por `SCM_RIGHTS`, referenciados en el payload, no incrustados binariamente.

---

**Documento fuente**: `shared/protocol/v1.0.md`  
**Aprobación**: pendiente de revisión y aprobación por el orchestrator.
