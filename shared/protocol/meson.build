# shared/protocol/meson.build — Definición del protocolo binario
# Formato Opcode | Tamaño | Payload. Versión v1.0.

protocol_sources = [
    'protocol.cpp',
]

shared_library('agtl_protocol', protocol_sources,
    dependencies: [vulkan_dep],
    include_directories: [inc_shared, inc_shared_types],
    install: true,
)
