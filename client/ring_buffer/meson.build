# client/ring_buffer/meson.build — Ring buffer en mmap (C++)
# Productor (cliente) escribe comandos; consumidor (host) los lee.

inc_ring_buffer = include_directories('.')

ring_buffer_sources = [
    'ring_buffer.cpp',
]

ring_buffer_lib = shared_library('agtl_ring_buffer', ring_buffer_sources,
    include_directories: [inc_shared, inc_shared_types, inc_shared_protocol, inc_ring_buffer],
    install: true,
)

# Para que client/icd_proxy y host/renderer puedan incluir ring_buffer.h y enlazar.
ring_buffer_dep = declare_dependency(
    include_directories: inc_ring_buffer,
    link_with: ring_buffer_lib,
)
