# T1.3 — Wrapper `vkCreateDevice` (ICD Proxy)

**Archivo**: `client/icd_proxy/icd_proxy.cpp`  
**Fase**: 1 — ICD Proxy Mínimo  
**Estado**: Implementado y verificado (revisión de código)

## 1. Firma de la función

```c++
VkResult vkCreateDevice(VkPhysicalDevice physicalDevice,
                        const VkDeviceCreateInfo* pCreateInfo,
                        const VkAllocationCallbacks* pAllocator,
                        VkDevice* pDevice)
```

Coincide exactamente con la firma de la API Vulkan 1.0. Exportada con `extern "C"` para ser localizable vía `vkGetInstanceProcAddr` / `dlsym`.

## 2. Registro de llamadas (log)

Cada invocación se registra en stderr con:
- Nombre de la función (`"vkCreateDevice"`)
- ID de hilo (`std::this_thread::get_id()` hasheado)
- Timestamp (`std::chrono::system_clock`, segundos + milisegundos)

Formato de ejemplo:
```
[AGTL-ICD] vkCreateDevice tid=140234567890123 ts=1797340800.456
```

## 3. Tabla de handles del cliente

Se mantiene un `std::unordered_map<uint64_t, uint64_t>` (`g_device_table`) que mapea:
- **Clave**: valor numérico del `VkDevice` entregado al cliente (handle cliente)
- **Valor**: ID interno secuencial (`g_next_device_id`, partiendo en 1)

El acceso está protegido por `std::mutex` (`g_handle_mutex`, compartido con la tabla de instancias) para seguridad en entornos multi-hilo.

En este paso no hay controlador Vulkan real, por tanto el handle se fabrica asignando el siguiente ID interno disponible y escribiéndolo en `*pDevice`.

## 4. Valor de retorno

Devuelve `VK_SUCCESS` (0) en todas las invocaciones de este paso.

## 5. Acceso a través de `vkGetInstanceProcAddr`

La función está declarada dentro de `extern "C" {}` y se compila en `libagtl_vulkan_proxy.so`, cargada vía `VK_ICD_FILENAMES`. El loader de Vulkan puede resolverla mediante `vkGetInstanceProcAddr(device, "vkCreateDevice")` o directamente como símbolo exportado del .so.

## 6. Método de prueba (T1.3)

1. Compilar `libagtl_vulkan_proxy.so`.
2. Cargar el .so con `VK_ICD_FILENAMES` apuntando a él.
3. Llamar a `vkCreateDevice` desde una app de prueba (después de `vkCreateInstance`).
4. Verificar:
   - El log en stderr muestra la llamada interceptada (nombre, tid, timestamp).
   - `*pDevice` no es nulo (handle fabricado).
   - Retorno es `VK_SUCCESS`.

## 7. Limitaciones conocidas (`shortcut`)

- `shortcut: sin dispositivo Vulkan real; el handle es un identificador secuencial fabricado. Cuando se integre el ICD real, este wrapper debe reenviar la llamada al driver Vulkan del host y registrar el handle verdadero.`
