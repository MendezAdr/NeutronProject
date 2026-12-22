# PLAN.md — Android Graphics Translation Layer (AGTL)

**Proyecto**: NeutronProject  
**Versión**: 1.0 (Plan Maestro Consolidado)  
**Fecha**: 2026-12-22  
**Estado**: Plan de arquitectura y documentación — sin código escrito  
**Autor**: Director de Proyecto (Orchestrator)  
**Ubicación**: `/home/adrian/Projects/NeutronProject/PLAN.md`  
**Enlazado con**: `@AGENTS.md`  
**Diseño visual**: Graphify Knowledge Graph

---

## Tabla de Contenidos

1. [Resumen Ejecutivo](#1-resumen-ejecutivo)
2. [Objetivo y Alcance](#2-objetivo-y-alcance)
3. [Stack Tecnológico y Decisiones de Diseño](#3-stack-tecnologico-y-decisiones-de-diseno)
4. [Arquitectura del Sistema](#4-arquitectura-del-sistema)
5. [Especificación de Requisitos](#5-especificacion-de-requisitos)
6. [Plan de Implementación por Fases](#6-plan-de-implementacion-por-fases)
7. [Skills Recomendadas y su Uso](#7-skills-recomendadas-y-su-uso)
8. [Asignaciones de Agentes (agentic-orchestrator)](#8-asignaciones-de-agentes-agentic-orchestrator)
9. [Diseño Visual Graphify](#9-diseno-visual-graphify)
10. [Referencias para Agentes (Context Management)](#10-referencias-para-agentes-context-management)
11. [Enlaces y Referencias Cruzadas](#11-enlaces-y-referencias-cruzadas)
12. [Criterios de Aceptación y Salida](#12-criterios-de-aceptacion-y-salida)
13. [Riesgos y Mitigación](#13-riesgos-y-mitigacion)
14. [Próximos Pasos](#14-proximos-pasos)

---

## 1. Resumen Ejecutivo

**AGTL (Android Graphics Translation Layer)** es una capa de traducción nativa que convierte llamadas gráficas de Android (OpenGL ES / Vulkan Android) a APIs gráficas nativas de PC (Vulkan / OpenGL / DirectX), permitiendo ejecutar aplicaciones y videojuegos nativos de Android en PC x86-64 **sin emulación**, siguiendo el modelo de traducción de **Wine/Proton** para Windows.

### 1.1 Qué NO es AGTL

- **No es un emulador de GPU**: No usa software rasterizer (SwiftShader) como path principal
- **No es un emulador de sistema**: No emula Android completo, solo traduce llamadas gráficas
- **No requiere modificar las apps Android**: Trabaja a nivel de API/intercepción

### 1.2 Qué SÍ es AGTL

- Un **traductor de llamadas gráficas** (estilo DXVK/VKD3D/ANGLE) de Android → PC
- Una **capa de intercepción** que captura `egl*`, `gl*`, `vk*` entry points
- Una **capa de traducción** que convierte ESSL→SPIR-V, AHardwareBuffer→dmabuf, etc.
- Una **interfaz ABI estable** para integración futura con FEXCore/Box64 (ARM→x86-64)

---

## 2. Objetivo y Alcance

### 2.1 Objetivo Principal

Crear una herramienta capaz de:
- Interceptar llamadas gráficas generadas desde un entorno controlado de Android (API 24-34+)
- Traducir **directamente** (no emular) llamadas OpenGL ES 2.0/3.0/3.1/3.2 y Vulkan 1.0/1.1/1.2/1.3 a Vulkan 1.3+ y OpenGL 4.6+ en PC
- Eliminar la sobrecarga de emulación de GPU
- Ser integrable con capas de traducción ARM→x86-64 (FEXCore, Box64)
- Ejecutar juegos pesados (CoD Mobile, Genshin Impact, Arknights Endfield, etc.) a rendimiento nativo de PC

### 2.2 Alcance No Funcional

| Requisito | Especificación |
|-----------|----------------|
| **Rendimiento** | < 5% overhead vs nativo en PC para llamadas gráficas |
| **Compatibilidad** | OpenGL ES 2.0-3.2, Vulkan 1.0-1.3 (perfil Android) |
| **Plataforma objetivo** | Linux (primario), Windows (secundario), macOS (terciario) |
| **Arquitectura host** | x86-64 (primario), ARM64 (futuro) |
| **Integración** | Compatible con FEXCore, Box64, Wine/Proton ecosystem |
| **Licencia** | MIT / Apache 2.0 (compatible con integración comercial) |
| **Lenguaje principal** | **C#** (.NET 10+ NativeAOT) + C/C++ para hot paths |

---

## 3. Stack Tecnológico y Decisiones de Diseño

### 3.1 Lenguajes y Runtimes

| Componente | Lenguaje | Quién lo escribe | Razón |
|------------|----------|------------------|-------|
| Hook Layer (`libagtl_*.so`) | C++ | `lowlevel-specialist` | Intercepción nativa, `dlsym`, `LD_PRELOAD`, dispatch tables |
| Translation Core (GL ES → Vulkan, memoria, sync) | C++ | `backend-specialist` + `lowlevel-specialist` | Rendimiento, zero-copy, acceso directo a Vulkan |
| Shader Pipeline (`glslang`, `SPIRV-Tools`) | C++ | `ai-specialist` + `backend-specialist` | Librerías nativas C++ |
| CPU Bridge / Thunks (FEXCore/Box64 ABI) | C++ | `lowlevel-specialist` | Convenciones de llamada ARM↔x86-64, memoria compartida |
| Config UI, Profiler UI, Compat DB UI | C# (opcional) | Usuario / `frontend-specialist` | Productividad en herramientas no críticas |
| Tools (tracer offline, installer, updater) | C# (opcional) | Usuario / `frontend-specialist` | No están en el path crítico de renderizado |

**Runtime del core**: C++ compilado nativamente (GCC/Clang + Meson/CMake)  
**Runtime de herramientas**: .NET 10+ (si se decide construir UI en C#)  
**Interop C++ ↔ C#**: Solo si se construyen herramientas en C# que consuman librerías compartidas del core.

---

### 3.4. Perfil del desarrollador principal y estrategia de acompañamiento

**Perfil actual**: Desarrollo web y backend con C# / Entity Framework. Conocimiento muy básico de C++ (sabe qué es un puntero, pero no cómo usarlo en la práctica). Sin experiencia en bajo nivel, gráficos, ni interop nativo.

**Estrategia del proyecto**:

| Principio | Aplicación práctica |
|-----------|---------------------|
| **Tú defines el qué, los especialistas escriben el cómo** | Tú escribes requisitos, diseños, casos de prueba y criterios de aceptación. Los especialistas escriben el C++ del core. |
| **No se espera que escribas C++ del core** | No se te asignarán tareas de `libagtl_gles.so`, thunks, o traducción de shaders en C++. Tu contribución directa sería en C# para herramientas (opcional) o en revisión y prueba. |
| **Aprender progresivamente, no de golpe** | Si quieres entender el C++ del core, se irán entregando documentos explicativos paso a paso (diseñados para alguien que viene de C#/web). No hay presión de dominarlo antes de empezar. |
| **Revisión y aprobación por fases** | Ningún código C++ del core se integra sin que tú lo revises (con apoyo de los especialistas que lo expliquen en lenguaje llano). |

---

### 3.5. Recomendación sobre Rust

Se evaluó Rust como alternativa por su seguridad de memoria, pero se descarta para este proyecto por las siguientes razones:

1. **Ecosistema**: No existe un DXVK, ANGLE o VKD3D escrito en Rust. Todas las capas de traducción gráfica maduras están en C/C++. Usar Rust significaría construir todo desde cero sobre bindings C, perdiendo la oportunidad de aprender de código probado.
2. **Curva de aprendizaje**: Nunca has leído Rust. Aprender Rust *mientras* construyes un traductor de gráficos que debe correr juegos pesados a 60 FPS pondría el proyecto en riesgo.
3. **FFI obligatorio de todos modos**: Vulkan, OpenGL y `glslang` son C/C++. Desde Rust necesitarías `unsafe` y punteros crudos para casi todo el core, perdiendo gran parte de la ventaja de seguridad.

**Conclusión**: C++ es la herramienta correcta para este dominio. Se usará con herramientas de análisis estático (AddressSanitizer, Valgrind, Validation Layers de Vulkan) para compensar la falta de seguridad nativa del lenguaje.

### 3.2 APIs Gráficas

| API | Rol | Versión |
|-----|-----|---------|
| Vulkan 1.3+ | **Primaria** | Host graphics API principal |
| OpenGL 4.6+ | Fallback | Cuando Vulkan no disponible o debug |
| DirectX 12 | Secundario (Win only) | Opcional, futuro |
| OpenGL ES 2.0-3.2 | Entrada | Android API a traducir |
| Vulkan 1.0-1.3 | Entrada | Android API a traducir |

### 3.3 ADRs (Architecture Decision Records)

| ADR | Decisión | Razón |
|-----|----------|-------|
| **ADR-001** | Vulkan como API primaria de host | Control explícito, estándar de facto (DXVK, VKD3D, ANGLE) |
| **ADR-002** | C# como lenguaje principal con hot paths en C/C++ | Preferencia usuario + rendimiento crítico |
| **ADR-003** | No emulación GPU (prohibido SwiftShader en prod) | Objetivo es rendimiento nativo, no compatibilidad a costa de perf |
| **ADR-004** | ABI estable v1.0 para FEXCore/Box64 desde Fase 1 | Evita refactors costosos, contrato estable para integración futura |

---

## 4. Arquitectura del Sistema

AGTL sigue el modelo **Wine/Proton + DXVK** adaptado a la dirección Android→PC. Se divide en **5 capas principales** con interfaces bien definidas.

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                           APLICACIÓN ANDROID (APK)                          │
│  (OpenGL ES 2.0-3.2, Vulkan 1.0-1.3, EGL, JNI, AHardwareBuffer)           │
└─────────────────────────────────────────────────────────────────────────────┘
                                      │
                                      ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                    CAPA 1: INTERCEPTACIÓN (Hook Layer)                       │
│  GL Dispatch Table | Vulkan Loader | EGL/WGL/GLX Surface Mgmt              │
└─────────────────────────────────────────────────────────────────────────────┘
                                      │
                                      ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│               CAPA 2: TRADUCCIÓN DE API (Translation Layer)                 │
│  GL ES → Vulkan | GL ES → GL Desktop | Vulkan → Vulkan | Shader Compiler    │
│  Memory & Resource Translation (EGLImage, AHardwareBuffer, VkImage)        │
└─────────────────────────────────────────────────────────────────────────────┘
                                      │
                                      ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│               CAPA 3: HOST GRAPHICS API (Native PC)                          │
│  Vulkan 1.3+ (Primary) | OpenGL 4.6+ (Fallback) | DirectX 12 (Win only)   │
└─────────────────────────────────────────────────────────────────────────────┘
                                      │
                                      ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│               CAPA 4: INTEGRACIÓN CPU (CPU Translation Interface)            │
│  FEXCore ABI Interface | Box64 ABI Interface | Thunk Layer (ARM→x86)       │
└─────────────────────────────────────────────────────────────────────────────┘
                                      │
                                      ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│               CAPA 5: HERRAMIENTAS (Tools & Utilities)                      │
│  API Tracer | Profiler | Compatibility DB | Config UI                      │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 4.1 Componentes Principales

#### 4.1.1 Hook Layer (Intercepción)
- `libagtl_egl.so` — Hook de `libEGL.so` Android (`dlsym` RTLD_NEXT, `LD_PRELOAD`)
- `libagtl_gles.so` — Hook de `libGLESv2.so` / `libGLESv3.so` (dispatch table override)
- `libagtl_vulkan.so` — Hook de `libvulkan.so` (`vkGetInstanceProcAddr` interception)
- `SurfaceBridge` — `ANativeWindow` → host surface (X11/Wayland/Win32)

#### 4.1.2 Translation Layer
- **GL ES → Vulkan** (ANGLE-style backend): Context state, buffer/texture/shader management
- **GL ES → OpenGL Desktop** (Zink-style): Fallback para legacy
- **Vulkan → Vulkan** (Passthrough + Fixup): Extensiones Android-specific mapeadas a host
- **Memory Translation**: `EGLImage`, `AHardwareBuffer`, `VkBuffer`, `VkImage` ↔ host equivalents
- **Sync Translation**: `EGLSync`, `VkFence`, `VkSemaphore` → host equivalents

#### 4.1.3 Shader Pipeline
`ESSL/GLSL → glslang → SPIR-V → SPIRV-Tools → Host Pipeline Cache (persistente)`

#### 4.1.4 CPU Bridge (FEXCore/Box64)
- Thunk table: array de function pointers ARM→x86 para syscalls gráficos
- Memory mapping: shared memory region guest↔host
- Signal handling: ARM exception → host signal → thunk → guest handler

#### 4.1.5 Estructura de Directorios

```
AGTL/
├── src/
│   ├── AGTL.Core/           # Interfaces, Memory, Shader, Sync (C#)
│   ├── AGTL.Hooks/          # EGL, GLES, Vulkan (C# + P/Invoke)
│   ├── AGTL.Host.Vulkan/    # Vulkan backend (C# + Vulkan.NET)
│   ├── AGTL.Host.OpenGL/    # OpenGL backend (C# + Silk.NET)
│   ├── AGTL.CpuBridge/      # FEXCore/Box64 ABI (C#)
│   └── AGTL.Tools/          # Tracer, Profiler, Compat DB (C#)
├── native/
│   ├── agtl_hooks/          # Native hook DLLs (C/C++)
│   ├── agtl_memory/         # Memory translation (C/C++)
│   └── agtl_shader/         # Shader compiler (C/C++ + glslang)
├── tests/
│   ├── Unit/                # xUnit tests
│   ├── Integration/         # FEXCore/Box64 integration
│   └── CTS/                 # Khronos Conformance Test Suite
└── references/              # Documentos de planificación
    ├── PLAN.md (este documento)
    ├── requirements-spec.md
    ├── architecture.md
    ├── implementation-plan.md
    ├── agent-assignments.md
    └── specialist-outputs/   # Outputs por especialista (se crea al despachar)
```

---

## 5. Especificación de Requisitos

### 5.1 Requisitos Funcionales

| ID | Requisito | Prioridad | Descripción |
|----|-----------|-----------|-------------|
| **FR-001** | Intercepción OpenGL ES | Crítica | Hook `eglMakeCurrent`, `gl*`, `gl*ES*` entry points |
| **FR-002** | Intercepción Vulkan Android | Crítica | Hook `vkCreateInstance`, `vkCreateDevice`, command buffers, queues |
| **FR-003** | Traducción OpenGL ES → Vulkan | Crítica | Backend Vulkan (ANGLE-style) para ES 2.0-3.2 |
| **FR-004** | Traducción OpenGL ES → OpenGL Desktop | Alta | Backend OpenGL 4.6+ fallback |
| **FR-005** | Traducción Vulkan Android → Vulkan PC | Crítica | Passthrough + fixups extensiones Android-specific |
| **FR-006** | Gestión memoria/buffers | Crítica | `EGLImage`, `AHardwareBuffer`, `VkBuffer`, `VkImage` |
| **FR-007** | Sincronización | Crítica | `EGLSync`, `VkFence`, `VkSemaphore` → host equivalents |
| **FR-008** | Shader compilation | Crítica | ESSL/GLSL → SPIR-V → host shader cache |
| **FR-010** | Surface/Window management | Crítica | `ANativeWindow` → `VkSurfaceKHR` / `WGL` / `GLX` / `EGL` |
| **FR-011** | Input translation | Alta | Touch → Mouse/Keyboard/Gamepad mapping configurable |
| **FR-012** | Asset/APK loading | Media | Intercepción `AssetManager`, `JNI` resource access |
| **FR-013** | Audio subsystem | Media | OpenSL ES / AAudio → PulseAudio/PipeWire/WASAPI |
| **FR-020** | ABI Interface definition | Crítica | Contrato estable para FEXCore/Box64 |
| **FR-021** | Thunk layer | Crítica | ARM64/ARM32 syscall → host syscall translation |
| **FR-030** | API tracing/logging | Alta | Capa debug tipo `apitrace` / `RenderDoc` |
| **FR-032** | Performance profiler | Alta | Métricas CPU/GPU, frame time, draw calls |

### 5.2 Requisitos No Funcionales

| Métrica | Objetivo | Método de medición |
|---------|----------|-------------------|
| Overhead draw call | < 200ns/call | Microbenchmarks vs nativo |
| Frame time variance | < 2ms p99 | Juegos reales 60/120 FPS |
| VRAM usage | ≤ 1.2x nativo | `vkGetPhysicalDeviceMemoryProperties` |
| Shader compile latency | < 10ms/pipeline | Pipeline cache hit rate > 90% |
| Cold start | < 3s to first frame | App launch to first `vkQueuePresent` |

| Categoría | Cobertura objetivo |
|-----------|-------------------|
| OpenGL ES 2.0 | 100% (spec conformance) |
| OpenGL ES 3.0 | 100% |
| OpenGL ES 3.1 | 100% (compute shaders, indirect draw) |
| OpenGL ES 3.2 | 95% (AEP features) |
| Vulkan 1.0 | 100% core + Android extensions |
| Vulkan 1.1 | 100% + `VK_ANDROID_external_memory_android_hardware_buffer` |
| Vulkan 1.2 | 95% (timeline semaphores, 8-bit storage) |
| Vulkan 1.3 | 90% (dynamic rendering, synchronization2) |

### 5.3 Glosario

| Término | Definición |
|---------|------------|
| **AGTL** | Android Graphics Translation Layer (este proyecto) |
| **Translation Layer** | Capa que convierte llamadas API A → API B sin emular HW |
| **Passthrough** | Reenvío directo de llamadas compatibles (Vulkan→Vulkan) |
| **Fixup** | Corrección de diferencias semánticas entre Android y PC |
| **Thunk** | Pequeño stub de código para transición ABI/calling convention |
| **Pipeline Cache** | Caché de `VkPipeline` serializados para evitar recompilation |
| **AHardwareBuffer** | Buffer nativo Android compartible entre procesos (equivalente `dmabuf`) |
| **CTS** | Conformance Test Suite (Khronos/Vulkan/OpenGL ES) |

---

## 6. Plan de Implementación por Fases

### 6.1 Estrategia General

Siguiendo el patrón **DXVK + ANGLE + Wine**:
1. **Fase 0**: Setup y preparación (Semana 1-2)
2. **Fase 1**: MVP — GL ES 2.0/3.0 → Vulkan básico (Semana 3-8)
3. **Fase 2**: Compatibilidad media — GL ES 3.1/3.2, Vulkan 1.0/1.1, 5 juegos (Semana 9-16)
4. **Fase 3**: Production Ready — Vulkan 1.2/1.3, 50+ juegos, installer (Semana 17-24)

### 6.2 Fase 0 — Preparación y Setup (Semana 1-2)

| Tarea | Descripción | Entregable | Duración |
|-------|-------------|------------|----------|
| **T0.1** | Estructura de proyecto (AGTL.Core, Hooks, Host, Bridge, Tools) | Repo scaffolding | 1 día |
| **T0.2** | Build system (.NET 10 + meson para nativos) | `dotnet build` + `meson compile` | 2 días |
| **T0.3** | CI/CD (GitHub Actions: build + unit tests) | `.github/workflows/ci.yml` | 1 día |
| **T0.4** | CTS (Khronos Conformance Test Suite) | Test runner + baseline | 2 días |
| **T0.5** | ABI FEXCore/Box64 v1.0 documentado | `abi-spec.md` | 2 días |
| **T0.6** | Setup dev local (Vulkan SDK, Android NDK, glslang) | Dev environment guide | 1 día |

**Gate Fase 0**: `dotnet build` exitoso + CTS runner funcional + ABI documentado

### 6.3 Fase 1 — MVP: GL ES 2.0/3.0 → Vulkan (Semana 3-8)

**Objetivo**: Triangle + textured quad + swapchain funcional

| Subfase | Tareas | Duración | Gate |
|---------|--------|----------|------|
| 1.1 Hook Layer | T1.1-T1.4 (EGL, GLES, Vulkan hooks + Surface bridge) | 1 semana | Hooks interceptan 100% llamadas GL ES 2.0 |
| 1.2 Translation | T1.5-T1.10 (Context, buffers, textures, shaders, pipeline, cmd buffer) | 1 semana | Triangle renderizado con color sólido |
| 1.3 Swapchain | T1.11-T1.13 (VkSwapchainKHR, present, frame pacing) | 3 días | Textured quad a 60 FPS |
| 1.4 FEXCore | T1.14-T1.17 (Thunk table, memory bridge, hello world, tests) | 1 semana | App ejecutando en PC via FEXCore ≥ 80% perf nativo |

### 6.4 Fase 2 — Compatibilidad Media (Semana 9-16)

**Objetivo**: GL ES 3.1/3.2, Vulkan 1.0/1.1, 5 juegos comerciales

| Subfase | Tareas | Duración | Gate |
|---------|--------|----------|------|
| 2.1 GL ES 3.1/3.2 | T2.1-T2.4 (Compute, indirect draw, transform feedback, AEP) | 1 semana | GL ES 3.1/3.2 completo |
| 2.2 Vulkan Passthrough | T2.5-T2.8 (Vulkan core, external memory fixup, native buffer fixup, ext DB) | 1 semana | Vulkan 1.0/1.1 passthrough funcional |
| 2.3 Memory + Sync | T2.9-T2.12 (AHardwareBuffer↔dmabuf, timeline semaphores, fence, multi-thread) | 1 semana | Memory y sync layer completa |
| 2.4 Audio/Input/Assets | T2.13-T2.15 (Audio, input mapping, asset loader) | 1 semana | 5 juegos funcionando ≥ 80% perf nativo |

### 6.5 Fase 3 — Production Ready (Semana 17-24)

**Objetivo**: Vulkan 1.2/1.3, 50+ juegos, installer, documentación

| Subfase | Tareas | Duración | Gate |
|---------|--------|----------|------|
| 3.1 Vulkan 1.2/1.3 | T3.1-T3.4 (Timeline semaphores, 8-bit storage, dynamic rendering, sync2) | 1 semana | Vulkan 1.2/1.3 features |
| 3.2 Tools + Debug | T3.5-T3.8 (API tracer, profiler, compat DB, shader debug info) | 1 semana | Herramientas operativas |
| 3.3 Distribution | T3.9-T3.12 (Installer, auto-updater, config UI, documentation) | 1 semana | Installer + docs completos |
| 3.4 Testing + Validation | T3.13-T3.16 (CTS completo, benchmarking, security audit, beta testing) | 1 semana | Production ready, CTS > 95% pass |

### 6.6 Matriz de Dependencias de Tareas

| Tarea | Depende de | Bloquea |
|-------|-----------|---------|
| T1.1 (EGL hook) | T0.1, T0.2 | T1.4, T1.11 |
| T1.2 (GLES hook) | T0.1, T0.2 | T1.5, T1.8 |
| T1.3 (Vulkan hook) | T0.1, T0.2 | T1.5, T2.5 |
| T1.4 (Surface bridge) | T1.1 | T1.11 |
| T1.5 (Context state) | T1.2, T1.3 | T1.6, T1.7, T1.9, T1.10 |
| T1.6 (Buffer mgmt) | T1.5 | T1.10 |
| T1.7 (Texture mgmt) | T1.5 | T1.10 |
| T1.8 (Shader compile) | T1.2 | T1.9 |
| T1.9 (Pipeline) | T1.5, T1.8 | T1.10 |
| T1.10 (Cmd buffer) | T1.6, T1.7, T1.9 | T1.11 |
| T1.11 (Swapchain) | T1.4, T1.10 | T1.12 |
| T1.12 (Present) | T1.11 | T1.16 |
| T1.14 (Thunk table) | T0.5 | T1.15, T1.16 |
| T1.15 (Memory bridge) | T1.14 | T1.16 |
| T1.16 (FEXCore demo) | T1.12, T1.15 | Fase 2 |

---

## 7. Skills Recomendadas y su Uso

Este plan está diseñado para ejecutarse con el sistema **agentic-orchestrator** y skills complementarias. Cada agente debe usar las skills indicadas para su dominio.

### 7.1 Skill Principal: agentic-orchestrator

**Propósito**: Orquestar la decomposición de tareas complejas en especialistas, con pipeline Analizar → Planificar → Ejecutar → Integrar.

**Uso en este proyecto**:
- `skill({ name: "agentic-orchestrator" })` — Cargar al inicio
- Genera `requirements-spec.md`, `architecture.md`, `implementation-plan.md`, `agent-assignments.md`
- Despacha 8 especialistas en paralelo por fase
- Gestiona estado en `references/`

### 7.2 Skills Complementarias

| Skill | Propósito | Cuándo usar |
|-------|-----------|-------------|
| **context7:context7-mcp** | Documentación actualizada de librerías/frameworks | **SIEMPRE** antes de escribir código que use una librería. IDs: `/khronosgroup/vulkan-docs`, `/google/angle`, `/valvesoftware/dxvk`, `/git_gitlab_winehq_org/wine_wine`, `/git_gitlab_freedesktop_org/mesa_mesa`, `/xuehuihui/virglrenderer` |
| **graphify** | Knowledge graph del codebase, queries de relaciones | Antes de cualquier grep/search/read para preguntas de codebase. `graphify query`, `graphify path`, `graphify explain`, `graphify section`, `graphify update .` |
| **21st:21st** | Encontrar componentes UI (React/shadcn) | Para construir la Config UI y herramientas de escritorio |
| **21st:21st-ai** | Generar UI con IA desde prompts | Para sketchear Config UI, profiler, compat DB UI |
| **21st:21st-registry** | Publicar componentes/teemas reutilizables | Si se crea UI compartida para el equipo |
| **ponytail** | Cambio mínimo que resuelve el problema | Para refactors y simplificaciones durante implementación |
| **code-review** | Revisión de cambios (bugs, seguridad, edge cases) | Antes de mergear código de especialistas |
| **agentic-orchestrator** | Orquestación multi-agente | Pipeline principal de desarrollo |

### 7.3 Flujo de Uso de Skills

```
1. skill({ name: "agentic-orchestrator" })  → Cargar orquestador
2. context7 resolve-library-id + query-docs → Docs de Vulkan, OpenGL ES, ANGLE, DXVK, Wine, Mesa
3. graphify query / path / explain          → Contexto del codebase existente
4. subagent (especialista)                  → Ejecutar tarea asignada
5. graphify update .                        → Mantener graph actualizado tras cambios
6. code-review                              → Revisar PRs antes de merge
```

---

## 8. Asignaciones de Agentes (agentic-orchestrator)

### 8.1 Especialistas y Scopes

| Especialista | Archivo Definición | Scope Principal | Fases |
|--------------|-------------------|-----------------|-------|
| **backend-specialist** | `backend-specialist.md` | Core translation, memory, Vulkan/OpenGL backend | 1, 2, 3 |
| **frontend-specialist** | `frontend-specialist.md` | Surface/window, input, config UI, compat DB UI | 1, 2, 3 |
| **testing-specialist** | `testing-specialist.md` | CTS, unit/integration/e2e, benchmarks, compat validation | 0, 1, 3 |
| **security-specialist** | `security-specialist.md` | Memory safety, sandboxing, input validation, security audit | 2, 3 |
| **lowlevel-specialist** | `lowlevel-specialist.md` | Hook layer (C/C++), thunk tables, memory mapping | 1, 3 |
| **gamedev-specialist** | `gamedev-specialist.md` | Game compatibility, render pipeline analysis, perf optimization | 2, 3 |
| **ai-specialist** | `ai-specialist.md` | Shader compilation pipeline, SPIR-V optimization | 1, 3 |
| **crossplatform-specialist** | `crossplatform-specialist.md` | Linux/Windows/macOS compat, FFI, build system | 0, 1, 2, 3 |

### 8.2 Protocolo de Dispatch

**Fase 0 (Setup) — Secuencial**:
1. `requirements-analyst` (si cambios de requisitos)
2. `orchestrator` (actualizar plan si necesario)
3. Todos los especialistas en paralelo (solo tareas Fase 0)

**Fases 1, 2, 3 — Paralelo**:
- Despachar TODOS los especialistas simultáneamente con sus tareas de la fase

### 8.3 Prompt Template para Especialistas

```markdown
You are the [SPECIALIST-NAME] specialist for AGTL.

## Your Assignment
[From agent-assignments.md]

## Context Documents (READ FIRST)
1. PLAN.md (este documento, raíz del proyecto)
2. requirements-spec.md
3. architecture.md
4. implementation-plan.md

## Your Scope
[Definido en agent-assignments.md]

## Tools Obligatorios
- context7: para documentación de librerías (IDs en asignación)
- graphify: para queries de codebase
- read/write/edit: para operaciones de archivo

## Deliverables
[Definidos en agent-assignments.md]

## Restricciones
- No modificar archivos fuera de tu scope
- Escribir outputs solo en references/specialist-outputs/[nombre]/
- Usar context7 para documentación de librerías
- Usar graphify para entendimiento del codebase
- Reportar bloqueos inmediatamente
```

### 8.4 Manejo de Fallos

| Escenario | Acción |
|-----------|--------|
| Especialista no entrega | Re-dispatch con scope reducido (máx 2 retries) |
| Conflictos entre especialistas | Orchestrator resuelve, convoca especialistas afectados |
| Context7 no disponible | websearch como fallback, documentar limitación |
| Graphify stale | `graphify update .` antes de dispatch |

---

## 9. Diseño Visual Graphify

El diseño visual está basado en **Graphify Knowledge Graph** con diagramas Mermaid. Se encuentra en la sección de diseño visual de este plan.

### 9.1 God Nodes (Nodos Principales)

```
AGTL SYSTEM (ROOT)
├── HOOK LAYER (God Node 1)        → Intercepción EGL/GLES/Vulkan
├── TRANSLATION LAYER (God Node 2) → Traducción API
├── HOST GRAPHICS (God Node 3)     → Vulkan 1.3+, OpenGL 4.6+, DX12
├── CPU BRIDGE (God Node 4)        → FEXCore/Box64 ABI
├── TOOLS/DEBUG (God Node 5)       → Tracer, Profiler, Compat DB
├── SHADER PIPELINE (God Node 6)   → ESSL→SPIR-V→Pipeline Cache
├── SWAPCHAIN (God Node 7)         → VkSwapchainKHR, Present, Frame Pacing
└── MEMORY MAP (God Node 8)        → AHardwareBuffer ↔ dmabuf mapping
```

### 9.2 Flujo de Datos (Frame Rendering)

```
App → Hook Layer → Translation Layer → Shader Pipeline → Host Vulkan → Swapchain → App
                                    ↑                                    ↓
                              ←───── CPU Bridge (ARM→x86 thunks) ───────
```

### 9.3 Comunidades (Community Detection)

| Comunidad | Nodos | Especialista | Cohesión |
|-----------|-------|--------------|----------|
| **A: Traducción Gráfica** | GL ES→Vulkan, GL ES→GL, Vulkan→Vulkan, Memory, Sync | backend-specialist | ALTA |
| **B: Intercepción** | EGL hook, GLES hook, Vulkan hook, Surface | lowlevel-specialist | ALTA |
| **C: Shaders** | ESSL/GLSL, glslang, SPIR-V, SPIRV-Tools, Pipeline Cache | ai-specialist | ALTA |
| **D: Integración CPU** | Thunk, Memory Bridge, FEXCore, Box64 | lowlevel + crossplatform | MEDIA |
| **E: Herramientas** | Tracer, Profiler, Compat DB, Config UI | frontend + gamedev + testing | BAJA |

### 9.4 Queries Graphify Recomendadas

```bash
# Explorar god nodes
graphify explain "Translation Layer"
graphify explain "Hook Layer"
graphify explain "CPU Bridge"

# Rutas entre componentes
graphify path "EGL" "VkSurfaceKHR"
graphify path "AHardwareBuffer" "VkImage"
graphify path "ESSL" "SPIR-V"

# Contexto amplio
graphify query "Vulkan memory allocation Android"
graphify query "OpenGL ES to Vulkan translation"
graphify query "ARM64 thunk x86-64 syscall"

# Secciones específicas
graphify section "Memory Translation"
graphify section "Shader Pipeline"

# Mantener graph actualizado (tras modificaciones de código)
graphify update .
```

### 9.5 Reglas @AGENTS.md (graphify)

El archivo `@AGENTS.md` en la raíz del proyecto establece:
- Usar graphify query/path/explain ANTES de cualquier grep/search/read para preguntas de codebase
- Leer archivos solo para líneas que el graph ya ubicó
- Después de modificar código, ejecutar `graphify update .`
- No flaggear como churn el gran diff de graph.json en builds

---

## 10. Referencias para Agentes (Context Management)

### 10.1 Documentos Obligatorios (Orden de Lectura)

| Prioridad | Documento | Propósito |
|-----------|-----------|-----------|
| **CRÍTICA** | `PLAN.md` (este documento) | Plan maestro consolidado |
| **CRÍTICA** | `requirements-spec.md` | Requisitos completos |
| **CRÍTICA** | `architecture.md` | Arquitectura y componentes |
| **ALTA** | `implementation-plan.md` | Plan detallado por fases |
| **MEDIA** | `agent-assignments.md` | Asignaciones por especialista |

Todos los documentos residen en `/home/adrian/Projects/NeutronProject/references/`

### 10.2 Contexto Externo (Context7 IDs)

| Biblioteca | Context7 ID | Especialistas |
|------------|-------------|---------------|
| Vulkan | `/khronosgroup/vulkan-docs` | backend, frontend, testing, security |
| OpenGL ES | `/khronosgroup/opengl-registry` | backend, ai, testing |
| ANGLE | `/google/angle` | backend |
| DXVK | `/valvesoftware/dxvk` | backend, lowlevel |
| Mesa/Zink | `/git_gitlab_freedesktop_org/mesa_mesa` | backend, crossplatform |
| Wine | `/git_gitlab_winehq_org/wine_wine` | lowlevel, crossplatform |
| VirGL/Venus | `/xuehuihui/virglrenderer` | backend |

### 10.3 Esquema de Directorios de Outputs

```
references/
├── PLAN.md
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

## 11. Enlaces y Referencias Cruzadas

### 11.1 Enlace con @AGENTS.md

Este `PLAN.md` está enlazado con `@AGENTS.md` (raíz del proyecto). El archivo `AGENTS.md` contiene las reglas de **graphify** que deben seguirse durante toda la implementación:

> **Regla clave**: Cuando `graphify-out/graph.json` existe, ejecutar `graphify query "<pregunta>"` ANTES del primer grep, search o lectura de archivo fuente para preguntas de codebase. Poner esta regla en cada prompt de subagente que explore código.

### 11.2 Referencias Arquitecturales Externas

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

## 12. Criterios de Aceptación y Salida

### 12.1 Criterios por Fase

**Fase 0 (Setup)**:
- [ ] `dotnet build` exitoso en todos los proyectos
- [ ] `meson compile` exitoso para nativos
- [ ] CI/CD pipeline funcional
- [ ] CTS runner ejecutando
- [ ] ABI FEXCore/Box64 documentado

**Fase 1 (MVP)**:
- [ ] GL ES 2.0/3.0 triangle + textured quad
- [ ] 60 FPS estable
- [ ] FEXCore integration (hello world)
- [ ] CTS GL ES 2.0: > 80% pass
- [ ] Overhead < 10% vs nativo

**Fase 2 (Compatibilidad Media)**:
- [ ] GL ES 3.1/3.2 completo
- [ ] Vulkan 1.0/1.1 passthrough
- [ ] 5 juegos funcionando (incl. 1 pesado)
- [ ] CTS GL ES 3.0/3.1: > 90% pass
- [ ] Performance ≥ 80% nativo

**Fase 3 (Production Ready)**:
- [ ] Vulkan 1.2/1.3 features
- [ ] 50+ juegos en compat DB
- [ ] Installer + updater funcional
- [ ] Documentación completa
- [ ] CTS completo: > 95% pass
- [ ] Security audit aprobado

### 12.2 Checklist de Integración (Fase 4)

- [ ] Todos los especialistas entregaron deliverables
- [ ] No hay conflictos de scope
- [ ] Todos los tests pasan (CTS, unit, integration)
- [ ] Performance overhead < 5%
- [ ] Documentación completa
- [ ] Security audit aprobado
- [ ] Integración FEXCore funcional

---

## 13. Riesgos y Mitigación

| Riesgo | Probabilidad | Impacto | Mitigación |
|--------|--------------|---------|------------|
| Extensiones Android propietarias (VK_QCOM_*, VK_ARM_*) | Alta | Alto | Fallback DB; priorizar top 20 juegos; documentar limitaciones |
| Sincronización Vulkan explícita | Media | Alto | Timeline semaphores host-side; validar con CTS |
| Shader compilation variance | Media | Media | Pipeline cache persistente; background compilation |
| Memory model differences (Unified vs Discrete) | Alta | Alto | Explicit memory types; `VK_EXT_memory_budget` |
| Driver bugs host GPU | Media | Medio | Workaround database; validation layers obligatorias |
| Integración FEXCore/Box64 inestable | Media | Alto | ABI estable v1.0; tests de integración CI; fallback a Box64 |
| Performance regression | Medio | Medio | Benchmark suite en CI; alertas si overhead > 5% |

---

## 14. Próximos Pasos

1. **Revisar y aprobar** este `PLAN.md` (documento maestro)
2. **Cargar skill**: `skill({ name: "agentic-orchestrator" })`
3. **Configurar entorno de desarrollo**: .NET 10 SDK, Vulkan SDK, Android NDK, meson, cmake, glslang, SPIRV-Tools
4. **Establecer CI/CD**: GitHub Actions con build + tests + CTS
5. **Iniciar Fase 0 (Setup)** con dispatch paralelo de especialistas
6. **Iniciar Fase 1 (MVP)** con dispatch paralelo de especialistas

---

## 15. Nota Importante

> **Este documento es el resultado de la fase de planificación. No se ha creado ninguna línea de código.** La implementación debe seguir estrictamente este plan y las referencias aquí documentadas. Cualquier agente que inicie trabajo debe leer primero `PLAN.md`, luego `requirements-spec.md` y `architecture.md`, y usar `context7` + `graphify` para obtener contexto antes de escribir código.

---

**ID de Sesión**: 20261222T000000Z  
**Última actualización**: 2026-12-22  
**Siguiente revisión**: Tras aprobación del plan y antes de iniciar Fase 0