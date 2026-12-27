# host/renderer/meson.build — Daemon renderer Vulkan (C++)
# Ejecuta llamadas Vulkan reales contra el driver del host.

renderer_sources = [
    'renderer.cpp',
    '../sync/sync.cpp',
    '../../shared/protocol/protocol.cpp',
]

executable('agtl_renderer', renderer_sources,
    dependencies: [vulkan_dep],
    link_with: [ring_buffer_lib],
    include_directories: [inc_shared, inc_shared_types, inc_shared_protocol, inc_ring_buffer],
    install: true,
)
