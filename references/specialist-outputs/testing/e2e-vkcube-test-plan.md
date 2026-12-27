# Plan de prueba end-to-end T1.10 — vkcube → ICD proxy → ring buffer → daemon host

**Proyecto**: NeutronProject / AGTL (Android Graphics Translation Layer)  
**Paso**: T1.10 — Fase 1 «ICD Proxy Mínimo» (PLAN.md §6)  
**Especialista**: testing-specialist  
**Ubicación del script**: `tests/integration/test_e2e_vkcube.sh`  
**Ubicación del plan**: `references/specialist-outputs/testing/e2e-vkcube-test-plan.md`  
**Estado**: Borrador — entorno de desarrollo sin Vulkan SDK completo (ver §7)

---

## 1. Objetivo

Verificar que una aplicación Vulkan real (vkcube) puede ejecutarse con el ICD proxy de AGTL (`libagtl_vulkan_proxy.so`) cargado vía `VK_ICD_FILENAMES`, que sus llamadas Vulkan sean interceptadas, serializadas al ring buffer, y consumidas/procesadas por el daemon host (`agtl_renderer`).

Flujo bajo prueba:

```
vkcube → VK_ICD_FILENAMES → libagtl_vulkan_proxy.so → ring buffer (mmap) → agtl_renderer (daemon host)
```

Este es el test de humo ("smoke test") de Fase 1. El criterio de aceptación de Fase 1 (PLAN.md §13.2) requiere que vkcube renderice un triángulo/cubo en la ventana del host.

---

## 2. Alcance y archivos

| Archivo | Propósito | Modificable por este especialista |
|---------|-----------|-----------------------------------|
| `tests/integration/test_e2e_vkcube.sh` | Script de prueba end-to-end ejecutable | ✅ Sí (crear) |
| `tests/integration/meson.build` | Target de prueba meson para invocar el script | ✅ Sí (editar) |
| `references/specialist-outputs/testing/e2e-vkcube-test-plan.md` | Este documento (plan de prueba) | ✅ Sí (crear) |

**No modificar**: `client/`, `host/`, `shared/`, `build/`, `.opencode/`, `PLAN.md`, `TEORIA.md`, `AGENTS.md`.

---

## 3. Prerrequisitos

### 3.1 Software (host de desarrollo)

| Herramienta | Versión mínima | Propósito | Estado en este entorno (§7) |
|-------------|----------------|-----------|-----------------------------|
| meson | ≥ 1.3 | Build system AGTL | ✅ `/home/adrian/.local/bin/meson` |
| ninja | — | Backend de meson | ❌ Ausente |
| gcc / g++ | C++17 | Compilar C++ | ⚠️ gcc sí, g++ no |
| cmake | ≥ 3.16 | Compilar vkcube (Vulkan-Samples) | ❌ Ausente |
| Vulkan-Headers | — | `vulkan/vulkan.h` | ⚠️ headers en `/tmp/opencode/prefix/` |
| Vulkan Loader | — | `libvulkan.so` + `vulkaninfo` | ❌ Ausente |
| GLFW | — | Ventana de vkcube | ❌ Ausente |
| glm | — | Matemáticas de vkcube | ❌ Ausente |
| Vulkan SDK (LunarG) o Vulkan-Samples | — | Fuente/precompilado de vkcube | ❌ No instalado |

### 3.2 Hardware

| Requisito | Valor | Estado (§8) |
|-----------|-------|-------------|
| GPU con Vulkan | Intel HD 530 (Skylake GT2) detectada | ✅ Coincide con PLAN.md §2.2 |
| Nodo de renderizado | `/dev/dri/renderD*` | Por verificar |
| Servidor de ventanas | X11 o Wayland | Por verificar |

### 3.3 Artefactos de AGTL (generados por el build)

| Artefacto | Ruta esperada | Generado por |
|-----------|---------------|--------------|
| ICD proxy | `build/client/icd_proxy/libagtl_vulkan_proxy.so` | `client/icd_proxy/meson.build` |
| Daemon host | `build/host/renderer/agtl_renderer` | `host/renderer/meson.build` |
| Ring buffer lib | `build/client/ring_buffer/libagtl_ring_buffer.so` | `client/ring_buffer/meson.build` |
| Serializer lib | `build/client/serializer/libagtl_serializer.so` | `client/serializer/meson.build` |

---

## 4. Métodos de prueba

Cada método tiene un ID, un procedimiento, qué se verifica y el criterio de éxito.

### T1.10-a: vkcube compila correctamente

**Procedimiento**:
1. Clonar `https://github.com/KhronosGroup/Vulkan-Samples.git` (o usar el Vulkan SDK de LunarG).
2. Configurar con CMake activando `BUILD_VKCUBE=ON`.
3. Compilar el target `vkcube` (`cmake --build build --target vkcube -j$(nproc)`).

**Qué se verifica**: El binario `vkcube` se genera sin errores de compilación.

**Criterio de éxito**: `cmake --build build --target vkcube` finaliza con código de salida 0 y se obtiene un ejecutable `vkcube`.

**Bloqueo**: Requiere cmake, g++, Vulkan-Headers, GLFW, glm — ninguno instalado en este entorno (§7).

---

### T1.10-b: vkcube ejecuta con `VK_ICD_FILENAMES` apuntando a `libagtl_vulkan_proxy.so`

**Procedimiento**:
1. Compilar AGTL: `meson setup build && meson compile -C build`.
2. Localizar `build/client/icd_proxy/libagtl_vulkan_proxy.so`.
3. Crear un manifiesto ICD JSON (ej. `/tmp/agtl_icd.json`):

```json
{
  "file_format_version": "1.0.0",
  "ICD": {
    "library_path": "<ruta absoluta a libagtl_vulkan_proxy.so>",
    "api_version": "1.0.0"
  }
}
```

4. Ejecutar:

```bash
VK_ICD_FILENAMES=/tmp/agtl_icd.json ./build/vkcube
```

**Qué se verifica**: El Vulkan loader carga el ICD proxy en lugar del driver nativo; vkcube inicia sin fallar al cargar la instancia.

**Criterio de éxito**: vkcube arranca y `vkEnumerateInstanceExtensionProperties` (interceptado por el proxy) responde `VK_SUCCESS`.

---

### T1.10-c: El daemon host arranca y se mantiene en ejecución

**Procedimiento**:
1. Ejecutar `build/host/renderer/agtl_renderer` en segundo plano (o en una terminal aparte).
2. Verificar que el proceso permanece vivo y no crashea al iniciar.
3. Opcional: verificar que crea/abre el ring buffer en mmap y espera comandos.

**Qué se verifica**: El proceso host está vivo y escuchando en el ring buffer compartido.

**Criterio de éxito**: `agtl_renderer` ejecuta sin crashear y su PID es obtenible (`pgrep agtl_renderer`).

---

### T1.10-d: vkcube crea ventana y renderiza (intenta el primer frame)

**Procedimiento**:
1. Con el daemon host ya ejecutando, lanzar vkcube con `VK_ICD_FILENAMES`.
2. Observar que se abre una ventana.
3. Verificar que se intenta renderizar al menos el primer frame (cubo coloreado o pantalla sin cierre inmediato).

**Qué se verifica**: Ventana abierta + primer frame intentado sin segfault del proxy ni del host.

**Criterio de éxito**: vkcube permanece abierto > 2 segundos y no cierra con señal de fallo (segfault/abort).

**Nota**: El renderizado completo en la ventana del host requiere implementación de la swapchain en el daemon (Fase 2). En Fase 1 se acepta que el frame se intente y llegue al ring buffer.

---

### T1.10-e: El ICD proxy registra llamadas interceptadas

**Procedimiento**:
1. Ejecutar vkcube con `AGTL_LOG_LEVEL=DEBUG` o `TRACE` (ver TEORIA.md §6.1).
2. Revisar el log del proxy (stderr o `AGTL_LOG_FILE`).

**Qué se verifica**: El log muestra llamadas interceptadas como `vkCreateInstance`, `vkCreateDevice`, `vkQueueSubmit`, `vkCmdDraw*`.

**Criterio de éxito**: Al menos una línea de log con `vkCreateInstance` (o `vkEnumerateInstanceExtensionProperties`) interceptada por el proxy.

---

### T1.10-f: El ring buffer tiene comandos escritos por el cliente y leídos por el host

**Procedimiento**:
1. Con cliente y host ejecutando, verificar que el ring buffer (archivo mmap / memfd) contiene comandos con formato `Opcode | Tamaño | Payload` (shared/protocol/protocol.h).
2. Verificar que el host lee esos comandos (orden preservado, sin pérdida).

**Qué se verifica**: Comandos fluyen cliente → host a través del ring buffer.

**Criterio de éxito**: El host imprime por consola al menos un opcode de comando recibido (ej. `VK_CREATE_INSTANCE` o `VK_CREATE_DEVICE`).

---

## 5. Procedimiento de ejecución (paso a paso)

```bash
# 0. Desde la raíz del proyecto
cd /home/adrian/Projects/NeutronProject

# 1. Verificar prerrequisitos (el script lo hace automáticamente)
./tests/integration/test_e2e_vkcube.sh --check-only

# 2. Compilar AGTL (meson)
meson setup build
meson compile -C build

# 3. Compilar vkcube (requiere Vulkan SDK / Vulkan-Samples, fuera de este entorno)
#    cmake -S Vulkan-Samples -B build-vkcube -DBUILD_VKCUBE=ON
#    cmake --build build-vkcube --target vkcube -j$(nproc)

# 4. Ejecutar la prueba end-to-end completa
./tests/integration/test_e2e_vkcube.sh
```

El script `test_e2e_vkcube.sh` ejecuta internamente los pasos 1-6 (ver §6) y reporta PASS/FAIL por cada método T1.10-a…T1.10-f.

---

## 6. Salida esperada y criterios de éxito globales

### 6.1 Salida esperada del script (entorno completo)

```
[PASS] T1.10-a: vkcube compila correctamente
[PASS] T1.10-b: vkcube ejecuta con VK_ICD_FILENAMES → libagtl_vulkan_proxy.so
[PASS] T1.10-c: Daemon host arranca y se mantiene en ejecución
[PASS] T1.10-d: vkcube crea ventana e intenta primer frame
[PASS] T1.10-e: ICD proxy registra llamadas interceptadas
[PASS] T1.10-f: Ring buffer: comandos escritos por cliente, leídos por host

RESULTADO: TODOS LOS MÉTODOS PASARON (T1.10 completado)
```

### 6.2 Criterios de éxito de T1.10

T1.10 se considera completado solo cuando:
- [ ] T1.10-a: vkcube compila (código 0)
- [ ] T1.10-b: vkcube arranca con el ICD proxy cargado
- [ ] T1.10-c: Daemon host vivo sin crasheo
- [ ] T1.10-d: Ventana abierta + primer frame intentado sin segfault
- [ ] T1.10-e: Log del proxy muestra ≥ 1 llamada interceptada
- [ ] T1.10-f: Host recibe ≥ 1 comando del ring buffer

### 6.3 Salida esperada cuando hay bloqueo (este entorno)

```
[SKIP] T1.10-a: vkcube no compila — faltan cmake / g++ / Vulkan-Headers / GLFW / glm
[BLOCKED] T1.10-b..T1.10-f: no ejecutables sin vkcube ni Vulkan loader
```

---

## 7. Bloqueadores conocidos en este entorno

| # | Bloqueador | Impacto en T1.10 | Mitigación / documentación |
|---|------------|------------------|---------------------------|
| 1 | **Vulkan SDK no instalado** (no `libvulkan.so`, no `vulkaninfo`, no `vulkaninfo`) | Bloquea T1.10-a…T1.10-f (no se puede construir ni ejecutar vkcube) | Documentar comandos de instalación (dnf: `dnf install vulkan-devel vulkan-tools vulkan-loader cmake glfw-devel glm-devel gcc-c++`) y los comandos de compilación de vkcube (§4.a) |
| 2 | **cmake ausente** | No se puede compilar vkcube desde Vulkan-Samples | Instalar cmake o usar binario precompilado del Vulkan SDK |
| 3 | **g++ ausente** (solo gcc) | No se puede compilar C++ de vkcube ni de AGTL | Instalar `gcc-c++` |
| 4 | **ninja ausente** | Meson puede usar otro backend, pero ninja es recomendado | Instalar ninja o dejar que meson elija el backend disponible |
| 5 | **GLFW / glm ausentes** | vkcube no compila (depende de ambos) | Instalar `glfw-devel` y `glm-devel` |
| 6 | **AGTL en stubs (Fase 0)** | `libagtl_vulkan_proxy.so` solo implementa `vkEnumerateInstanceExtensionProperties`; `agtl_renderer` es stub que devuelve 0 | T1.10-e y T1.10-f se verifican parcialmente (log del proxy + intento de lectura del ring buffer); el renderizado completo requiere Fase 1 completada |

**Conclusión de este entorno**: Solo se puede verificar parcialmente T1.10-b (carga del ICD manifest, si se construye el proxy) y la estructura de la prueba. La ejecución completa end-to-end queda bloqueada hasta instalar el Vulkan SDK y completar los stubs de Fase 1.

---

## 8. Comando de instalación sugerido (dnf / Fedora-family)

```bash
sudo dnf install -y \
  cmake ninja-build \
  gcc gcc-c++ \
  vulkan-devel vulkan-loader vulkan-tools \
  GLFW-devel glm-devel
```

Luego:

```bash
git clone https://github.com/KhronosGroup/Vulkan-Samples.git
cd Vulkan-Samples
cmake -S . -B build -DBUILD_VKCUBE=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target vkcube -j$(nproc)
```

---

## 9. Referencias cruzadas

- `PLAN.md` §6 — Fase 1, paso 1.10 (T1.10) y Gate de Fase 1
- `PLAN.md` §7.2 — Métodos de prueba por componente (ICD proxy, ring buffer, serializador)
- `PLAN.md` §13.2 — Criterios de aceptación Fase 1
- `TEORIA.md` §6.1 — Niveles de logging (`AGTL_LOG_LEVEL`)
- `TEORIA.md` §6.10 — Variables de entorno de depuración
- `tests/vkcube/vkcube-requirements.md` — Requisitos de vkcube (T0.5)
- `shared/protocol/protocol.h` — Formato `CommandHeader` (Opcode | Tamaño | Payload)
- `client/icd_proxy/meson.build` — Target `agtl_vulkan_proxy`
- `host/renderer/meson.build` — Target `agtl_renderer`

---

## 10. Registro de ejecución (por completar al ejecutar)

| Fecha | Entorno | Resultado | Observaciones |
|-------|---------|-----------|---------------|
| — | — | — | Pendiente de entorno con Vulkan SDK |

---

**Fin del plan de prueba**
