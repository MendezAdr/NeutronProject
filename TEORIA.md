# TEORIA.md — Diseño Teórico Detallado: Android Graphics Translation Layer (AGTL)

**Proyecto**: NeutronProject  
**Versión**: 1.0  
**Fecha**: 2026-12-22  
**Estado**: Documento teórico — sin código escrito  
**Ubicación**: `/home/adrian/Projects/NeutronProject/TEORIA.md`  
**Enlazado con**: `@PLAN.md` y `@AGENTS.md`  
**Audiencia**: Arquitectos, desarrolladores senior, ingenieros de integración, QA

---

## Tabla de Contenidos

1. [Introducción y Contexto](#1-introduccion-y-contexto)
2. [Diseño Detallado de la Aplicación](#2-diseno-detallado-de-la-aplicacion)
   - 2.1. Modelo Fundamental: Traductor, no Emulador
   - 2.2. Arquitectura por Capas (Vista Lógica)
   - 2.3. Capa de Intercepción (Hook Layer)
   - 2.4. Capa de Traducción (Translation Layer)
   - 2.5. Gestión de Memoria y Recursos
   - 2.6. Pipeline de Shaders
   - 2.7. Sincronización y Semaforos
   - 2.8. Capa de Integración CPU (ARM → x86-64)
   - 2.9. Capa de Host (Vulkan 1.3+ / OpenGL 4.6+)
   - 2.10. Capa de Herramientas y Debug
   - 2.11. Flujo de Datos: Renderizado de un Frame
3. [Problemáticas Técnicas a Afrontar](#3-problematicas-tecnicas-a-afrontar)
   - 3.1. Incompatibilidad de APIs Gráficas
   - 3.2. Diferencias de Modelo de Memoria
   - 3.3. Sincronización Explícita vs Implícita
   - 3.4. Extensiones Propietarias de Android
   - 3.5. Formatos de Textura y Buffer
   - 3.6. Ciclo de Vida de Superficies (Surface Lifecycle)
   - 3.7. Comandos Multi-hilo
   - 3.8. Quirks de Drivers de Host GPU
   - 3.9. Overhead de Traducción
   - 3.10. Diferencias ARM vs x86-64 (ABI, Syscalls, Excepciones)
4. [Integración con Otras Aplicaciones](#4-integracion-con-otras-aplicaciones)
   - 4.1. Integración con Waydroid
   - 4.2. Integración con Anbox y Otros Contenedores Android
   - 4.3. Arquitectura de Acople (Coupling Points)
5. [Integración con Traductores ARM → X86-64](#5-integracion-con-traductores-arm-a-x86-64)
   - 5.1. FEXCore: Traducción de Instrucciones ARM64
   - 5.2. Box64: Traducción de Llamadas de Sistema y Librerías
   - 5.3. Thunk Layer: Puente de Syscalls Gráficos
   - 5.4. Compartición de Memoria Guest ↔ Host
   - 5.5. Manejo de Excepciones y Señales
   - 5.6. Caché JIT/AOT de Código Traducido
   - 5.7. ABI Estable v1.0
6. [Modo Depuración y Pruebas](#6-mododepuracion-y-pruebas)
   - 6.1. Niveles de Logging y Trazado
   - 6.2. API Tracer (tipo apitrace / RenderDoc)
   - 6.3. Validation Layers de Vulkan
   - 6.4. Capture de Frames con RenderDoc
   - 6.5. Información de Depuración en Shaders
   - 6.6. Profiling de Rendimiento
   - 6.7. CTS (Conformance Test Suite)
   - 6.8. Tests Unitarios y de Integración
   - 6.9. Aislamiento de Fallos (Crash Isolation)
   - 6.10. Variables de Entorno para Depuración
   - 6.11. Checklist de Depuración
7. [Glosario Técnico](#7-glosario-tecnico)
8. [Referencias Bibliográficas y Externas](#8-referencias)

---

## 1. Introducción y Contexto

### 1.1 Qué es AGTL

**AGTL (Android Graphics Translation Layer)** es una capa de software que se interpone entre una aplicación Android (que emite llamadas a OpenGL ES o Vulkan) y las APIs gráficas nativas de un ordenador PC (Vulkan, OpenGL o DirectX). Su propósito es **traducir** cada llamada gráfica generada en el entorno Android a su equivalente en el PC, sin emular hardware de GPU.

### 1.2 Analogía con Wine/Proton/DXVK

AGTL sigue exactamente el mismo principio que **Wine** (traduce llamadas de API de Windows a Unix), **DXVK** (traduce Direct3D 9/10/11 a Vulkan) y **VKD3D** (traduce Direct3D 12 a Vulkan). Ninguno de ellos "emula" Windows ni la GPU; simplemente reenvían, adaptan y traducen llamadas de una API a otra.

| Proyecto | Dirección | Qué traduce |
|----------|-----------|-------------|
| Wine | Win32 API → Unix/Linux API | Llamadas de sistema, DLLs, GUI |
| DXVK | Direct3D 9/10/11 → Vulkan | Llamadas gráficas de juegos Windows |
| VKD3D-Proton | Direct3D 12 → Vulkan | Llamadas gráficas modernas |
| ANGLE | OpenGL ES → Vulkan/D3D/Metal | Llamadas gráficas móviles/web |
| **AGTL** | **OpenGL ES / Vulkan Android → Vulkan/OpenGL PC** | **Llamadas gráficas de Android** |

### 1.3 Objetivo Técnico

Permitir que aplicaciones y videojuegos nativos de Android (incluidos títulos exigentes como *Call of Duty Mobile*, *Genshin Impact* o *Arknights Endfield*) se ejecuten en un PC x86-64 aprovechando la GPU real del ordenador, con una penalización de rendimiento inferior al 5% en llamadas gráficas respecto a una aplicación nativa de PC.

---

## 2. Diseño Detallado de la Aplicación

### 2.1. Modelo Fundamental: Traductor, no Emulador

Este es el principio rector de todo el diseño:

| Aspecto | Emulador (lo que NO somos) | Traductor (lo que SOMOS) |
|---------|---------------------------|--------------------------|
| GPU | Software rasterizer (SwiftShader) que simula hardware | Pasa comandos directamente a la GPU real del host |
| CPU | Emula instrucciones ARM una a una (lento) | Traduce instrucciones en bloque mediante JIT (FEXCore/Box64) |
| Sistema | Ejecuta un Android completo dentro de una VM | Intercepta solo llamadas gráficas del proceso Android |
| Rendimiento | 10-30% del nativo | 80-95% del nativo en gráficos |

**Regla de diseño**: Bajo ninguna circunstancia se usará un software rasterizer como path principal de producción. SwiftShader solo se permite como fallback de desarrollo/debug.

### 2.2. Arquitectura por Capas (Vista Lógica)

El sistema se organiza en 5 capas apiladas. Cada capa expone una interfaz bien definida a la siguiente y no conoce los detalles internos de las capas no adyacentes.

```
┌─────────────────────────────────────────────────────────────┐
│ CAPA 0: APLICACIÓN ANDROID                                  │
│ (OpenGL ES 2.0-3.2, Vulkan 1.0-1.3, EGL, JNI, AHardwareBuffer)│
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ CAPA 1: INTERCEPTACIÓN (Hook Layer)                         │
│ libagtl_egl.so, libagtl_gles.so, libagtl_vulkan.so          │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ CAPA 2: TRADUCCIÓN (Translation Layer)                      │
│ GL ES → Vulkan | GL ES → GL | Vulkan → Vulkan | Shaders    │
│ Memory & Resource Translation                                │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ CAPA 3: HOST GRAPHICS (Native PC)                           │
│ Vulkan 1.3+ (primario) | OpenGL 4.6+ (fallback) | DX12     │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ CAPA 4: CPU BRIDGE (FEXCore / Box64 ABI)                    │
│ Thunk table | Shared memory | Exception handling             │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│ CAPA 5: HERRAMIENTAS (Tracer, Profiler, Compat DB, Config) │
└─────────────────────────────────────────────────────────────┘
```

### 2.3. Capa de Intercepción (Hook Layer)

#### 2.3.1. Mecanismo de Intercepción

En Linux, la intercepción se logra mediante **`LD_PRELOAD`**: se cargan las librerías de AGTL antes que las librerías gráficas originales de Android (`libEGL.so`, `libGLESv2.so`, `libvulkan.so`). Dentro de estas librerías wrappers:

- **EGL**: Se interceptan `eglGetProcAddress`, `eglMakeCurrent`, `eglSwapBuffers`, `eglCreateWindowSurface`, etc.
- **OpenGL ES**: Se sobreescribe la **dispatch table** (tabla de punteros a funciones) de `libGLESv2.so` / `libGLESv3.so` para redirigir cada llamada `gl*` a la función de traducción correspondiente en AGTL.
- **Vulkan**: Se intercepta `vkGetInstanceProcAddr` para devolver punteros a funciones wrapper de AGTL en lugar de las del driver Vulkan del host. Esto permite capturar `vkCreateInstance`, `vkCreateDevice`, `vkCmdDraw*`, `vkQueueSubmit`, `vkQueuePresentKHR`, etc.

En Windows, el mecanismo equivalente sería inyección de DLL o `SetWindowsHookEx`, aunque la plataforma primaria es Linux.

#### 2.3.2. Componentes de la Capa 1

| Componente | Función | Tecnología |
|------------|---------|------------|
| `libagtl_egl.so` | Wrapper de `libEGL.so` Android | `dlsym(RTLD_NEXT)`, `LD_PRELOAD` |
| `libagtl_gles.so` | Wrapper de `libGLESv2/3.so` | Override de dispatch table |
| `libagtl_vulkan.so` | Wrapper de `libvulkan.so` | Interceptación de `vkGetInstanceProcAddr` |
| `SurfaceBridge` | Convierte `ANativeWindow` en superficie de host | X11, Wayland, Win32 |

#### 2.3.3. ¿Qué NO se modifica?

La aplicación Android original **no se modifica**. No se recompila el APK, no se inyecta código en el proceso de la app más allá de las librerías wrappers, y no se requiere acceso root al dispositivo Android (en entornos de emulación/contenedor como Waydroid, se opera desde el host).

### 2.4. Capa de Traducción (Translation Layer)

Esta es el corazón de AGTL. Recibe llamadas interceptadas de la Capa 1 y genera llamadas equivalentes a la API de host (Capa 3).

#### 2.4.1. Traducción OpenGL ES → Vulkan (estilo ANGLE)

OpenGL ES es una API **implícita de estado**: el programador llama a `glEnable`, `glBindBuffer`, `glDrawArrays`, y el driver mantiene el estado global. Vulkan es **explícita**: el programador debe crear pipelines, descripciones de enlaces, comandos, y grabarlos en command buffers.

La traducción debe:

1. **Rastrear el estado OpenGL ES**: Mantener una copia del estado actual (buffers vinculados, texturas activas, programas de shader, estado de mezcla, profundidad, etc.) mediante "dirty bits" (bits sucios) que indican qué cambió desde el último dibujo.
2. **Traducir estados a objetos Vulkan**: Cada cambio de estado en OpenGL ES puede implicar crear o actualizar un `VkPipeline`, `VkDescriptorSet`, `VkBuffer`, `VkImage`, etc.
3. **Grabar command buffers**: Las llamadas `glDrawArrays`, `glDrawElements`, `glDispatchCompute` se traducen a `vkCmdDraw`, `vkCmdDrawIndexed`, `vkCmdDispatch` grabadas en un `VkCommandBuffer`.

#### 2.4.2. Traducción OpenGL ES → OpenGL Desktop (estilo Zink)

Para sistemas donde Vulkan no está disponible o para debugging, existe un backend secundario que traduce OpenGL ES a OpenGL 4.6+ de escritorio. Es menos eficiente pero más sencillo de implementar y útil para validar la lógica de traducción independiente del backend Vulkan.

#### 2.4.3. Traducción Vulkan Android → Vulkan PC (Passthrough + Fixup)

Cuando la aplicación Android ya usa Vulkan nativamente, la mayoría de llamadas pueden pasarse directamente (passthrough). Sin embargo, existen diferencias:

| Extensión Android | Equivalente en Host | Acción |
|-------------------|---------------------|--------|
| `VK_ANDROID_external_memory_android_hardware_buffer` | `VK_EXT_external_memory_dma_buf` (Linux) / `VK_KHR_external_memory_win32` (Windows) | Fixup: mapear handles de memoria |
| `VK_ANDROID_native_buffer` | `VK_KHR_swapchain` + superficie de plataforma | Fixup: negociar formato del buffer |
| `VK_GOOGLE_display_timing` | `VK_EXT_present_timing` (si disponible) | Fallback: timing por software |
| `VK_QCOM_*` / `VK_ARM_*` | No existe equivalente directo | Emulación parcial o fallback documentado |

### 2.5. Gestión de Memoria y Recursos

#### 2.5.1. AHardwareBuffer ↔ dmabuf / VkImage

Android utiliza `AHardwareBuffer` (antes conocido como gralloc) para compartir memoria gráfica entre procesos (por ejemplo, entre la app y el compositor de superficie). En Linux/PC, el equivalente es **dmabuf** (DMA buffer file descriptors).

La traducción debe:
- Convertir un `AHardwareBuffer` Android en un `VkImage` del host asociado a un dmabuf exportado.
- Mantener una tabla de mapeo de identificadores de buffer Android a identificadores de objeto Vulkan del host.
- Gestionar el ciclo de vida: cuando Android libera un `AHardwareBuffer`, AGTL debe liberar el `VkImage` y `VkDeviceMemory` correspondientes.

#### 2.5.2. Tabla de Mapeo de Formatos

Android define decenas de formatos de textura y buffer (RGBA8888, BGRA8888, YUV 420, etc.). Cada uno debe mapearse a un `VkFormat` equivalente en el host. Existen casos donde no hay equivalente exacto, requiriendo conversión de formato o fallback.

#### 2.5.3. EGLImageKHR

`EGLImageKHR` es un mecanismo de Android para compartir imágenes entre EGL y otros componentes (cámara, video, GPU). Se traduce a `VkImage` + `VkImageView` en el host, manteniendo la asociación con la memoria subyacente.

### 2.6. Pipeline de Shaders

Android usa **ESSL (OpenGL ES Shading Language)**. El PC usa **SPIR-V** (intermediate representation de Vulkan) o **GLSL** (OpenGL desktop).

El pipeline de traducción de shaders es:

```
ESSL/GLSL (Android) → glslang (parser) → SPIR-V (IR) → SPIRV-Tools (optimizador) → VkPipeline (host) → Caché persistente
```

1. **glslang**: Parsea el código ESSL/GLSL y genera SPIR-V.
2. **SPIRV-Tools**: Optimiza el SPIR-V y valida su corrección.
3. **Host Driver**: El driver Vulkan del PC compila el SPIR-V a código máquina de GPU.
4. **Pipeline Cache**: Los pipelines compilados se serializan en disco para evitar recompilar el mismo shader en futuras ejecuciones. Objetivo: hit rate > 90%.

### 2.7. Sincronización y Semaforos

OpenGL ES utiliza sincronización **implícita** (el driver gestiona dependencias). Vulkan utiliza sincronización **explícita** (el programador debe usar `VkSemaphore`, `VkFence`, `VkEvent`, barrieras).

AGTL debe:
- Traducir `eglWaitGL`, `eglWaitNative`, `eglSync` a `VkSemaphore` y `VkFence` del host.
- Implementar **timeline semaphores** (Vulkan 1.2+) para coordinar entre múltiples colas y hilos.
- Insertar barrieras de memoria y de imagen automáticamente cuando detecte dependencias implícitas de OpenGL ES.

### 2.8. Capa de Integración CPU (ARM → x86-64)

AGTL no traduce instrucciones de CPU por sí misma; esa tarea la delegan a traductores especializados (FEXCore, Box64). AGTL proporciona la **interfaz ABI** para que esos traductores puedan llamar a las funciones gráficas de AGTL desde código ARM traducido.

#### 2.8.1. Thunk Table (Tabla de Trampolines)

Una tabla de punteros a funciones que expone las operaciones gráficas críticas:

```c
// Concepto (sin código de implementación)
struct AGTL_ThunkTable {
    int (*eglMakeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
    int (*vkQueuePresentKHR)(VkQueue, const VkPresentInfoKHR*);
    void* (*guestToHostPointer)(void* guestPtr, uint32_t* size);
    // ...
};
```

Cuando código ARM traducido por FEXCore/Box64 necesita hacer una llamada gráfica, salta a través de esta tabla hacia el código x86-64 de AGTL.

#### 2.8.2. Shared Memory Bridge

El espacio de direcciones de ARM (guest) y x86-64 (host) son diferentes. AGTL debe proporcionar funciones para convertir punteros de guest a host y viceversa, generalmente a través de una región de memoria compartida mapeada en ambos espacios.

#### 2.8.3. Manejo de Excepciones

ARM y x86-64 tienen modelos de excepción y señales diferentes. Una excepción en código ARM traducido debe traducirse a una señal equivalente en x86-64 (por ejemplo, SIGSEGV) y viceversa, para que el manejo de errores de la aplicación Android funcione correctamente.

### 2.9. Capa de Host (Vulkan 1.3+ / OpenGL 4.6+)

Esta capa envía los comandos ya traducidos a la GPU real del ordenador.

- **Vulkan 1.3+**: API primaria. Ofrece control explícito, bajo overhead, y es el estándar de facto para capas de traducción (DXVK, VKD3D, ANGLE Vulkan backend).
- **OpenGL 4.6+**: Fallback para sistemas sin Vulkan o para depuración.
- **DirectX 12**: Opcional, solo Windows, para compatibilidad futura.

### 2.10. Capa de Herramientas y Debug

Herramientas transversales que observan (sin modificar) el funcionamiento de las otras capas:

- **API Tracer**: Registra cada llamada GLES/Vulkan con sus parámetros, para reproducción offline.
- **Performance Profiler**: Mide draw calls por frame, tiempo CPU/GPU, uso de VRAM, latencia de compilación de shaders.
- **Compatibility Database**: Base de datos SQLite con perfiles por juego/app y workarounds conocidos.
- **Config UI**: Interfaz de usuario para seleccionar backend, activar/desactivar extensiones, configurar logging.

### 2.11. Flujo de Datos: Renderizado de un Frame

```
1. App Android llama glDrawArrays(mode, first, count)
   │
   ▼
2. Hook Layer intercepta la llamada (libagtl_gles.so)
   │   - Verifica estado actual (dirty bits)
   │   - Valida parámetros
   │
   ▼
3. Translation Layer procesa:
   │   - Actualiza objetos Vulkan (buffers, textures, pipelines)
   │   - Compila shaders si es necesario (ESSL → SPIR-V → VkPipeline)
   │   - Graba vkCmdDraw en command buffer
   │
   ▼
4. Host Graphics ejecuta:
   │   - vkQueueSubmit (envía comandos a la GPU)
   │   - GPU ejecuta el dibujo
   │
   ▼
5. Presentación:
   │   - vkQueuePresentKHR (muestra el frame en pantalla)
   │   - Frame pacing / vsync
   │
   ▼
6. Retorno a la app (código de éxito/fallo)
```

---

## 3. Problemáticas Técnicas a Afrontar

### 3.1. Incompatibilidad de APIs Gráficas

OpenGL ES y Vulkan tienen modelos de programación radicalmente diferentes. OpenGL ES es state-based e implícito; Vulkan es object-based e explícito. La traducción requiere reconstruir el estado implícito de OpenGL ES en objetos explícitos de Vulkan en tiempo de ejecución, lo que introduce complejidad y posible overhead.

### 3.2. Diferencias de Modelo de Memoria

Android a menudo usa **memoria unificada** (CPU y GPU comparten la misma memoria física, típicamente en dispositivos móviles). Los PC de escritorio suelen tener **memoria discreta** (GPU con su propia VRAM). Esto afecta a:
- Cómo se asignan y se acceden a los buffers.
- La necesidad de copias explícitas entre memoria de sistema y VRAM.
- El uso de `VK_EXT_memory_budget` para consultar límites de memoria del host.

### 3.3. Sincronización Explícita vs Implícita

OpenGL ES asume que el driver gestiona la sincronización. En Vulkan, si no se usan semáforos y barreras correctamente, se pueden producir race conditions, corrupción de frames o cuelgues de la GPU. AGTL debe insertar sincronización automática donde OpenGL ES la daba por sentada.

### 3.4. Extensiones Propietarias de Android

Fabricantes de chips (Qualcomm, ARM, MediaTek, Samsung) definen extensiones Vulkan propietarias (`VK_QCOM_*`, `VK_ARM_*`, etc.) que no existen en PC. AGTL debe:
- Detectar qué extensiones usa la aplicación.
- Proporcionar emulación parcial cuando sea posible.
- Tener una **base de datos de workarounds** por juego para las extensiones críticas que no se pueden emular.

### 3.5. Formatos de Textura y Buffer

Android define más de 60 formatos de `AHardwareBuffer` y texturas OpenGL ES. No todos tienen equivalente directo en `VkFormat`. Se requiere una tabla de mapeo exhaustiva y estrategias de fallback (convertir formato, usar formato compatible más cercano, o rechazar con error claro).

### 3.6. Ciclo de Vida de Superficies (Surface Lifecycle)

En Android, una `ANativeWindow` puede ser destruida y recreada (rotación de pantalla, cambio de tamaño, pausa/reanudación de la app). AGTL debe recrear la `VkSurfaceKHR` del host, reasignar swapchains y reasociar recursos sin perder el estado de la aplicación.

### 3.7. Comandos Multi-hilo

Las aplicaciones Android modernas graban comandos gráficos desde múltiples hilos simultáneamente. Vulkan requiere sincronización explícita entre command buffers. AGTL debe usar command pools por hilo y barreras adecuadas para evitar corrupción.

### 3.8. Quirks de Drivers de Host GPU

Cada driver de GPU (NVIDIA, AMD, Intel, Mesa) tiene comportamientos ligeramente diferentes y bugs propios. AGTL necesita:
- Validation layers obligatorias en debug.
- Una base de datos de workarounds por GPU/driver.
- Pruebas extensivas en múltiples configuraciones de hardware.

### 3.9. Overhead de Traducción

Cada llamada gráfica traducida tiene un costo CPU. El objetivo es mantener este overhead bajo el 5%. Técnicas para lograrlo:
- Caché de pipelines y shaders.
- Batching de llamadas similares.
- Minimizar conversiones de formato y memoria en el camino crítico.

### 3.10. Diferencias ARM vs x86-64 (ABI, Syscalls, Excepciones)

| Aspecto | ARM64 (Guest) | x86-64 (Host) | Implicación para AGTL |
|---------|---------------|---------------|----------------------|
| Calling Convention | AAPCS64 | System V AMD64 ABI | Thunks deben convertir registros y stack |
| Syscall Numbers | Diferentes | Diferentes | Box64 traduce syscalls; AGTL expone thunks gráficos |
| Endianness | Little-endian | Little-endian | Compatible, sin conversión |
| Registros | 31 registros de propósito general | 16 registros de propósito general | Asignación de registros diferente en JIT |
| Excepciones | Señales ARM | Señales UNIX/x86 | Mapeo de señales entre guest y host |

---

## 4. Integración con Otras Aplicaciones

### 4.1. Integración con Waydroid

**Waydroid** es un contenedor Android para Linux que utiliza LXC, binder y sockets Wayland para ejecutar Android en el escritorio. Los gráficos de Waydroid se renderizan dentro del contenedor y se comparten con el compositor del host mediante dmabuf.

#### 4.1.1. Arquitectura de Integración

```
┌─────────────────────────────────────────────────────────────┐
│                   HOST (PC Linux)                           │
│  ┌─────────────────┐    ┌───────────────────────────────┐   │
│  │  App de Usuario │    │  Waydroid Container           │   │
│  │  (AGTL Host)    │    │  (Android + libagtl_*.so)     │   │
│  │                 │    │  ┌─────────────────────────┐  │   │
│  │  Vulkan 1.3+    │◄───┤  │ OpenGL ES / Vulkan      │  │   │
│  │  GPU Driver     │    │  │ libagtl_gles.so (LD_PRELOAD)│ │   │
│  └─────────────────┘    │  └─────────────────────────┘  │   │
│                         └──────────────┬──────────────────┘   │
│                                        │ dmabuf / Wayland socket│
└────────────────────────────────────────┴──────────────────────┘
```

#### 4.1.2. Puntos de Acople con Waydroid

1. **Intercepción dentro del contenedor**: Las librerías `libagtl_*.so` se cargan con `LD_PRELOAD` dentro del contenedor Waydroid, interceptando llamadas GLES/Vulkan de las apps Android.
2. **Compartición de buffers dmabuf**: Waydroid ya comparte buffers gráficos con el host mediante dmabuf. AGTL puede importar esos dmabuf como `VkImage` en el host sin copias innecesarias.
3. **Surface Bridge**: Waydroid expone superficies mediante Wayland. AGTL crea una `VkSurfaceKHR` en el host que consume esos buffers.
4. **Acceso a GPU del host**: El contenedor Waydroid necesita acceso al nodo de renderizado (`/dev/dri/renderD128`) para crear dispositivos Vulkan en el host.

#### 4.1.3. Consideraciones Específicas

- **Modo rootless vs rootful**: Waydroid rootful tiene acceso directo al GPU del host; rootless puede requerir configuración adicional de permisos en `/dev/dri/*`.
- **Namespace de red y montajes**: AGTL no necesita acceso de red, pero sí necesita ver los dispositivos de renderizado del host.
- **Coordinación con el compositor de Waydroid**: El frame presentado por AGTL en el host debe sincronizarse con el compositor de Waydroid para evitar tearing.

### 4.2. Integración con Anbox y Otros Contenedores Android

Anbox usa un enfoque similar basado en contenedores Linux con binder y ashmem. La integración sería análoga a Waydroid:
- LD_PRELOAD de `libagtl_*.so` dentro del contenedor Anbox.
- Compartición de gralloc/ashmem convertidos a dmabuf/Vulkan.
- Surface bridge a través del socket de Anbox.

### 4.3. Arquitectura de Acople (Coupling Points)

Para integrar AGTL con cualquier otra aplicación o contenedor, se requieren estos **puntos de acople**:

| Punto de Acople | Descripción | Responsabilidad |
|-----------------|-------------|-----------------|
| **GL Entry Points** | Interceptar `gl*` y `egl*` | La app contenedora carga `libagtl_gles.so` |
| **Vulkan Entry Points** | Interceptar `vk*` | La app contenedora carga `libagtl_vulkan.so` |
| **Surface Handle** | Proveer `ANativeWindow` o equivalente | El contenedor pasa el handle de ventana a AGTL |
| **dmabuf Export/Import** | Compartir file descriptors de memoria | El contenedor exporta dmabuf; AGTL lo importa como `VkImage` |
| **Presentation Callback** | Notificar cuándo presentar un frame | AGTL llama al callback del contenedor tras `vkQueuePresent` |

---

## 5. Integración con Traductores ARM → X86-64

AGTL no traduce instrucciones de CPU. Para ejecutar binarios ARM de Android en x86-64, se necesita un traductor de CPU externo. AGTL se integra con ellos a través de su **CPU Bridge**.

### 5.1. FEXCore: Traducción de Instrucciones ARM64

**FEXCore** es un traductor JIT de instrucciones ARM64 a x86-64. Ejecuta código ARM nativo traduciéndolo en bloques a instrucciones x86-64 en tiempo de ejecución.

- **Rol en AGTL**: Ejecuta el código de la aplicación Android (lógica de juego, física, IA) traducido a x86-64.
- **Integración con AGTL**: Cuando el código ARM traducido necesita hacer una llamada gráfica, salta a través del **thunk table** de AGTL hacia el código x86-64 de la capa de traducción.

### 5.2. Box64: Traducción de Llamadas de Sistema y Librerías

**Box64** traduce llamadas de sistema y librerías compartidas de Linux ARM64 a Linux x86-64. Es complementario a FEXCore (FEXCore traduce instrucciones, Box64 traduce interfaz con el sistema operativo).

- **Rol en AGTL**: Traduce llamadas al sistema operativo (archivos, red, memoria, sockets) del entorno Android ARM al host Linux x86-64.
- **Integración con AGTL**: Box64 puede redirigir llamadas `dlopen`/`dlsym` hacia las librerías wrappers de AGTL, permitiendo que la app Android cargue `libagtl_gles.so` como si fuera una librería nativa ARM.

### 5.3. Thunk Layer: Puente de Syscalls Gráficos

La capa de puentes (thunks) de AGTL define el contrato entre el mundo ARM y el mundo x86-64 para operaciones gráficas:

```
Código ARM (guest) ──► Thunk Table ──► Código x86-64 de AGTL ──► Vulkan Host
```

Los thunks son pequeños fragmentos de ensamblador o C que:
1. Reciben argumentos en registros ARM (AAPCS64).
2. Los reorganizan para la convención x86-64 (System V AMD64 ABI).
3. Llaman a la función de traducción correspondiente en AGTL.
4. Reciben el valor de retorno y lo reorganizan de vuelta al formato ARM.

### 5.4. Compartición de Memoria Guest ↔ Host

El espacio de direcciones virtuales de ARM y x86-64 son independientes. AGTL debe proveer:

- **GuestToHostPointer**: Convierte un puntero válido en el espacio ARM a su equivalente en el espacio x86-64, generalmente a través de una región de memoria compartida (`mmap` compartido o `memfd`).
- **HostToGuestPointer**: Operación inversa para callbacks o datos que el host debe devolver al guest.

Esta memoria compartida es fundamental para pasar datos de vértices, texturas uniformes y comandos entre el código ARM traducido y la capa de traducción gráfica.

### 5.5. Manejo de Excepciones y Señales

| Situación | Guest (ARM) | Host (x86-64) | Traducción requerida |
|-----------|-------------|---------------|---------------------|
| División por cero | SIGFPE | SIGFPE | Mapeo directo |
| Acceso a memoria inválida | SIGSEGV | SIGSEGV | Mapeo directo |
| Excepción de punto flotante | SIGFPE | SIGFPE | Mapeo directo |
| Llamada al sistema ilegal | SIGSYS | SIGSYS | Mapeo directo |

AGTL debe registrar manejadores de señales que traduzcan el contexto de ejecución ARM al contexto x86-64 y viceversa, para que los bloques `try/catch` o manejadores de señales de la aplicación Android funcionen correctamente.

### 5.6. Caché JIT/AOT de Código Traducido

FEXCore y Box64 mantienen cachés de código ARM traducido a x86-64. AGTL no gestiona este caché directamente, pero debe:
- Ser consciente de que el código gráfico del guest puede ser regenerado en cualquier momento (invalidando cachés internas de AGTL si dependen de direcciones de código).
- Proporcionar hooks para invalidar cachés de traducción gráfica cuando el código guest cambie.

### 5.7. ABI Estable v1.0

Desde Fase 1, AGTL define una **ABI estable** (Application Binary Interface) para el CPU Bridge. Esto garantiza que futuras versiones de FEXCore o Box64 puedan integrarse sin modificar AGTL, y viceversa. La ABI incluye:
- Firma de la tabla de thunks.
- Convención de llamada para funciones gráficas.
- Formato de punteros compartidos.
- Números de versión para compatibilidad hacia adelante y atrás.

---

## 6. Modo Depuración y Pruebas

### 6.1. Niveles de Logging y Trazado

AGTL implementa un sistema de logging jerárquico con niveles configurables en tiempo de ejecución:

| Nivel | Descripción | Uso típico |
|-------|-------------|------------|
| **ERROR** | Errores críticos que impiden el funcionamiento | Producción y debug |
| **WARN** | Advertencias de comportamiento inesperado pero recuperable | Producción y debug |
| **INFO** | Eventos normales de inicio, configuración, cambios de estado | Debug general |
| **DEBUG** | Información detallada de traducción de llamadas individuales | Depuración activa |
| **TRACE** | Traza completa de cada llamada GLES/Vulkan con parámetros | Depuración profunda de problemas específicos |

Las variables de entorno para controlar el logging:
- `AGTL_LOG_LEVEL=ERROR|WARN|INFO|DEBUG|TRACE`
- `AGTL_LOG_FILE=/ruta/al/archivo.log` (si no se especifica, stderr)

### 6.2. API Tracer (tipo apitrace / RenderDoc)

AGTL incluye un **API Tracer** que registra cada llamada gráfica interceptada con:
- Nombre de la función.
- Todos los parámetros y sus valores.
- Identificador del hilo que llamó.
- Marca de tiempo.
- Valor de retorno.

Esto permite:
- Reproducir un frame problemático offline sin necesidad de la aplicación original.
- Comparar llamadas entre una ejecución exitosa y una fallida.
- Generar archivos de traza compatibles con herramientas existentes (formato tipo apitrace).

### 6.3. Validation Layers de Vulkan

En modo debug, AGTL activa obligatoriamente las **validation layers** de Vulkan (`VK_LAYER_KHRONOS_validation`). Estas capas:
- Validan el uso correcto de la API Vulkan por parte de AGTL.
- Detectan uso de memoria inválido, barreras faltantes, estados inconsistentes.
- Emite mensajes de error descriptivos que ayudan a localizar bugs en la lógica de traducción.

### 6.4. Capture de Frames con RenderDoc

AGTL puede integrarse con **RenderDoc** para capturar frames individuales:
- El usuario selecciona un frame para capturar.
- AGTL detiene la presentación y exporta el estado completo de Vulkan (command buffers, pipelines, descriptores, recursos de memoria).
- RenderDoc permite inspeccionar visualmente el frame, modificar estados y volver a ejecutar comandos para aislar el origen de un bug gráfico.

### 6.5. Información de Depuración en Shaders

Durante la compilación de shaders (ESSL → SPIR-V), AGTL preserva:
- Información de depuración (nombres de variables, números de línea).
- Mapeo de instrucciones SPIR-V de vuelta al código ESSL original.
- Esto permite que, si un shader produce resultados incorrectos, el desarrollador pueda identificar qué línea de código GLSL/ESSL generó la instrucción problemática.

### 6.6. Profiling de Rendimiento

AGTL expone métricas de rendimiento en tiempo real:

| Métrica | Descripción | Umbral de alerta |
|---------|-------------|------------------|
| Draw calls por frame | Número de comandos de dibujo traducidos | > 5000 puede indicar ineficiencia |
| Tiempo CPU por frame | Tiempo dedicado a traducción | > 2ms puede ser cuello de botella |
| Tiempo GPU por frame | Tiempo de ejecución en la GPU del host | Comparado con nativo |
| Uso de VRAM | Memoria de video consumida | > 1.2x del uso nativo |
| Latencia de compilación de shaders | Tiempo ESSL → SPIR-V → pipeline | > 10ms por pipeline |
| Pipeline cache hit rate | Porcentaje de pipelines reutilizados desde caché | < 90% indica problema de caché |

Estas métricas se muestran en la **Config UI** y se pueden exportar a archivos CSV para análisis posterior.

### 6.7. CTS (Conformance Test Suite)

AGTL se valida contra los **CTS de Khronos**:
- **OpenGL ES CTS**: Pruebas de conformidad para OpenGL ES 2.0, 3.0, 3.1, 3.2.
- **Vulkan CTS**: Pruebas de conformidad para Vulkan 1.0, 1.1, 1.2, 1.3.

Objetivos de aprobación:
- Fase 1 (MVP): CTS OpenGL ES 2.0 > 80% pass.
- Fase 2: CTS OpenGL ES 3.0/3.1 > 90% pass.
- Fase 3: CTS completo (GL ES 2.0-3.2 + Vulkan 1.0-1.3) > 95% pass.

### 6.8. Tests Unitarios y de Integración

- **Tests unitarios (xUnit)**: Prueban la lógica de traducción aislada (mapeo de formatos, conversión de estados, generación de pipelines).
- **Tests de integración**: Prueban la interacción entre capas (hook → translation → host) con aplicaciones de prueba simples (triángulo, texto, compute shader).
- **Tests de integración FEXCore/Box64**: Verifican que el código ARM traducido puede llamar correctamente a las funciones gráficas de AGTL a través de la tabla de thunks.

### 6.9. Aislamiento de Fallos (Crash Isolation)

Para evitar que un error en la traducción gráfica cuelgue todo el sistema:
- Los componentes críticos de traducción se ejecutan en el mismo proceso que la app, pero con límites estrictos (try/catch en cada frontera de llamada).
- En modo debug, AGTL puede ejecutar la capa de traducción en un proceso separado, comunicándose mediante IPC (shared memory + sockets), de modo que un crash en la traducción no afecte a la aplicación original.
- Se implementan **fallbacks seguros**: si una traducción específica falla, AGTL puede omitir esa operación o usar un camino alternativo en lugar de abortar.

### 6.10. Variables de Entorno para Depuración

| Variable | Valores | Efecto |
|----------|---------|--------|
| `AGTL_DEBUG` | `1` / `0` | Activa modo debug completo |
| `AGTL_LOG_LEVEL` | `ERROR`/`WARN`/`INFO`/`DEBUG`/`TRACE` | Nivel de detalle de logs |
| `AGTL_BACKEND` | `vulkan` / `opengl` | Fuerza backend de host |
| `AGTL_DISABLE_CACHE` | `1` / `0` | Desactiva pipeline cache (útil para depurar shaders) |
| `AGTL_FORCE_FALLBACK` | `1` / `0` | Fuerza fallback a OpenGL aunque haya Vulkan |
| `AGTL_TRACE_FILE` | Ruta de archivo | Destino del API tracer |

### 6.11. Checklist de Depuración

Antes de reportar un bug gráfico, verificar:

- [ ] ¿El problema ocurre también con el backend OpenGL (forzado por `AGTL_BACKEND=opengl`)?
- [ ] ¿Las validation layers de Vulkan reportan algún error?
- [ ] ¿Se puede reproducir con un caso de prueba mínimo (triángulo, quad con textura)?
- [ ] ¿El API tracer muestra la secuencia completa de llamadas antes del fallo?
- [ ] ¿El frame capturado con RenderDoc muestra dónde se rompe el renderizado?
- [ ] ¿El problema es específico de una GPU/driver en particular?
- [ ] ¿El CTS correspondiente falla en la misma operación?
- [ ] ¿El overhead de CPU es aceptable (< 5ms por frame en traducción)?

---

## 7. Nota importante para el desarrollador principal (perfil web / C#)

Si vienes de desarrollo web y backend con C# / Entity Framework, y tu conocimiento de C++ es muy básico, **este proyecto está diseñado para que no tengas que escribir el core en C++ tú solo**.

### ¿Qué necesitas saber de C++ para participar?

No necesitas ser un experto en C++ para dirigir o validar este proyecto. Sin embargo, estos son los conceptos mínimos que irás encontrando en los documentos de los especialistas:

| Concepto | Analogía en C# / web | Qué significa en AGTL |
|----------|----------------------|----------------------|
| **Puntero (`*`)** | Referencia (`ref`) o objeto | Una dirección de memoria donde vive un dato (ej. una textura de Vulkan) |
| **Referencia (`&`)** | Similar a pasar por referencia | Una forma de referirse a un objeto sin copiarlo |
| **`struct`** | Clase ligera / `record` | Un bloque de datos en memoria (ej. `VkBuffer`, `VkImage`) |
| **`#include`** | `using` o `import` | Traer definiciones de otras librerías (Vulkan, OpenGL) |
| **`extern "C"`** | P/Invoke o DllImport | Decirle a C++ que use la convención de llamada de C para interoperar con otros lenguajes |
| **`malloc` / `free`** | `new` / `delete` (o GC en C#) | Reservar y liberar memoria manualmente. En C# el GC lo hace por ti; en C++ tú eres responsable. |
| **Header (`.h`)** | Archivo de interfaz / contrato | Declara qué funciones existen sin decir cómo funcionan |
| **Implementación (`.cpp`)** | Archivo de lógica / servicio | Contiene el código real de las funciones |

### ¿Quién escribe qué?

| Parte del sistema | Lenguaje | ¿Tú lo escribes? | ¿Quién lo escribe? |
|-------------------|----------|------------------|--------------------|
| Hooks (`libagtl_gles.so`, etc.) | C++ | **No** | `lowlevel-specialist` |
| Traducción GL ES → Vulkan | C++ | **No** | `backend-specialist` |
| Shaders (ESSL → SPIR-V) | C++ | **No** | `ai-specialist` + `backend-specialist` |
| Thunks ARM ↔ x86 | C++ | **No** | `lowlevel-specialist` |
| UI de configuración | C# (opcional) | **Sí, si quieres** | Tú o `frontend-specialist` |
| Pruebas y validación | C# / Python / scripts | **Sí, si quieres** | Tú o `testing-specialist` |

### Tu rol real en este proyecto

Tu trabajo principal no es escribir C++ bajo nivel. Es:

1. **Definir requisitos**: Qué juegos deben correr, qué rendimiento esperas, qué plataformas soportar.
2. **Revisar diseños**: Los especialistas te entregarán documentos de diseño. Tú los lees, preguntas y apruebas (o pides cambios).
3. **Probar**: Ejecutar las herramientas, reportar bugs, validar que los juegos funcionan.
4. **Herramientas en C# (opcional)**: Si quieres, puedes construir la Config UI, el profiler o la base de datos de compatibilidad en C#, que es donde te sientes cómodo.

### Si quieres aprender C++ progresivamente

Los especialistas entregarán documentación paso a paso explicando cada pieza del core en lenguaje llano, diseñada para alguien que viene de C#. No hay presión de dominar C++ antes de empezar. El proyecto avanza por fases, y cada fase tiene sus propios gate de revisión donde tú puedes detener el avance si algo no está claro.

---

## 8. Glosario Técnico

| Término | Definición |
|---------|------------|
| **AGTL** | Android Graphics Translation Layer. Capa de traducción de APIs gráficas Android → PC. |
| **Translation Layer** | Capa que convierte llamadas de una API gráfica a otra sin emular hardware. |
| **Passthrough** | Reenvío directo de llamadas compatibles entre APIs (ej. Vulkan → Vulkan sin cambios). |
| **Fixup** | Corrección de diferencias semánticas entre APIs (ej. extensiones Android sin equivalente en PC). |
| **Thunk** | Pequeño fragmento de código que adapta convenciones de llamada entre arquitecturas (ARM ↔ x86-64). |
| **Pipeline Cache** | Almacenamiento persistente de pipelines gráficos compilados para evitar recompilación. |
| **AHardwareBuffer** | Buffer nativo de Android para compartir memoria gráfica entre procesos (equivalente a dmabuf). |
| **CTS** | Conformance Test Suite. Conjunto de pruebas de conformidad de Khronos para OpenGL ES y Vulkan. |
| **LD_PRELOAD** | Mecanismo de Linux para cargar librerías compartidas antes que otras, permitiendo interceptar símbolos. |
| **Dispatch Table** | Tabla de punteros a funciones usada por OpenGL ES para dispatchar llamadas `gl*`. |
| **ESSL** | OpenGL ES Shading Language. Lenguaje de shaders de OpenGL ES. |
| **SPIR-V** | Intermediate representation binaria usada por Vulkan y OpenGL para shaders. |
| **dmabuf** | DMA Buffer file descriptor. Mecanismo de Linux para compartir memoria entre dispositivos y procesos. |
| **FEXCore** | Traductor JIT de instrucciones ARM64 a x86-64. |
| **Box64** | Traductor de llamadas de sistema y librerías Linux ARM64 a x86-64. |
| **Waydroid** | Contenedor Android para Linux que ejecuta Android en el escritorio mediante LXC y Wayland. |

---

## 8. Referencias Bibliográficas y Externas

### 8.1. Proyectos de Referencia Arquitectural

| Proyecto | Relevancia | Documentación |
|----------|------------|---------------|
| **ANGLE** | Arquitectura de traducción OpenGL ES → Vulkan/D3D/Metal | https://github.com/google/angle |
| **DXVK** | Patrón maduro de traducción Direct3D → Vulkan | https://github.com/valvesoftware/dxvk |
| **VKD3D-Proton** | Traducción Direct3D 12 → Vulkan (complejidad similar) | https://github.com/HansKristian-Work/vkd3d-proton |
| **Wine** | Arquitectura de traducción de API + loader de DLL | https://wiki.winehq.org/ |
| **Zink (Mesa)** | OpenGL → Vulkan mediante controlador Gallium | https://docs.mesa3d.org/drivers/zink.html |
| **VirGL/Venus** | Traducción de streams de comandos Virtio-GPU | https://gitlab.freedesktop.org/virgl/virglrenderer |
| **SwiftShader** | CPU software rasterizer (referencia SOLO, no producción) | https://swiftshader.googlesource.com/ |

### 8.2. Especificaciones Estándar

| Especificación | Organización | Relevancia |
|----------------|--------------|------------|
| Vulkan 1.3 Specification | Khronos Group | API gráfica de host primaria |
| OpenGL ES 3.2 Specification | Khronos Group | API de entrada principal |
| EGL 1.5 Specification | Khronos Group | Gestión de superficies y contextos |
| SPIR-V Specification | Khronos Group | Intermediate representation de shaders |

### 8.3. Documentos Internos del Proyecto

| Documento | Contenido | Ubicación |
|-----------|-----------|-----------|
| `PLAN.md` | Plan maestro consolidado (este proyecto) | Raíz de NeutronProject |
| `requirements-spec.md` | Especificación de requisitos funcionales y no funcionales | `references/` |
| `architecture.md` | Diseño de arquitectura por capas | `references/` |
| `implementation-plan.md` | Plan de implementación por fases con tareas | `references/` |
| `agent-assignments.md` | Asignaciones de especialistas agentic-orchestrator | `references/` |
| `AGENTS.md` | Reglas de graphify y navegación del conocimiento | Raíz de NeutronProject |

---

**FIN DEL DOCUMENTO TEORÉTICO**

> **Nota**: Este documento es puramente teórico y de diseño. No contiene código fuente. Toda implementación debe basarse en este documento, en `PLAN.md`, y en las especificaciones de las librerías consultadas mediante `context7` y validadas con `graphify` antes de escribir cualquier código.