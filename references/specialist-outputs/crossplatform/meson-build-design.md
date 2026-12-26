# meson-build-design.md — Diseño del Build System (T0.2)

**Proyecto**: AGTL (Android Graphics Translation Layer)  
**Especialista**: crossplatform-specialist  
**Fase**: 0 — Setup  
**Paso**: T0.2 — Configurar build system con meson.build  
**Ubicación**: `/home/adrian/Projects/NeutronProject/meson.build`  
**Fecha**: 2026-12-26

---

## 1. Resumen

El `meson.build` raíz configura un proyecto C++ mínimo con Meson >= 1.3 que compila
todos los componentes de Fase 0 como bibliotecas compartidas y ejecutables stub,
listos para que los especialistas de backend, lowlevel y ai vayan reemplazando
los stubs por implementación real.

## 2. Estructura del archivo

### 2.1 Definición del proyecto (`project()`)

```meson
project('agtl', 'cpp',
  version: '1.0.0',
  meson_version: '>=1.3',
  license: 'MIT',
  default_options: [
    'cpp_std=c++17',
    'buildtype=debugoptimized',
    'warning_level=3',
  ],
)
```

- Lenguaje: C++
- Versión mínima de Meson: 1.3
- Estándar C++: 17
- Tipo de build: debugoptimized

### 2.2 Dependencias del sistema

```meson
vulkan_dep = dependency('vulkan')
glslang_dep = dependency('glslang')
```

- `vulkan`: Vulkan Loader + headers (vía pkg-config)
- `glslang`: glslang shader frontend (vía pkg-config)

Ambas dependencias son obligatorias (`required: true` por defecto). Si no se
encuentran, `meson setup` falla con un mensaje claro.

### 2.3 Directorios de include compartidos

```meson
inc_shared          = include_directories('shared')
inc_shared_types    = include_directories('shared/types')
inc_shared_protocol = include_directories('shared/protocol')
```

Se pasan a cada subdirectorio mediante `subdir()` para evitar rutas absolutas
y duplicación.

### 2.4 Subdirectorios por componente

```meson
subdir('client/icd_proxy')
subdir('client/ring_buffer')
subdir('client/serializer')
subdir('host/renderer')
subdir('host/memory')
subdir('host/sync')
subdir('shared/protocol')
subdir('shared/types')
subdir('tests/unit')
subdir('tests/integration')
```

Cada subdirectorio contiene su propio `meson.build` que define su(s) target(s).

## 3. Targets compilados

| Componente | Target | Tipo | Dependencias |
|------------|--------|------|--------------|
| client/icd_proxy | libagtl_vulkan_proxy.so | shared_library | vulkan |
| client/ring_buffer | libagtl_ring_buffer.so | shared_library | — |
| client/serializer | libagtl_serializer.so | shared_library | vulkan |
| host/renderer | agtl_renderer | executable | vulkan |
| host/memory | libagtl_memory.so | shared_library | vulkan |
| host/sync | libagtl_sync.so | shared_library | vulkan |
| shared/protocol | libagtl_protocol.so | shared_library | — |
| shared/types | libagtl_types.so | shared_library | — |
| tests/unit | agtl_test_unit | executable | — |
| tests/integration | agtl_test_integration | executable | vulkan |

Los targets de tests incluyen `test(...)` para ejecutarlos con `meson test`.

## 4. Stubs de código fuente

Como los directorios de componentes están vacíos (Fase 0: sin código escrito),
cada `meson.build` referencia un archivo `.cpp` stub mínimo que compila y
enlaza correctamente. Los stubs incluyen solo los headers compartidos
(`types.h`, `protocol.h`) y Vulkan donde procede, sin lógica real de traducción.

Los stubs serán reemplazados por los especialistas en fases posteriores
sin tocar el `meson.build` raíz (salvo añadir nuevos archivos fuente).

## 5. Headers compartidos creados

- `shared/types/types.h` — tipos comunes (`Handle`, `Opcode`) en namespace `agtl`
- `shared/protocol/protocol.h` — `CommandHeader` (opcode + size) para el protocolo binario

## 6. Método de prueba (T0.2)

```bash
meson setup build && meson compile -C build
meson test -C build
```

Resultado esperado: 0 errores, 10 targets, 2 tests pasando.

## 7. Notas de portabilidad

- En Fedora/RHEL: `gcc-c++` provee g++; `vulkan-devel`, `glslang-devel`,
  `spirv-tools-devel` proveen headers/libs C++.
- En Arch/CachyOS: `gcc` incluye g++; `vulkan-devel`, `glslang`,
  `spirv-tools` proveen todo lo necesario.
- El `meson.build` usa `dependency('vulkan')` y `dependency('glslang')`
  (nombres estándar de pkg-config), que funcionan en ambas distros.
