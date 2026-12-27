# host/sync/meson.build — Timeline semaphores (C++)
# VK_KHR_timeline_semaphore para sincronización cliente↔servidor.

sync_sources = [
    'sync.cpp',
]

shared_library('agtl_sync', sync_sources,
    dependencies: [vulkan_dep],
    include_directories: [inc_shared, inc_shared_types],
    link_with: [ring_buffer_lib],
    install: true,
)
