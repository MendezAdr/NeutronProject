# meson.build — AGTL (Android Graphics Translation Layer)
# Build system: Meson >= 1.3, C++
#
# Usage:
#   meson setup build && meson compile -C build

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

# ---------------------------------------------------------------------------
# Dependencias del sistema
# ---------------------------------------------------------------------------
vulkan_dep = dependency('vulkan')
glslang_dep = dependency('glslang')

# ---------------------------------------------------------------------------
# Directorios de include compartidos
# ---------------------------------------------------------------------------
inc_shared = include_directories('shared')
inc_shared_types = include_directories('shared/types')
inc_shared_protocol = include_directories('shared/protocol')

# ---------------------------------------------------------------------------
# Subdirectorios por componente
# ---------------------------------------------------------------------------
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
