# host/renderer/meson.build — Daemon renderer Vulkan (C++)
# Ejecuta llamadas Vulkan reales contra el driver del host.

renderer_sources = [
    'renderer.cpp',
]

executable('agtl_renderer', renderer_sources,
    dependencies: [vulkan_dep],
    include_directories: [inc_shared, inc_shared_types],
    install: true,
)
