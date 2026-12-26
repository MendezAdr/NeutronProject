# Requisitos Mínimos para vkcube — AGTL Fase 0 (T0.5)

**Proyecto**: NeutronProject / AGTL (Android Graphics Translation Layer)  
**Paso**: T0.5 — Crear archivo de requisitos mínimos para vkcube  
**Ubicación**: `tests/vkcube/vkcube-requirements.md` (copia de salida en `references/specialist-outputs/testing/`)  
**Estado**: Borrador inicial (sin código de AGTL escrito aún)

---

## 1. Propósito

Definir los requisitos mínimos de software, hardware y compilación para **vkcube**, la aplicación de prueba de Vulkan (cubo coloreado rotativo) que se usará como app de validación funcional mínima en la **Fase 0 (Setup)** y como app de prueba en la **Fase 1 (ICD Proxy Mínimo)** de AGTL.

vkcube es el demo canónico de Vulkan que renderiza un cubo de colores rotando en una ventana. Sirve como prueba de humo ("smoke test") para verificar que el stack Vulkan del host funciona antes de integrar el ICD proxy de AGTL.

---

## 2. Requisito 1 — Versión mínima de Vulkan

| Campo | Valor |
|-------|-------|
| **Versión mínima de Vulkan** | **Vulkan 1.0** |
| Versión recomendada | Vulkan 1.1 o 1.2 (Mesa anv en Intel HD 530 soporta hasta Vulkan 1.2) |
| Perfil de entrada de AGTL | Vulkan 1.0–1.3 (perfil Android, PLAN.md §2.2) |
| API de host de AGTL | Vulkan 1.3+ (PLAN.md §3.4, ADR-001) |

vkcube funciona sobre **Vulkan 1.0 core** y no requiere funcionalidades de Vulkan 1.1/1.2/1.3 para renderizar el cubo. Cualquier implementación Vulkan 1.0 conformante es suficiente para ejecutar vkcube nativo.

---

## 3. Requisito 2 — Extensiones Vulkan requeridas

### 3.1 Extensiones obligatorias (todas las plataformas)

| Extensión | Propósito |
|-----------|-----------|
| `VK_KHR_surface` | Crear una superficie de presentación abstracta (`VkSurfaceKHR`) |
| `VK_KHR_swapchain` | Cadena de intercambio de imágenes para presentar frames en pantalla |

### 3.2 Extensiones específicas de plataforma (superficie)

Elegir **una** según el sistema y el servidor de ventanas del host:

| Plataforma / Servidor | Extensión de superficie |
|-----------------------|-------------------------|
| Linux + X11 | `VK_KHR_xcb_surface` o `VK_KHR_xlib_surface` |
| Linux + Wayland | `VK_KHR_wayland_surface` |
| Windows | `VK_KHR_win32_surface` |
| macOS | `VK_MVK_macos_surface` |
| Android | `VK_KHR_android_surface` |

### 3.3 Extensiones opcionales pero recomendadas (debug / validación)

| Extensión | Propósito |
|-----------|-----------|
| `VK_EXT_debug_utils` | Etiquetas de depuración y messenger de validation layers |
| `VK_EXT_debug_report` | (Legacy) Reportes de depuración |

### 3.4 Verificación de disponibilidad

Antes de compilar/ejecutar vkcube, confirmar que el driver del host expone las extensiones:

```bash
vulkaninfo --summary | grep -iE "surface|swapchain"
# o
vulkaninfo | grep -E "VK_KHR_surface|VK_KHR_swapchain|VK_KHR_xcb_surface|VK_KHR_wayland_surface"
```

---

## 4. Requisito 3 — Requisitos de hardware

| Campo | Mínimo | Recomendado (host de desarrollo AGTL) |
|-------|--------|---------------------------------------|
| **GPU** | GPU con soporte Vulkan | Intel HD Graphics 530 (Skylake GT2) |
| **Driver Vulkan** | ICD Vulkan conformante | Mesa `anv` (Intel) en Linux |
| **Vulkan del host** | Vulkan 1.0 | Vulkan 1.2+ |
| **Memoria** | 2 GB RAM | 8 GB RAM |
| **Pantalla / Servidor de ventanas** | X11 o Wayland | X11 o Wayland |

### Nota del entorno actual (host de desarrollo)

- GPU detectada: `Intel Corporation Skylake-S GT2 [HD Graphics 530] (rev 06)` — **coincide con el target de PLAN.md §2.2**.
- Arquitectura host: x86-64.
- Se requiere acceso al nodo de renderizado `/dev/dri/renderD*` para crear el dispositivo Vulkan.

---

## 5. Requisito 4 — Comandos de compilación de vkcube desde código fuente

vkcube se distribuye como parte de los **Vulkan Samples** (Khronos Group) o del **Vulkan SDK (LunarG)**. A continuación los comandos canónicos de compilación.

### 5.1 Dependencias de compilación

| Dependencia | Propósito |
|-------------|-----------|
| `Vulkan-Headers` | Cabeceras `vulkan/vulkan.h` |
| `Vulkan-Loader` | Cargador de ICD Vulkan |
| `GLFW` | Creación de ventana y superficie (usado por vkcube) |
| `glm` | Matemáticas de gráficas (proyección, vista, modelo) |
| `CMake` (≥ 3.16) | Sistema de compilación |
| Compilador C++ (gcc/g++ o clang++) | Compilación del código |
| `make` / `ninja` | Construcción |

### 5.2 Pasos de compilación (CMake)

```bash
# 1. Clonar los Vulkan Samples (fuente oficial de vkcube)
git clone https://github.com/KhronosGroup/Vulkan-Samples.git
cd Vulkan-Samples

# 2. Configurar compilación (activar vkcube)
cmake -S . -B build -DBUILD_VKCUBE=ON \
      -DCMAKE_BUILD_TYPE=Release

# 3. Compilar el objetivo vkcube
cmake --build build --target vkcube -j$(nproc)

# 4. El binario resultante se genera en:
#    build/bin/vkcube  (o build/vkcube según la distribución)
```

### 5.3 Alternativa: usar el Vulkan SDK preinstalado

Si el host tiene el Vulkan SDK de LunarG instalado, vkcube puede venir precompilado o compilarse contra el SDK:

```bash
# Variables de entorno del SDK (ajustar rutas)
export VK_SDK_PATH=/usr/local/Vulkan-SDK
export PATH=$VK_SDK_PATH/bin:$PATH

# Compilar vkcube contra el SDK (ejemplo con CMake)
cmake -S demos/vkcube -B build -DVULKAN_SDK=$VK_SDK_PATH
cmake --build build -j$(nproc)
```

> **Nota**: La ruta exacta de los fuentes de vkcube depende de la distribución (Vulkan-Samples repo vs. Vulkan SDK demos). Ajustar las rutas según el origen del código usado.

---

## 6. Requisito 5 — Cómo ejecutar vkcube y verificar el renderizado

### 6.1 Ejecución básica

```bash
# Desde el directorio de compilación
./build/bin/vkcube
```

### 6.2 Ejecución con validation layers (recomendado para pruebas de AGTL)

```bash
# Activar validation layers de Vulkan
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation ./build/bin/vkcube
```

O bien crear el archivo de capa ICD:

```bash
echo VK_LAYER_KHRONOS_validation > /etc/vulkan/icd.d/VkLayer_khronos_validation.json
```

### 6.3 Verificación visual

Tras lanzar vkcube, verificar lo siguiente:

1. **Se abre una ventana** con título relacionado a vkcube / Vulkan.
2. **Se renderiza un cubo** con caras de distintos colores.
3. **El cubo rota** continuamente (animación por tiempo).
4. **No hay cierres inesperados** ni errores de consola críticos.

### 6.4 Verificación de absence de errores de validation layers

Ejecutar con validation layers y confirmar que **no aparecen mensajes `ERROR` ni `WARNING`** relacionados con el uso de la API Vulkan:

```bash
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation ./build/bin/vkcube 2>&1 | grep -iE "error|warning" || echo "SIN ERRORES DE VALIDATION LAYERS"
```

---

## 7. Resultado esperado (criterios de aceptación T0.5)

| # | Criterio | Cómo verificarlo |
|---|----------|------------------|
| T0.5-a | vkcube compila desde fuente sin errores | `cmake --build build --target vkcube` finaliza con código 0 |
| T0.5-b | vkcube ejecuta en el host | `./build/bin/vkcube` arranca y permanece abierto |
| T0.5-c | Ventana abierta y cubo coloreado visible | Inspección visual: ventana con cubo multicolor |
| T0.5-d | El cubo rota | Inspección visual: animación continua del cubo |
| T0.5-d | No hay validation layer errors | Ejecución con `VK_LAYER_KHRONOS_validation`, sin mensajes ERROR/WARNING |

**Paso T0.5 completado** solo cuando los cinco criterios anteriores están verificados (PLAN.md §6, Fase 0, paso 0.5).

---

## 8. Notas sobre el entorno de desarrollo actual

Obtenido en el host de desarrollo (2026-12-26):

```
GPU:    Intel Corporation Skylake-S GT2 [HD Graphics 530] (rev 06)
Compiler: gcc disponible (/usr/bin/gcc)
Faltan: cmake, meson, glslc, vulkaninfo, vkcube (Vulkan SDK no instalado)
```

**Bloqueador potencial para T0.5**: el Vulkan SDK / `vulkaninfo` / `vkcube` no están instalados en el host. Antes de ejecutar la prueba T0.5 es necesario instalar el Vulkan SDK (paquete `vulkan-devel` / `vulkan-tools` / `vulkan-loader` en Arch/CachyOS) y las dependencias de compilación (cmake, glfw, glm). Esto queda fuera del alcance de este documento (es requisito previo del entorno, no del documento de requisitos).

---

## 9. Referencias cruzadas

- `PLAN.md` §6 — Fase 0, paso 0.5 (T0.5) y Gate de Fase 0
- `PLAN.md` §2.2 — Target de hardware (i5-6500 + Intel HD 530 / Mesa anv)
- `PLAN.md` §3.4 — Vulkan como API primaria de host (ADR-001)
- `TEORIA.md` §6.3 — Validation Layers de Vulkan
- `TEORIA.md` §8.2 — Especificación Vulkan 1.3 (Khronos Group)

---

**Fin del documento**
