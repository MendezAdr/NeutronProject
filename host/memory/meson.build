# host/memory/meson.build — dma-buf + external memory fd (C++)
# VK_KHR_external_memory_fd + SCM_RIGHTS para zero-copy.

memory_sources = [
    'memory.cpp',
]

shared_library('agtl_memory', memory_sources,
    dependencies: [vulkan_dep],
    include_directories: [inc_shared, inc_shared_types],
    install: true,
)
