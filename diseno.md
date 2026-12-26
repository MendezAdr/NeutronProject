📋 Resumen Técnico para Agente de Planificación

1. Objetivo Principal del Proyecto

Construir un entorno de comunicación gráfica traducida (sin emulación de GPU) en espacio de usuario para Linux, basado en Vulkan. El propósito inicial es crear un protocolo de transporte y serialización ultrarrápido entre un proceso cliente (aplicación) y un proceso servidor (renderer nativo en el host), para en fases posteriores acoplarlo a Waydroid y añadir ABI thunking (ARM64 ↔ x86-64) sin penalizar el rendimiento gráfico.

2. Restricciones y Hardware de Referencia

• Hardware objetivo de desarrollo: CPU Intel Core i5-6500 (4 núcleos / 4 hilos) con gráficos integrados Intel HD 530 (driver Mesa anv en Linux).
• Cuello de botella crítico: Ancho de banda de memoria compartida (arquitectura IMR de PC frente a TBDR móvil) y ciclos de CPU limitados.
• Regla de diseño: Zero-copy estricto para datos pesados y mínima intervención del kernel en la ruta crítica de renderizado.

3. Arquitectura del Sistema (4 Capas Desacopladas)

1. Frontend / Interceptación (Guest ICD): Biblioteca compartida (libvulkan_proxy.so) cargada mediante VK_ICD_FILENAMES que intercepta las llamadas Vulkan de la aplicación.
1. Serialización y Transporte IPC (Ruta Rápida):
   • Comandos: Ring Buffer en memoria compartida (memfd_create + mmap) sincronizado con operaciones atómicas y futex/eventfd (evitando sockets para flujos de comandos).
   • Formato de datos: Flujo binario plano y alineado (Opcode | Tamaño | Payload), con aplanamiento (flattening) de cadenas de punteros pNext de Vulkan.
1. Gestión de Memoria Compartida (Zero-Copy):
   • Texturas, Vertex Buffers y VkDeviceMemory asignados en el host con VK_KHR_external_memory_fd y compartidos una única vez al cliente mediante dma-buf sobre un socket UNIX (SCM_RIGHTS).
   • Sincronización sin bloqueos entre cliente y servidor usando VK_KHR_timeline_semaphore.
1. Backend / Renderer Host (Daemon Nativo): Proceso nativo x86-64 que consume el ring buffer, traduce perfiles/extensiones móviles si es necesario y ejecuta las llamadas reales contra el driver Vulkan del host (anv / Mesa), presentando directo en Wayland/X11.

1. Fases y Hitos a Planificar (Roadmap Secuencial)

• Fase 1 (Base local x86-64): Implementar el ICD proxy mínimo y validar la interceptación de vkCreateInstance, vkCreateDevice y vkQueueSubmit con una app de prueba (vkcube).
• Fase 2 (IPC y Serialización): Separar cliente y servidor usando el ring buffer en mmap y el serializador binario plano (incluyendo generación automática de código desde vk.xml).
• Fase 3 (Zero-Copy y Presentación): Integrar intercambio de memoria física con dma-buf, sincronización con Timeline Semaphores y presentación de Swapchain en el host.
• Fase 4 (Acoplamiento Android / ARM64): Integrar con el HAL de Gralloc de Waydroid, añadir device spoofing (reportar perfil móvil moderno) y conectar una capa de ABI thunking (ARM64 → x86-64) en la frontera de la API.

5. Stack Tecnológico y Referencias de Ingeniería

• Lenguajes recomendados: C / C++ (o Rust) para bajo overhead y control directo de memoria/atómicos.
• APIs y Primitivas del Sistema: Vulkan API (vk.xml para generación de código), Linux memfd_create, mmap, futex/eventfd, dma-buf, UNIX Domain Sockets (SCM_RIGHTS), Wayland/DRM.
• Proyectos de referencia a estudiar: Virglrenderer / Venus (serialización Vulkan y memoria externa), GFXStream (API forwarding para Android), ANGLE (traducción GLES → Vulkan) y FEX-Emu (diseño de thunks ABI).
