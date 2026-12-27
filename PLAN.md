# PLAN.md — Android Graphics Translation Layer (AGTL)

**Proyecto**: NeutronProject  
**Versión**: 2.0 (Plan Maestro Consolidado — Arquitectura Fusión)  
**Fecha**: 2026-12-26  
**Estado**: Fase 1 implementada (pendiente validación con toolchain C++/Vulkan en máquina del usuario); ver §6.0  
**Autor**: Director de Proyecto (Orchestrator)  
**Ubicación**: `/home/adrian/Projects/NeutronProject/PLAN.md`  
**Enlazado con**: `@AGENTS.md` y `@TEORIA.md`  
**Diseño visual**: Graphify Knowledge Graph  
**Arquitectura base**: Fusión de `PLAN.md` v1.0 + `diseno.md` (4 capas desacopladas)

---

## Tabla de Contenidos

1. [Resumen Ejecutivo](#1-resumen-ejecutivo)
2. [Objetivo y Alcance](#2-objetivo-y-alcance)
3. [Stack Tecnológico y Decisiones de Diseño](#3-stack-tecnologico-y-decisiones-de-diseno)
4. [Arquitectura del Sistema (4 Capas Fusión)](#4-arquitectura-del-sistema-4-capas-fusion)
5. [Especificación de Requisitos](#5-especificacion-de-requisitos)
6. [Plan de Implementación por Fases (Pasos Pequeños)](#6-plan-de-implementacion-por-fases-pasos-pequenos)
7. [Métodos de Prueba e Integración por Paso](#7-metodos-de-prueba-e-integracion-por-paso)
8. [Skills Recomendadas y su Uso](#8-skills-recomendadas-y-su-uso)
9. [Asignaciones de Agentes (agentic-orchestrator)](#9-asignaciones-de-agentes-agentic-orchestrator)
10. [Diseño Visual Graphify](#10-diseno-visual-graphify)
11. [Referencias para Agentes (Context Management)](#11-referencias-para-agentes-context-management)
12. [Enlaces y Referencias Cruzadas](#12-enlaces-y-referencias-cruzadas)
13. [Criterios de Aceptación y Salida](#13-criterios-de-aceptacion-y-salida)
14. [Riesgos y Mitigación](#14-riesgos-y-mitigacion)
15. [Próximos Pasos](#15-proximos-pasos)

---

## 1. Resumen Ejecutivo

**AGTL (Android Graphics Translation Layer)** es una capa de traducción nativa en espacio de usuario que convierte llamadas gráficas de Android (OpenGL ES / Vulkan) a APIs gráficas nativas de PC (Vulkan), permitiendo ejecutar aplicaciones y videojuegos nativos de Android en PC x86-64 **sin emulación de GPU**, siguiendo el modelo de traducción de **Wine/Proton/DXVK**.

### 1.1 Qué NO es AGTL

- **No es un emulador de GPU**: No usa software rasterizer (SwiftShader) como path principal
- **No es un emulador de sistema**: No emula Android completo, solo traduce llamadas gráficas
- **No requiere modificar las apps Android**: Trabaja a nivel de API/intercepción (VK_ICD_FILENAMES)

### 1.2 Qué SÍ es AGTL

- Un **traductor de llamadas gráficas** de Android → PC (estilo DXVK/VKD3D/ANGLE)
- Una **capa de intercepción ICD** que captura llamadas Vulkan vía `VK_ICD_FILENAMES`
- Una **capa de serialización IPC** con ring buffer en `mmap` (ruta rápida)
- Una **capa de memoria zero-copy** con `dma-buf` + `VK_KHR_external_memory_fd`
- Un **daemon renderer host** que ejecuta llamadas reales contra el driver Vulkan del PC
- Una **interfaz ABI estable** para integración futura con FEXCore/Box64 (ARM→x86-64)

---

## 2. Objetivo y Alcance

### 2.1 Objetivo Principal

Crear una herramienta capaz de:

- Interceptar llamadas gráficas Vulkan generadas desde un entorno controlado de Android (API 24-34+)
- Traducir **directamente** (no emular) llamadas Vulkan 1.0-1.3 (perfil Android) a Vulkan 1.3+ en PC x86-64
- Eliminar la sobrecarga de emulación de GPU mediante zero-copy y ring buffer en memoria compartida
- Ser integrable con capas de traducción ARM→x86-64 (FEXCore, Box64) en fases posteriores
- Ejecutar juegos pesados (CoD Mobile, Genshin Impact, Arknights Endfield, etc.) a rendimiento nativo de PC

### 2.2 Alcance No Funcional

| Requisito | Especificación |
|-----------|----------------|
| **Rendimiento** | < 5% overhead vs nativo en PC para llamadas gráficas |
| **Compatibilidad** | Vulkan 1.0-1.3 (perfil Android); OpenGL ES 2.0-3.2 (como capa superior futura) |
| **Plataforma objetivo** | Linux (primario, Wayland/X11) |
| **Arquitectura host** | x86-64 (primario, i5-6500 + Intel HD 530 / Mesa anv) |
| **Integración** | Compatible con FEXCore, Box64, Waydroid, Wine/Proton ecosystem |
| **Licencia** | MIT / Apache 2.0 (compatible con integración comercial) |
| **Lenguaje principal** | **C++** (core de traducción) + **C#** (.NET 10+, opcional, solo para herramientas de usuario) |

---

## 3. Stack Tecnológico y Decisiones de Diseño

### 3.1 Lenguajes y Runtimes

| Componente | Lenguaje | Quién lo escribe | Razón |
|------------|----------|------------------|-------|
| ICD Proxy (`libagtl_vulkan_proxy.so`) | C++ | `lowlevel-specialist` | Intercepción nativa vía `VK_ICD_FILENAMES` |
| Ring Buffer + Serialización IPC | C++ | `backend-specialist` + `lowlevel-specialist` | `memfd_create`, `mmap`, futex, eventfd, zero overhead |
| Zero-Copy Memory (`dma-buf`) | C++ | `backend-specialist` | `VK_KHR_external_memory_fd`, `SCM_RIGHTS` |
| Daemon Renderer Host | C++ | `backend-specialist` | Ejecuta llamadas Vulkan reales contra driver host |
| Shader Pipeline (`glslang`, `SPIRV-Tools`) | C++ | `ai-specialist` + `backend-specialist` | Librerías nativas C++ |
| CPU Bridge / Thunks (FEXCore/Box64 ABI) | C++ | `lowlevel-specialist` | Convenciones de llamada ARM↔x86-64 |
| Config UI, Profiler UI, Compat DB UI | C# (opcional) | Usuario / `frontend-specialist` | Productividad en herramientas no críticas |
| Tools (tracer offline, installer, updater) | C# (opcional) | Usuario / `frontend-specialist` | No están en el path crítico de renderizado |

**Runtime del core**: C++ compilado nativamente (GCC/Clang + Meson/CMake)  
**Runtime de herramientas**: .NET 10+ (si se decide construir UI en C#)  
**Interop C++ ↔ C#**: Solo si se construyen herramientas en C# que consuman librerías compartidas del core.

### 3.2 Perfil del desarrollador principal y estrategia de acompañamiento

**Perfil actual**: Desarrollo web y backend con C# / Entity Framework. Conocimiento muy básico de C++ (sabe qué es un puntero, pero no cómo usarlo en la práctica). Sin experiencia en bajo nivel, gráficos, ni interop nativo.

**Estrategia del proyecto**:

| Principio | Aplicación práctica |
|-----------|---------------------|
| **Tú defines el qué, los especialistas escriben el cómo** | Tú escribes requisitos, diseños, casos de prueba y criterios de aceptación. Los especialistas escriben el C++ del core. |
| **No se espera que escribas C++ del core** | No se te asignarán tareas de `libagtl_vulkan_proxy.so`, ring buffer, thunks, o traducción de shaders en C++. Tu contribución directa sería en C# para herramientas (opcional) o en revisión y prueba. |
| **Aprender progresivamente, no de golpe** | Si quieres entender el C++ del core, se irán entregando documentos explicativos paso a paso (diseñados para alguien que viene de C#/web). No hay presión de dominarlo antes de empezar. |
| **Revisión y aprobación por pasos** | Ningún código C++ del core se integra sin que tú lo revises (con apoyo de los especialistas que lo expliquen en lenguaje llano). |

### 3.3 ADRs (Architecture Decision Records)

| ADR | Decisión | Razón |
|-----|----------|-------|
| **ADR-001** | Vulkan como API primaria de host | Control explícito, estándar de facto (DXVK, VKD3D, ANGLE, virglrenderer/Venus) |
| **ADR-002** | Arquitectura cliente-servidor (ICD proxy + daemon host) | Permite separación cliente/host, esencial para integración futura con Waydroid |
| **ADR-003** | Ring buffer en `mmap` + `futex`/`eventfd` para IPC | Ruta rápida, evita sockets para flujos de comandos, menor latencia |
| **ADR-004** | Zero-copy con `dma-buf` + `VK_KHR_external_memory_fd` | Evita copias de texturas/buffers entre procesos; crítico en i5-6500 con gráficos integrados |
| **ADR-005** | C++ para el core; C# opcional solo para herramientas | Rendimiento y control de memoria en el path crítico; productividad en UI |
| **ADR-006** | No emulación GPU (prohibido SwiftShader en prod) | Objetivo es rendimiento nativo, no compatibilidad a costa de perf |
| **ADR-007** | ABI estable v1.0 para FEXCore/Box64 desde Fase 1 | Evita refactors costosos, contrato estable para integración futura |

### 3.4 APIs Gráficas

| API | Rol | Versión |
|-----|-----|---------|
| Vulkan 1.3+ | **Primaria** | Host graphics API principal |
| Vulkan 1.0-1.3 | Entrada | Android API a traducir |
| OpenGL ES 2.0-3.2 | Entrada (futuro) | Como capa superior sobre Vulkan |
| OpenGL 4.6+ | Fallback | Cuando Vulkan no disponible o debug |
| DirectX 12 | Secundario (Win only) | Opcional, futuro |

---

## 4. Arquitectura del Sistema (4 Capas Fusión)

La arquitectura fusionada combina el plan original con la propuesta de `diseno.md`: una separación cliente-servidor con IPC de alta velocidad y zero-copy.

```
┌─────────────────────────────────────────────────────────────────────────────┐
│ CAPA 0: APLICACIÓN ANDROID (Cliente)                                        │
│  (OpenGL ES 2.0-3.2, Vulkan 1.0-1.3, EGL, JNI, AHardwareBuffer)           │
└─────────────────────────────────────────────────────────────────────────────┘
                              │
                              ▼  (VK_ICD_FILENAMES)
┌─────────────────────────────────────────────────────────────────────────────┐
│ CAPA 1: FRONTEND / INTERCEPTACIÓN (Guest ICD)                               │
│  libagtl_vulkan_proxy.so                                                    │
│  - Intercepta vkCreateInstance, vkCreateDevice, vkQueueSubmit, vkCmd*      │
│  - Serializa comandos al ring buffer                                        │
│  - Carga vía VK_ICD_FILENAMES (no LD_PRELOAD)                               │
└─────────────────────────────────────────────────────────────────────────────┘
                              │
                              ▼  (memfd_create + mmap + futex/eventfd)
┌─────────────────────────────────────────────────────────────────────────────┐
│ CAPA 2: SERIALIZACIÓN Y TRANSPORTE IPC (Ruta Rápida)                        │
│  Ring buffer en memoria compartida                                          │
│  - Formato binario plano: Opcode | Tamaño | Payload                         │
│  - Flattening de cadenas pNext de Vulkan                                    │
│  - Sincronización atómica sin bloqueos                                      │
└─────────────────────────────────────────────────────────────────────────────┘
                              │
                              ▼  (dma-buf + SCM_RIGHTS vía socket UNIX)
┌─────────────────────────────────────────────────────────────────────────────┐
│ CAPA 3: GESTIÓN DE MEMORIA COMPARTIDA (Zero-Copy)                           │
│  - VK_KHR_external_memory_fd                                                │
│  - dma-buf exportado desde host, importado en cliente                       │
│  - VK_KHR_timeline_semaphore para sync cliente↔servidor                     │
└─────────────────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│ CAPA 4: BACKEND / RENDERER HOST (Daemon nativo x86-64)                      │
│  - Consume el ring buffer                                                   │
│  - Traduce perfiles/extensiones móviles si es necesario                     │
│  - Ejecuta llamadas reales contra el driver Vulkan del host (Mesa anv)     │
│  - Presenta directo en Wayland/X11                                          │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 4.1 Componentes Principales por Capa

#### Capa 1: Frontend / Interceptación (Guest ICD)
- `libagtl_vulkan_proxy.so` — Biblioteca compartida cargada vía `VK_ICD_FILENAMES`
- Intercepta `vkCreateInstance`, `vkCreateDevice`, `vkQueueSubmit`, `vkCmdDraw*`, `vkCmdDispatch`, etc.
- Traduce handles de cliente a identificadores del ring buffer

#### Capa 2: Serialización y Transporte IPC
- `memfd_create` + `mmap` para ring buffer compartido
- `futex` / `eventfd` para sincronización entre productor (cliente) y consumidor (servidor)
- Serializador binario plano generado desde `vk.xml`
- Flattening de estructuras `pNext` de Vulkan

#### Capa 3: Gestión de Memoria Compartida (Zero-Copy)
- `VK_KHR_external_memory_fd` para exportar/importar memoria
- `dma-buf` vía `SCM_RIGHTS` sobre socket UNIX para compartir file descriptors
- `VK_KHR_timeline_semaphore` para sincronización sin bloqueos cliente-servidor

#### Capa 4: Backend / Renderer Host
- Proceso nativo x86-64 (daemon)
- Consume el ring buffer y traduce a llamadas Vulkan del host
- Driver Vulkan host: Mesa `anv` (Intel HD 530 en i5-6500)
- Presentación directa en Wayland/X11

### 4.2 Estructura de Directorios

```
AGTL/
├── client/                          # Código del cliente (se carga en app Android)
│   ├── icd_proxy/                   # libagtl_vulkan_proxy.so (C++)
│   ├── ring_buffer/                 # Ring buffer en mmap (C++)
│   └── serializer/                  # Serializador binario desde vk.xml (C++)
├── host/                            # Código del daemon host (PC)
│   ├── renderer/                    # Daemon renderer Vulkan (C++)
│   ├── memory/                      # dma-buf + external memory fd (C++)
│   └── sync/                        # Timeline semaphores (C++)
├── shared/                          # Código compartido cliente-host
│   ├── protocol/                    # Definición del protocolo binario
│   └── types/                       # Tipos comunes (handles, opcodes)
├── tools/                           # Herramientas de usuario (C# opcional)
│   ├── config-ui/                   # Configuración de AGTL
│   ├── profiler/                    # Métricas de rendimiento
│   └── tracer/                      # API tracer (tipo apitrace)
├── tests/                           # Pruebas
│   ├── unit/                        # Tests unitarios C++
│   ├── integration/                 # Tests cliente-host
│   ├── cts/                         # Khronos Conformance Test Suite
│   └── vkcube/                      # App de prueba vkcube
├── references/                      # Documentos de planificación
│   ├── PLAN.md (este documento)
│   ├── TEORIA.md
│   ├── requirements-spec.md
│   ├── architecture.md
│   ├── implementation-plan.md
│   ├── agent-assignments.md
│   └── specialist-outputs/          # Outputs por especialista
└── build/                           # Artefactos de compilación (meson/cmake)
```

---

## 5. Especificación de Requisitos

### 5.1 Requisitos Funcionales

| ID | Requisito | Prioridad | Descripción |
|----|-----------|-----------|-------------|
| **FR-001** | ICD Proxy Vulkan | Crítica | `libagtl_vulkan_proxy.so` cargado vía `VK_ICD_FILENAMES` |
| **FR-002** | Interceptación vkCreateInstance | Crítica | Captura creación de instancia Vulkan del cliente |
| **FR-003** | Interceptación vkCreateDevice | Crítica | Captura creación de dispositivo lógico |
| **FR-004** | Interceptación vkQueueSubmit | Crítica | Captura envío de comandos a cola |
| **FR-005** | Ring buffer IPC | Crítica | `memfd_create` + `mmap` para comandos cliente→host |
| **FR-006** | Serializador binario | Crítica | Formato `Opcode | Tamaño | Payload` desde `vk.xml` |
| **FR-007** | Sincronización IPC | Crítica | `futex` / `eventfd` para productor-consumidor |
| **FR-008** | Zero-copy memoria | Crítica | `dma-buf` + `VK_KHR_external_memory_fd` |
| **FR-009** | Timeline semaphores | Crítica | `VK_KHR_timeline_semaphore` cliente↔servidor |
| **FR-010** | Daemon renderer host | Crítica | Proceso x86-64 que ejecuta Vulkan real contra driver host |
| **FR-011** | Presentación Wayland/X11 | Alta | Swapchain presentada en el host |
| **FR-012** | Generación código desde vk.xml | Media | Serializador autogenerado |
| **FR-013** | vkcube como app de prueba | Alta | Validación funcional mínima |
| **FR-020** | ABI estable FEXCore/Box64 | Crítica | Contrato v1.0 para integración futura ARM→x86-64 |
| **FR-030** | API Tracer | Alta | Registra llamadas GLES/Vulkan con parámetros |
| **FR-032** | Performance Profiler | Alta | Métricas CPU/GPU, frame time, draw calls |

### 5.2 Requisitos No Funcionales

| Métrica | Objetivo | Método de medición |
|---------|----------|-------------------|
| Overhead draw call | < 200ns/call | Microbenchmarks vs nativo |
| Latencia IPC (ring buffer) | < 50µs por comando | Medición cliente→host |
| Frame time variance | < 2ms p99 | Juegos reales 60/120 FPS |
| VRAM usage | ≤ 1.2x nativo | `vkGetPhysicalDeviceMemoryProperties` |
| Shader compile latency | < 10ms/pipeline | Pipeline cache hit rate > 90% |
| Cold start | < 3s to first frame | App launch to first frame presentado |

| Categoría | Cobertura objetivo |
|-----------|-------------------|
| Vulkan 1.0 core | 100% |
| Vulkan 1.1 core | 100% + Android extensions |
| Vulkan 1.2 core | 95% (timeline semaphores, 8-bit storage) |
| Vulkan 1.3 core | 90% (dynamic rendering, synchronization2) |
| OpenGL ES 2.0 | 100% (como capa superior futura) |
| OpenGL ES 3.0 | 100% (como capa superior futura) |

---

## 6. Plan de Implementación por Fases (Pasos Pequeños)

Cada paso está diseñado para completarse en **medio día a un día máximo**, para que nunca quede duda de "por dónde íbamos" si se pausan varios días.

### 6.0 Seguimiento de Ejecución (actualizado 2026-12-27)

**Regla**: un paso se marca **CUMPLIDO** solo cuando su método de prueba se ejecutó y aprobó según `TEST.md`. `IMPLEMENTADO · pendiente validación` significa que el código/documento existe y pasó revisión estática, pero el entorno actual carece de toolchain C++ y Vulkan (`g++`, `vulkan-devel`, `glslang`) para ejecutar la prueba real.

| Paso | Estado | Evidencia / bloqueo |
|------|--------|---------------------|
| T0.1 | **CUMPLIDO** | Estructura verificada con `ls`, commits `8f73429`/`c4252e1` |
| T0.2 | IMPLEMENTADO · pendiente validación | `meson.build` + 10 subdirs; build verificado por crossplatform con toolchain local temporal; requiere `meson compile` en máquina del usuario |
| T0.3 | IMPLEMENTADO · pendiente validación | `shared/test_vulkan_headers.cpp`, `client/icd_proxy/test_glslang.cpp`; sin `g++`/Vulkan headers en este entorno |
| T0.4 | IMPLEMENTADO · pendiente validación | `.opencode/setup.sh` rama pacman verificada estáticamente; no ejecutable sin `pacman` aquí |
| T0.5 | IMPLEMENTADO · pendiente validación | `tests/vkcube/vkcube-requirements.md`; vkcube no compilable aquí |
| T0.6 | **CUMPLIDO** | `.gitignore` verificado con `git status` |
| T0.7 | **CUMPLIDO** | `shared/protocol/v1.0.md` aprobado por orchestrator |
| T1.1 | IMPLEMENTADO · pendiente validación | `client/icd_proxy/icd_proxy.cpp` exporta `vkGetInstanceProcAddr` + `vkEnumerateInstanceExtensionProperties` |
| T1.2 | IMPLEMENTADO · pendiente validación | `wrapper_CreateInstance` + tabla de handles + log `[AGTL-ICD]` |
| T1.3 | IMPLEMENTADO · pendiente validación | `wrapper_CreateDevice` + tabla de handles + log `[AGTL-ICD]` |
| T1.4 | IMPLEMENTADO · pendiente validación | `host/renderer/renderer.cpp` con bucle futex y SIGTERM limpio |
| T1.5 | IMPLEMENTADO · pendiente validación | `client/ring_buffer/ring_buffer.cpp` (`memfd_create` + `mmap`), validación de trama completa sin doble cabecera |
| T1.6 | IMPLEMENTADO · pendiente validación | `agtl_ring_read` + `agtl_ring_connect` vía `/proc/<pid>/fd/<fd>`; arnés C11 kernel-level pasó 200 tramas entre procesos |
| T1.7 | IMPLEMENTADO · pendiente validación | `wrapper_QueueSubmit` → `0x03` → `agtl_ring_write` → `agtl_ring_signal_consumer`; `vkCreateInstance` inicializa/publica el ring |
| T1.8 | IMPLEMENTADO · pendiente validación | `shared/protocol/protocol.h/.cpp` (`serialize_submit_info`, `deserialize_command`, alineación 4 B) |
| T1.9 | IMPLEMENTADO · pendiente validación | `host/sync/sync.cpp` futex `WAIT/WAKE_PRIVATE` con timeout acotado; sin busy-wait ni deadlock en SIGTERM |
| T1.10 | IMPLEMENTADO · pendiente validación | `tests/integration/test_e2e_vkcube.sh` + target Meson + plan; ejecución `BLOCKED` sin Vulkan SDK |

**Gate de validación Fase 1 (en máquina Arch/CachyOS)**:

```bash
cd NeutronProject
bash .opencode/setup.sh
meson setup build --wipe && meson compile -C build
meson test -C build
tests/integration/test_e2e_vkcube.sh
```

Solo tras `PASS` en todos los métodos de `TEST.md` para T1.1–T1.10 se marca **APROBADO PARA DESPLIEGUE** en este plan.

### Fase 0 — Preparación y Entorno (5 días)

| Paso | ID | Descripción | Entregable | Duración | Método de prueba |
|------|----|-------------|------------|----------|------------------|
| 0.1 | T0.1 | Estructura de directorios del proyecto (client/, host/, shared/, tools/, tests/, references/) | Árbol de directorios creado | 0.5 día | `ls` verifica existencia de todos los directorios |
| 0.2 | T0.2 | Configurar build system: meson.build para C++ (client + host + shared) | `meson setup build` funciona | 1 día | `meson compile` compila sin errores (incluso código vacío) |
| 0.3 | T0.3 | Configurar headers de Vulkan SDK y glslang en el proyecto | Headers encontrados por meson | 0.5 día | `#include <vulkan/vulkan.h>` compila en un archivo de prueba |
| 0.4 | T0.4 | Script de setup para nuevas máquinas (opencode/setup.sh) actualizado | Script ejecuta sin errores en Arch | 0.5 día | Ejecutar `bash .opencode/setup.sh` en entorno limpio |
| 0.5 | T0.5 | Crear archivo de requisitos mínimos para vkcube | Documento con comandos de compilación | 0.5 día | vkcube compila y ejecuta en el host |
| 0.6 | T0.6 | Configurar .gitignore para build/ y artefactos | Archivos de build ignorados | 0.5 día | `git status` no muestra archivos de build |
| 0.7 | T0.7 | Definir versión del protocolo binario (v1.0) | `protocol/v1.0.md` documentado | 0.5 día | Documento leído y aprobado por el orchestrator |

**Gate Fase 0**: Estructura de proyecto lista, meson compila, headers de Vulkan disponibles, vkcube ejecuta.

---

### Fase 1 — ICD Proxy Mínimo y Prueba Local x86-64 (8 días)

**Objetivo**: Interceptar llamadas Vulkan básicas de una app local (vkcube) y enviarlas al daemon host mediante ring buffer.

| Paso | ID | Descripción | Entregable | Duración | Método de prueba |
|------|----|-------------|------------|----------|------------------|
| 1.1 | T1.1 | Crear esqueleto de `libagtl_vulkan_proxy.so` | Lib compila y se carga | 0.5 día | `VK_ICD_FILENAMES` apunta al .so; `vkEnumerateInstanceExtensionProperties` responde |
| 1.2 | T1.2 | Implementar interceptación de `vkCreateInstance` | Función wrapper captura creación de instancia | 1 día | App de prueba llama vkCreateInstance; log muestra la llamada interceptada |
| 1.3 | T1.3 | Implementar interceptación de `vkCreateDevice` | Función wrapper captura creación de dispositivo | 1 día | App de prueba llama vkCreateDevice; log muestra la llamada interceptada |
| 1.4 | T1.4 | Crear esqueleto del daemon renderer host | Proceso host compila y arranca | 1 día | Ejecutar daemon; no crashea al iniciar |
| 1.5 | T1.5 | Implementar ring buffer básico en `mmap` (productor) | Cliente escribe al ring buffer | 1 día | Cliente escribe 100 comandos ficticios; host los lee correctamente |
| 1.6 | T1.6 | Implementar ring buffer básico en `mmap` (consumidor) | Host lee del ring buffer | 1 día | Host lee comandos escritos por cliente; orden preservado |
| 1.7 | T1.7 | Conectar vkQueueSubmit al ring buffer | Comandos de dibujado se serializan al buffer | 1.5 días | vkcube envía comandos; host los recibe y los imprime por consola |
| 1.8 | T1.8 | Implementar serializador binario plano mínimo (Opcode | Tamaño | Payload) | Comandos serializados deserializables | 1 día | Comando conocido se serializa y deserializa sin pérdida de datos |
| 1.9 | T1.9 | Implementar futex/eventfd para sincronización productor-consumidor | Cliente y host se sincronizan sin bloqueos | 1 día | Cliente y host procesan comandos alternados sin deadlock |
| 1.10 | T1.10 | Prueba end-to-end: vkcube → ICD proxy → ring buffer → daemon host | Frame renderizado en host | 2 días | vkcube ejecuta; ventana del host muestra triángulo renderizado |

**Gate Fase 1**: vkcube ejecuta completamente; frame renderizado en ventana del host; overhead < 10% vs vkcube nativo.

---

### Fase 2 — Zero-Copy, dma-buf y Presentación (8 días)

**Objetivo**: Compartir memoria física entre cliente y host sin copias; presentar frames en Wayland/X11.

| Paso | ID | Descripción | Entregable | Duración | Método de prueba |
|------|----|-------------|------------|----------|------------------|
| 2.1 | T2.1 | Implementar `VK_KHR_external_memory_fd` en el daemon host | Host exporta memoria como fd | 1 día | Host crea VkDeviceMemory y exporta fd válido |
| 2.2 | T2.2 | Implementar importación de `dma-buf` en el cliente | Cliente importa fd como memoria Vulkan | 1 día | Cliente importa fd exportado por host; puede usarlo como VkImage |
| 2.3 | T2.3 | Implementar `SCM_RIGHTS` sobre socket UNIX para pasar fds | File descriptors pasados entre procesos | 1 día | Socket UNIX transfiere fd de memoria; host y cliente acceden a la misma memoria física |
| 2.4 | T2.4 | Implementar `VK_KHR_timeline_semaphore` cliente↔servidor | Sincronización sin bloqueos | 1.5 días | Cliente señala semáforo; host espera y procede; sin deadlock |
| 2.5 | T2.5 | Implementar VkSwapchainKHR en el daemon host | Swapchain creada en el host | 1 día | Host crea swapchain contra Wayland/X11 |
| 2.6 | T2.6 | Implementar presentación de frame en el host | Frame presentado en pantalla | 1 día | vkcube muestra frame en ventana del host |
| 2.7 | T2.7 | Implementar ciclo de vida de superficie (recrear swapchain) | Swapchain se recrea sin perder estado | 1 día | Redimensionar ventana; swapchain se recrea; rendering continúa |
| 2.8 | T2.8 | Prueba de zero-copy: medir ancho de banda memoria compartida | Informe de rendimiento memoria | 1 día | Medición muestra cero copias de texturas entre procesos |
| 2.9 | T2.9 | Prueba de sincronización: detectar race conditions | Informe de sincronización | 0.5 día | Validation layers de Vulkan no reportan errores |
| 2.10 | T2.10 | Integración completa: vkcube con zero-copy y presentación | Flujo completo funcional | 2 días | vkcube renderiza con zero-copy; 60 FPS estables |

**Gate Fase 2**: vkcube ejecuta con zero-copy; presentación en pantalla; CTS Vulkan 1.0 > 80% pass.

---

### Fase 3 — Compatibilidad Media y Juegos Reales (10 días)

**Objetivo**: Soportar extensiones Android, más juegos, optimizar rendimiento.

| Paso | ID | Descripción | Entregable | Duración | Método de prueba |
|------|----|-------------|------------|----------|------------------|
| 3.1 | T3.1 | Implementar fixup `VK_ANDROID_external_memory_android_hardware_buffer` | Extensión Android mapeada a host | 1 día | App con AHardwareBuffer renderiza correctamente |
| 3.2 | T3.2 | Implementar fixup `VK_ANDROID_native_buffer` | Buffer nativo Android mapeado a swapchain | 1 día | App con native buffer presenta frames |
| 3.3 | T3.3 | Base de datos de extensiones propietarias (VK_QCOM_*, VK_ARM_*) | `extensions-db.json` documentado | 0.5 día | Documento lista extensiones conocidas y workarounds |
| 3.4 | T3.4 | Implementar fallback para extensiones no soportadas | Fallback graceful sin crashear | 1 día | App con extensión no soportada continúa ejecutando (con degradación) |
| 3.5 | T3.5 | Implementar shader cache persistente en disco | Caché de pipelines serializados | 1 día | Segundo lanzamiento de vkcube usa caché; tiempo de inicio reducido |
| 3.6 | T3.6 | Prueba con juego comercial ligero (ej. juego 2D simple) | Juego ejecuta | 2 días | Juego inicia; rendering sin artefactos graves; ≥ 30 FPS |
| 3.7 | T3.7 | Prueba con juego comercial medio (ej. Genshin Impact ligero) | Juego ejecuta | 2 días | Juego inicia; rendering funcional; ≥ 20 FPS |
| 3.8 | T3.8 | Optimización: batching de llamadas similares | Reducción de overhead CPU | 1 día | Overhead draw call < 200ns |
| 3.9 | T3.9 | Prueba CTS Vulkan 1.1 completo | Informe CTS | 1 día | CTS Vulkan 1.1 > 90% pass |
| 3.10 | T3.10 | Documentar workarounds por GPU/driver | `driver-workarounds.md` | 0.5 día | Documento cubre Intel anv, NVIDIA, AMD |

**Gate Fase 3**: 3+ juegos comerciales funcionando; CTS Vulkan 1.1 > 90%; overhead < 5%.

---

### Fase 4 — Production Ready e Integración FEXCore/Waydroid (10 días)

**Objetivo**: Vulkan 1.2/1.3, integración con Waydroid, ABI thunking, distribución.

| Paso | ID | Descripción | Entregable | Duración | Método de prueba |
|------|----|-------------|------------|----------|------------------|
| 4.1 | T4.1 | Implementar Vulkan 1.2 features (8-bit storage, descriptor indexing) | Features funcionan en host | 1 día | App usa 8-bit storage; rendering correcto |
| 4.2 | T4.2 | Implementar Vulkan 1.3 features (dynamic rendering, sync2) | Features funcionan en host | 1 día | App usa dynamic rendering; rendering correcto |
| 4.3 | T4.3 | Definir ABI estable v1.0 para FEXCore/Box64 | `abi-spec.md` documentado | 0.5 día | Documento revisado y aprobado |
| 4.4 | T4.4 | Implementar tabla de thunks para ABI ARM64→x86-64 | Thunk table compila | 1 día | Thunk table expone funciones gráficas |
| 4.5 | T4.5 | Prueba de integración con Box64 (hello world ARM64) | App ARM64 ejecuta en host | 2 días | Binario ARM64 de hello world ejecuta y llama a AGTL |
| 4.6 | T4.6 | Prueba de integración con FEXCore (juego ARM64 simple) | Juego ARM64 ejecuta | 2 días | Juego ARM64 inicia; gráficos renderizan |
| 4.7 | T4.7 | Integración con Waydroid (HAL Gralloc) | Waydroid detecta AGTL | 2 días | App Android en Waydroid renderiza a través de AGTL |
| 4.8 | T4.8 | Device spoofing: reportar perfil móvil moderno | Host reporta perfil móvil | 0.5 día | `vkGetPhysicalDeviceProperties` devuelve perfil móvil |
| 4.9 | T4.9 | CTS completo Vulkan 1.2 + 1.3 | Informe CTS completo | 1 día | CTS > 95% pass |
| 4.10 | T4.10 | Security audit: memory safety, sandboxing | Informe de seguridad | 1 día | No hay vulnerabilidades críticas |
| 4.11 | T4.11 | Beta testing con comunidad | Informe de bugs y fixes | 2 días | 50+ juegos probados; bugs documentados |

**Gate Fase 4**: Production ready; CTS completo > 95%; 50+ juegos en compat DB; seguridad auditada.

---

## 7. Métodos de Prueba e Integración por Paso

### 7.1 Niveles de Prueba

| Nivel | Qué se prueba | Herramientas | Cuándo |
|-------|--------------|--------------|--------|
| **Unitario** | Funciones individuales (serializador, ring buffer, mapeo de formatos) | C++ test framework (Catch2/Google Test) | Cada paso de implementación |
| **Integración** | Cliente ↔ Host (ICD proxy → ring buffer → daemon) | vkcube, scripts de prueba | Después de cada fase |
| **Sistema** | App completa (vkcube, juegos) end-to-end | RenderDoc, apitrace | Fin de cada fase |
| **CTS** | Conformidad con especificación Vulkan/OpenGL ES | Khronos CTS | Fin de Fase 2, 3, 4 |
| **Rendimiento** | Overhead, FPS, latencia IPC | BenchmarkDotNet, perf, vulkaninfo | Fin de cada fase |
| **Seguridad** | Memory safety, sandboxing | Valgrind, AddressSanitizer, validation layers | Fase 4 |

### 7.2 Métodos Específicos por Componente

| Componente | Método de prueba | Criterio de éxito |
|------------|------------------|-------------------|
| **ICD Proxy** | Llamar `vkCreateInstance` desde app de prueba; verificar que el wrapper recibe la llamada | Log muestra la interceptación; no hay crasheo |
| **Ring Buffer** | Escribir N comandos desde cliente; leer desde host; verificar orden y contenido | Todos los comandos leídos en orden correcto; sin pérdida |
| **Serializador** | Serializar un comando conocido; deserializar; comparar campos | Todos los campos coinciden con el original |
| **Zero-Copy / dma-buf** | Crear VkImage en host; exportar fd; importar en cliente; escribir desde cliente; leer desde host | Datos escritos en cliente son legibles en host sin copia intermedia |
| **Timeline Semaphore** | Cliente señala semáforo con valor N; host espera valor N; host procede | Host prosigue solo después de que cliente señale; sin deadlock |
| **Presentación** | Renderizar frame en host; verificar que aparece en pantalla | Ventana muestra el frame renderizado; sin tearing |
| **Shader Pipeline** | Compilar shader ESSL simple a SPIR-V; crear VkPipeline; dibujar triángulo | Triángulo se renderiza con color correcto |
| **CTS Vulkan** | Ejecutar suite de conformidad | > 90% de pruebas pasan (según fase) |

### 7.3 Checklist de Integración (Fin de cada fase)

- [ ] Todos los pasos de la fase completados
- [ ] Tests unitarios pasan (100%)
- [ ] Tests de integración pasan (100%)
- [ ] CTS correspondiente supera el umbral de la fase
- [ ] Rendimiento dentro del objetivo (< 5% overhead en Fase 3+)
- [ ] Documentación actualizada
- [ ] Graphify actualizado (`graphify update .`)
- [ ] Revisión de código aprobada por el orchestrator

---

## 8. Skills Recomendadas y su Uso

### 8.1 Skill Principal: agentic-orchestrator

**Propósito**: Orquestar la decomposición de tareas complejas en especialistas, con pipeline Analizar → Planificar → Ejecutar → Integrar.

**Uso en este proyecto**:
- `skill({ name: "agentic-orchestrator" })` — Cargar al inicio
- Genera `requirements-spec.md`, `architecture.md`, `implementation-plan.md`, `agent-assignments.md`
- Despacha especialistas en paralelo por fase
- Gestiona estado en `references/`

### 8.2 Skills Complementarias

| Skill | Propósito | Cuándo usar |
|-------|-----------|-------------|
| **context7:context7-mcp** | Documentación actualizada de librerías/frameworks | **SIEMPRE** antes de escribir código que use una librería. IDs: `/khronosgroup/vulkan-docs`, `/google/angle`, `/valvesoftware/dxvk`, `/git_gitlab_winehq_org/wine_wine`, `/git_gitlab_freedesktop_org/mesa_mesa`, `/xuehuihui/virglrenderer` |
| **graphify** | Knowledge graph del codebase, queries de relaciones | Antes de cualquier grep/search/read para preguntas de codebase. `graphify query`, `graphify path`, `graphify explain`, `graphify section`, `graphify update .` |
| **21st:21st** | Encontrar componentes UI (React/shadcn) | Para construir la Config UI y herramientas de escritorio |
| **21st:21st-ai** | Generar UI con IA desde prompts | Para sketchear Config UI, profiler, compat DB UI |
| **ponytail** | Cambio mínimo que resuelve el problema | Para refactors y simplificaciones durante implementación |
| **code-review** | Revisión de cambios (bugs, seguridad, edge cases) | Antes de mergear código de especialistas |

### 8.3 Flujo de Uso de Skills

```
1. skill({ name: "agentic-orchestrator" })  → Cargar orquestador
2. context7 resolve-library-id + query-docs → Docs de Vulkan, OpenGL ES, ANGLE, DXVK, Wine, Mesa, VirGL
3. graphify query / path / explain          → Contexto del codebase existente
4. subagent (especialista)                  → Ejecutar tarea asignada
5. graphify update .                        → Mantener graph actualizado tras cambios
6. code-review                              → Revisar PRs antes de merge
```

---

## 9. Asignaciones de Agentes (agentic-orchestrator)

### 9.1 Especialistas y Scopes (arquitectura fusión)

| Especialista | Scope Principal | Fases |
|--------------|-----------------|-------|
| **backend-specialist** | Core translation, daemon host, ring buffer, dma-buf, serializador, Vulkan backend | 1, 2, 3, 4 |
| **frontend-specialist** | Config UI, profiler UI, compat DB UI (C# opcional) | 3, 4 |
| **testing-specialist** | CTS, unit/integration/e2e, benchmarks, métodos de prueba | 0, 1, 2, 3, 4 |
| **security-specialist** | Memory safety, sandboxing, input validation, security audit | 3, 4 |
| **lowlevel-specialist** | ICD proxy, ring buffer IPC, thunk tables, memory mapping, futex/eventfd | 1, 2, 4 |
| **gamedev-specialist** | Game compatibility, render pipeline analysis, perf optimization, extensiones propietarias | 3, 4 |
| **ai-specialist** | Shader compilation pipeline (glslang, SPIRV-Tools), SPIR-V optimization | 1, 2, 3 |
| **crossplatform-specialist** | Linux/Windows compat, FFI, build system (meson/cmake), Waydroid integración | 0, 1, 2, 3, 4 |

### 9.2 Protocolo de Dispatch

**Fase 0 (Setup) — Secuencial**:
1. `requirements-analyst` (si cambios de requisitos)
2. `orchestrator` (actualizar plan si necesario)
3. Todos los especialistas en paralelo (solo tareas Fase 0)

**Fases 1, 2, 3, 4 — Paralelo**:
- Despachar TODOS los especialistas simultáneamente con sus tareas de la fase

### 9.3 Prompt Template para Especialistas

```markdown
You are the [SPECIALIST-NAME] specialist for AGTL (Android Graphics Translation Layer).

## Your Assignment
[From agent-assignments.md - specific small steps]

## Context Documents (READ FIRST)
1. /home/adrian/Projects/NeutronProject/PLAN.md
2. /home/adrian/Projects/NeutronProject/TEORIA.md
3. /home/adrian/Projects/NeutronProject/AGENTS.md

## Your Scope
[Definido en agent-assignments.md]

## Tools Obligatorios
- context7: para documentación de librerías (IDs en asignación)
- graphify: para queries de codebase
- read/write/edit: para operaciones de archivo

## Deliverables
[Definidos en agent-assignments.md - cada paso pequeño tiene su entregable]

## Restricciones
- No modificar archivos fuera de tu scope
- Escribir outputs solo en references/specialist-outputs/[nombre]/
- Usar context7 para documentación de librerías
- Usar graphify para entendimiento del codebase
- Reportar bloqueos inmediatamente
- Cada paso pequeño debe tener su método de prueba definido
```

### 9.4 Manejo de Fallos

| Escenario | Acción |
|-----------|--------|
| Especialista no entrega un paso pequeño | Re-dispatch con scope reducido (máx 2 retries) |
| Conflictos entre especialistas | Orchestrator resuelve, convoca especialistas afectados |
| Context7 no disponible | websearch como fallback, documentar limitación |
| Graphify stale | `graphify update .` antes de dispatch |
| Prueba falla | El paso no se da por completado; se revisa y re-ejecuta |

---

## 10. Diseño Visual Graphify

### 10.1 God Nodes (Nodos Principales)

```
AGTL SYSTEM (ROOT)
├── ICD PROXY (God Node 1)        → libagtl_vulkan_proxy.so, VK_ICD_FILENAMES
├── RING BUFFER IPC (God Node 2)  → memfd_create, mmap, futex, eventfd
├── SERIALIZER (God Node 3)       → Opcode | Tamaño | Payload, vk.xml generation
├── ZERO-COPY MEMORY (God Node 4) → dma-buf, VK_KHR_external_memory_fd, SCM_RIGHTS
├── TIMELINE SEMAPHORE (God Node 5)| VK_KHR_timeline_semaphore, sync sin bloqueos
├── DAEMON RENDERER (God Node 6)  → Proceso host, Vulkan real, Mesa anv, Wayland/X11
├── SHADER PIPELINE (God Node 7)  → ESSL→SPIR-V→Pipeline Cache
├── CPU BRIDGE (God Node 8)       → FEXCore/Box64 ABI, thunks ARM↔x86
└── TOOLS (God Node 9)            → Tracer, Profiler, Compat DB, Config UI
```

### 10.2 Flujo de Datos (Frame Rendering)

```
App Android → ICD Proxy → Ring Buffer (mmap) → Serializador → Daemon Host → Vulkan Host (Mesa anv) → Pantalla
                                    ↑                                        ↓
                              ←───── Timeline Semaphore (sync sin bloqueos) ──
                                    ↓
                              Zero-Copy (dma-buf + SCM_RIGHTS)
```

### 10.3 Queries Graphify Recomendadas

```bash
# Explorar god nodes
graphify explain "ICD Proxy"
graphify explain "Ring Buffer IPC"
graphify explain "Zero-Copy Memory"
graphify explain "Daemon Renderer"

# Rutas entre componentes
graphify path "vkCreateInstance" "Ring Buffer"
graphify path "dma-buf" "VkImage"
graphify path "Timeline Semaphore" "Host Renderer"

# Contexto amplio
graphify query "Vulkan ICD proxy interception"
graphify query "memfd_create mmap ring buffer graphics"
graphify query "dma-buf Vulkan external memory fd"

# Mantener graph actualizado (tras modificaciones de código)
graphify update .
```

### 10.4 Reglas @AGENTS.md (graphify)

El archivo `@AGENTS.md` en la raíz del proyecto establece:
- Usar `graphify query`/`path`/`explain` ANTES de cualquier grep/search/read para preguntas de codebase
- Leer archivos solo para líneas que el graph ya ubicó
- Después de modificar código, ejecutar `graphify update .`
- No flaggear como churn el gran diff de graph.json en builds

---

## 11. Referencias para Agentes (Context Management)

### 11.1 Documentos Obligatorios (Orden de Lectura)

| Prioridad | Documento | Propósito |
|-----------|-----------|-----------|
| **CRÍTICA** | `PLAN.md` (este documento) | Plan maestro consolidado |
| **CRÍTICA** | `TEORIA.md` | Diseño teórico detallado |
| **CRÍTICA** | `AGENTS.md` | Reglas de graphify y navegación |
| **ALTA** | `diseno.md` | Propuesta técnica de arquitectura 4 capas |
| **MEDIA** | `agent-assignments.md` | Asignaciones por especialista |

Todos los documentos residen en `/home/adrian/Projects/NeutronProject/references/`

### 11.2 Contexto Externo (Context7 IDs)

| Biblioteca | Context7 ID | Especialistas |
|------------|-------------|---------------|
| Vulkan | `/khronosgroup/vulkan-docs` | backend, frontend, testing, security |
| OpenGL ES | `/khronosgroup/opengl-registry` | backend, ai, testing |
| ANGLE | `/google/angle` | backend |
| DXVK | `/valvesoftware/dxvk` | backend, lowlevel |
| Mesa/Zink | `/git_gitlab_freedesktop_org/mesa_mesa` | backend, crossplatform |
| Wine | `/git_gitlab_winehq_org/wine_wine` | lowlevel, crossplatform |
| VirGL/Venus | `/xuehuihui/virglrenderer` | backend |

### 11.3 Esquema de Directorios de Outputs

```
references/
├── PLAN.md
├── TEORIA.md
├── diseno.md
├── requirements-spec.md
├── architecture.md
├── implementation-plan.md
├── agent-assignments.md
└── specialist-outputs/
    ├── backend/
    ├── frontend/
    ├── testing/
    ├── security/
    ├── lowlevel/
    ├── gamedev/
    ├── ai/
    └── crossplatform/
```

---

## 12. Enlaces y Referencias Cruzadas

### 12.1 Enlace con @AGENTS.md

Este `PLAN.md` está enlazado con `@AGENTS.md` (raíz del proyecto). El archivo `AGENTS.md` contiene las reglas de **graphify** que deben seguirse durante toda la implementación:

> **Regla clave**: Cuando `graphify-out/graph.json` existe, ejecutar `graphify query "<pregunta>"` ANTES del primer grep, search o lectura de archivo fuente para preguntas de codebase. Poner esta regla en cada prompt de subagente que explore código.

### 12.2 Referencias Arquitecturales Externas

| Proyecto | Relevancia | Context7 ID |
|----------|------------|-------------|
| **ANGLE** | Arquitectura GL ES → Vulkan/D3D/Metal | `/google/angle` |
| **DXVK** | Patrón maduro D3D9/10/11 → Vulkan | `/valvesoftware/dxvk` |
| **VKD3D-Proton** | D3D12 → Vulkan (complejidad similar) | `/hanskristian-work/vkd3d-proton` |
| **Wine** | Arquitectura traducción API + loader DLL | `/git_gitlab_winehq_org/wine_wine` |
| **Zink (Mesa)** | OpenGL → Vulkan via Gallium | `/git_gitlab_freedesktop_org/mesa_mesa` |
| **VirGL/Venus** | Virtio-GPU command stream translation | `/xuehuihui/virglrenderer` |
| **SwiftShader** | CPU fallback (REFERENCIA SOLO, NO PROD) | `/google/swiftshader` |

---

## 13. Criterios de Aceptación y Salida

### 13.1 Criterios por Paso (Cada paso pequeño debe cumplir)

- [ ] Código compila sin errores
- [ ] Test unitario pasa (si aplica)
- [ ] Método de prueba definido y ejecutado
- [ ] Documentación actualizada en `references/specialist-outputs/[nombre]/`
- [ ] Graphify actualizado (`graphify update .`)

### 13.2 Criterios por Fase

**Fase 0 (Setup)**:
- [ ] Estructura de directorios creada
- [ ] `meson setup build` + `meson compile` exitoso
- [ ] Headers de Vulkan disponibles
- [ ] vkcube compila y ejecuta en host
- [ ] `.opencode/setup.sh` funcional en Arch/CachyOS

**Fase 1 (ICD Proxy Mínimo)**:
- [ ] `libagtl_vulkan_proxy.so` carga vía `VK_ICD_FILENAMES`
- [ ] `vkCreateInstance` y `vkCreateDevice` interceptados
- [ ] Ring buffer productor/consumidor funciona
- [ ] vkcube renderiza triángulo en ventana del host
- [ ] Overhead < 10% vs nativo

**Fase 2 (Zero-Copy y Presentación)**:
- [ ] `dma-buf` + `VK_KHR_external_memory_fd` funciona
- [ ] `VK_KHR_timeline_semaphore` sincroniza cliente-host
- [ ] Swapchain presentada en Wayland/X11
- [ ] Zero-copy verificado (sin copias de textura entre procesos)
- [ ] CTS Vulkan 1.0 > 80% pass

**Fase 3 (Compatibilidad Media)**:
- [ ] Extensiones Android mapeadas a host
- [ ] Shader cache persistente funciona
- [ ] 3+ juegos comerciales ejecutando ≥ 30 FPS
- [ ] Overhead < 5%
- [ ] CTS Vulkan 1.1 > 90% pass

**Fase 4 (Production Ready)**:
- [ ] Vulkan 1.2/1.3 features implementados
- [ ] ABI estable v1.0 para FEXCore/Box64
- [ ] Integración con Box64/FEXCore probada
- [ ] Integración con Waydroid probada
- [ ] CTS completo > 95% pass
- [ ] Security audit aprobado
- [ ] 50+ juegos en compat DB

### 13.3 Checklist de Integración Final (Fase 4)

- [ ] Todos los especialistas entregaron deliverables
- [ ] No hay conflictos de scope
- [ ] Todos los tests pasan (CTS, unit, integration)
- [ ] Performance overhead < 5%
- [ ] Documentación completa
- [ ] Security audit aprobado
- [ ] Integración FEXCore/Box64 funcional
- [ ] Integración Waydroid funcional

---

## 14. Riesgos y Mitigación

| Riesgo | Probabilidad | Impacto | Mitigación |
|--------|--------------|---------|------------|
| Extensiones Android propietarias (VK_QCOM_*, VK_ARM_*) | Alta | Alto | Base de datos de workarounds; priorizar top 20 juegos |
| Sincronización Vulkan explícita (cliente-host) | Media | Alto | Timeline semaphores; validar con CTS |
| Shader compilation variance | Media | Media | Pipeline cache persistente; background compilation |
| Memory model differences (Unified vs Discrete) | Alta | Alto | Explicit memory types; `VK_EXT_memory_budget` |
| Driver bugs host GPU (Intel anv en i5-6500) | Media | Medio | Workaround database; validation layers obligatorias |
| Integración FEXCore/Box64 inestable | Media | Alto | ABI estable v1.0; tests de integración CI; fallback a Box64 |
| Performance regression en ring buffer | Medio | Medio | Benchmark suite en CI; alertas si latencia IPC > 50µs |
| Poco espacio en disco (laptop) | Alta | Medio | No instalar Android Studio en laptop; desarrollar en PC principal |

---

## 15. Próximos Pasos

1. **Revisar y aprobar** este `PLAN.md` v2.0 (arquitectura fusión)
2. **Cargar skill**: `skill({ name: "agentic-orchestrator" })`
3. **Configurar entorno de desarrollo**: Ejecutar `.opencode/setup.sh` en la laptop (CachyOS/Arch)
4. **Verificar dependencias obligatorias**: git, gcc, meson, cmake, vulkan-devel, glslang, spirv-tools
5. **Iniciar Fase 0 (Setup)** con dispatch paralelo de especialistas
6. **Iniciar Fase 1 (ICD Proxy Mínimo)** con dispatch paralelo de especialistas

---

## 16. Nota Importante

> **Este documento es el resultado de la fase de planificación. No se ha creado ninguna línea de código.** La implementación debe seguir estrictamente este plan y las referencias aquí documentadas. Cualquier agente que inicie trabajo debe leer primero `PLAN.md`, luego `TEORIA.md` y `AGENTS.md`, y usar `context7` + `graphify` para obtener contexto antes de escribir código.

---

**ID de Sesión**: 20261226T000000Z  
**Última actualización**: 2026-12-26  
**Siguiente revisión**: Tras aprobación del plan y antes de iniciar Fase 0