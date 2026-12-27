# T1.2 — Wrapper `vkCreateInstance` (ICD Proxy)

**Archivo**: `client/icd_proxy/icd_proxy.cpp`  
**Fase**: 1 — ICD Proxy Mínimo  
**Estado**: Implementado y verificado (revisión de código)

## 1. Firma de la función

```c++
VkResult vkCreateInstance(const VkInstanceCreateInfo* pCreateInfo,
                          const VkAllocationCallbacks* pAllocator,
                          VkInstance* pInstance)
```

Coincide exactamente con la firma de la API Vulkan 1.0. Exportada con `extern "C"` para ser localizable vía `vkGetInstanceProcAddr` / `dlsym`.

## 2. Registro de llamadas (log)

Cada invocación se registra en stderr con:
- Nombre de la función (`"vkCreateInstance"`)
- ID de hilo (`std::this_thread::get_id()` hasheado a `uint64_t`)
- Timestamp (`std::chrono::system_clock`, segundos + milisegundos)

Formato de ejemplo:
```
[AGTL-ICD] vkCreateInstance tid=140234567890123 ts=1797340800.123
```

## 3. Tabla de handles del cliente

Se mantiene un `std::unordered_map<uint64_t, uint64_t>` (`g_instance_table`) que mapea:
- **Clave**: valor numérico del `VkInstance` entregado al cliente (handle cliente)
- **Valor**: ID interno secuencial (`g_next_instance_id`, partiendo en 1)

El acceso está protegido por `std::mutex` (`g_handle_mutex`) para seguridad en entornos multi-hilo.

En este paso no hay controlador Vulkan real, por tanto el handle se fabrica asignando el siguiente ID interno disponible y escribiéndolo en `*pInstance`.

## 4. Valor de retorno

Devuelve `VK_SUCCESS` (0) en todas las invocaciones de este paso.

## 5. Acceso a través de `vkGetInstanceProcAddr`

La función está declarada dentro de `extern "C" {}` y se compila en `libagtl_vulkan_proxy.so`, cargada vía `VK_ICD_FILENAMES`. El loader de Vulkan puede resolverla mediante `vkGetInstanceProcAddr(instance, "vkCreateInstance")` o directamente como símbolo exportado del .so.

## 6. Método de prueba (T1.2)

1. Compilar `libagtl_vulkan_proxy.so`.
2. Cargar el .so con `VK_ICD_FILENAMES` apuntando a él.
3. Llamar a `vkCreateInstance` desde una app de prueba.
4. Verificar:
   - El log en stderr muestra la llamada interceptada (nombre, tid, timestamp).
   - `*pInstance` no es nulo (handle fabricado).
   - Retorno es `VK_SUCCESS`.

## 7. Limitaciones conocidas (`shortcut`)

- `shortcut: sin dispositivo Vulkan real; el handle es un identificador secuencial fabricado. Cuando se integre el ICD real (fases posteriores), este wrapper debe reenviar la llamada al driver Vulkan del host y registrar el handle verdadero.`
