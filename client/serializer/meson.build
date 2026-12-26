# client/serializer/meson.build — Serializador binario desde vk.xml (C++)
# Formato Opcode | Tamaño | Payload, autogenerado desde vk.xml.

serializer_sources = [
    'serializer.cpp',
]

shared_library('agtl_serializer', serializer_sources,
    dependencies: [vulkan_dep],
    include_directories: [inc_shared, inc_shared_types, inc_shared_protocol],
    install: true,
)
