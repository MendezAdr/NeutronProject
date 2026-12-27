# TEST.md — Sistema de Pruebas Automatizadas AGTL

**Proyecto**: NeutronProject / AGTL  
**Versión**: 1.0  
**Fecha**: 2026-12-27  
**Enlazado con**: `@PLAN.md`, `@AGENTS.md`, `@TEORIA.md`  
**Responsable de ejecución**: `04-test-dev.md` / `testing-specialist`  
**Verificación de resultados y gate de despliegue**: `05-deploy-dev.md`

---

## 1. Principio rector

Ningún paso de `PLAN.md` se marca como **cumplido** sin que su método de prueba haya sido **ejecutado y aprobado**. Si una prueba está bloqueada por falta de dependencias del entorno, se reporta `BLOCKED`, nunca `PASS`.

---

## 2. Pirámide de pruebas

| Nivel | Herramienta | Alcance | Comando |
|-------|-------------|---------|---------|
| **Unitarias** | Meson test + C++ assert-based self-checks | Serializador, ring buffer, tablas de handles, sync | `meson test -C build --suite unit` |
| **Integración** | Meson test + binarios C++ | Productor → ring buffer → consumidor; ICD proxy → daemon | `meson test -C build --suite integration` |
| **End-to-end** | `tests/integration/test_e2e_vkcube.sh` | vkcube → ICD proxy → ring buffer → daemon host | `meson test -C build --suite e2e` |
| **Compatibilidad** | CTS / Vulkan-Samples (futuro) | Apps/profiles Android | Fase 3+ |
| **Rendimiento** | `tests/benchmarks/` (futuro) | Overhead < 5% vs nativo | Fase 3+ |
| **Seguridad** | ASan/UBSan + fuzzing de frames (futuro) | Validación de payloads, memory safety | `07-security-dev.md` |

---

## 3. Prerrequisitos del entorno (Arch / CachyOS)

```bash
cd NeutronProject
bash .opencode/setup.sh
meson setup build && meson compile -C build
```

Paquetes obligatorios: `git gcc meson cmake vulkan-devel glslang spirv-tools ninja`.  
Opcionales: `dotnet`, `clang`, `renderdoc`, `apitrace`, `valgrind`, `ccache`, `android-ndk`.

---

## 4. Suite por fase (mapeada a `PLAN.md`)

### Fase 0 — Setup
| ID | Prueba | Criterio de aprobación |
|----|--------|------------------------|
| T0.2 | `meson setup build && meson compile -C build` | 0 errores de compilación |
| T0.3 | `g++ shared/test_vulkan_headers.cpp $(pkg-config --cflags --libs vulkan)` y test glslang | Compila, enlaza, imprime OK |
| T0.4 | `bash .opencode/setup.sh` en Arch/CachyOS | Sin errores; deps obligatorias instaladas |
| T0.5 | vkcube compila y corre con validation layers | Ventana + cubo rotando, 0 errores |
| T0.6 | `git status` | Sin artefactos de build ni ruido |

### Fase 1 — ICD Proxy Mínimo
| ID | Prueba | Criterio de aprobación |
|----|--------|------------------------|
| T1.1 | `VK_ICD_FILENAMES` → `libagtl_vulkan_proxy.so`; loader consulta `vkEnumerateInstanceExtensionProperties` | Responde `VK_SUCCESS`, símbolo exportado |
| T1.2 | App de prueba llama `vkCreateInstance` | Log `[AGTL-ICD] vkCreateInstance`, handle no nulo, `VK_SUCCESS` |
| T1.3 | App de prueba llama `vkCreateDevice` | Log `[AGTL-ICD] vkCreateDevice`, handle no nulo, `VK_SUCCESS` |
| T1.4 | `./agtl_renderer` + `kill -TERM <pid>` | Arranca, imprime startup, sale limpio con código 0 |
| T1.5 | Productor escribe 100 tramas | Orden y bytes preservados; `false` cuando lleno |
| T1.6 | Consumidor lee las 100 tramas | Orden preservado; `false` cuando vacío |
| T1.7 | `vkQueueSubmit` con `VkSubmitInfo` | Trama `0x03` presente en ring buffer + señal al consumidor |
| T1.8 | Serializar → deserializar comando conocido | Opcode, Size y payload idénticos; alineación 4 bytes |
| T1.9 | Productor/consumidor alternados con futex | Sin deadlock, sin busy-wait, salida limpia |
| T1.10 | `tests/integration/test_e2e_vkcube.sh` | vkcube corre, proxy intercepta, host recibe tramas |

### Fase 2–4 (planificadas, no ejecutables aún)
- Zero-copy `dma-buf` + `SCM_RIGHTS`: verificar que el host recibe el fd y lee los mismos bytes sin copia.
- Shader pipeline (`glslang`/`SPIRV-Tools`): compilar GLSL→SPIR-V→validar→optimizar.
- Compatibilidad CTS + juegos de referencia.
- Seguridad: fuzzing de frames malformados, ASan/UBSan, validación de tamaños antes de `memcpy`.

---

## 5. Reglas de reporte

1. Cada script de prueba imprime `PASS`, `FAIL` o `BLOCKED` por método, con motivo explícito.
2. `FAIL` detiene el gate: se abre entrada en `REFACTOR.md` y el paso NO se marca cumplido.
3. `BLOCKED` por dependencias del sistema NO cuenta como aprobado; se documenta y se re-ejecuta tras `setup.sh`.
4. `05-deploy-dev.md` verifica el resultado antes de autorizar despliegue; `PLAN.md` solo recibe la etiqueta de aprobado cuando todas las pruebas del gate están `PASS`.

---

## 6. Comando de invocación del especialista de pruebas

```
04-test-dev "Ejecuta la suite de TEST.md para la Fase 1 y reporta PASS/FAIL/BLOCKED por paso"
```
