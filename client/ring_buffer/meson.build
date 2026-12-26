# client/ring_buffer/meson.build — Ring buffer en mmap (C++)
# Productor (cliente) escribe comandos; consumidor (host) los lee.

ring_buffer_sources = [
    'ring_buffer.cpp',
]

shared_library('agtl_ring_buffer', ring_buffer_sources,
    include_directories: [inc_shared, inc_shared_types],
    install: true,
)
