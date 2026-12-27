# client/icd_proxy/meson.build — libagtl_vulkan_proxy.so
# ICD proxy cargado vía VK_ICD_FILENAMES. Intercepta llamadas Vulkan del cliente.
#
# El ICD se carga con dlopen(): se compilan los .cpp compartidos directamente
# en el .so para que sea autocontenido (sin depender de que otros .so estén
# precargados). Los subdirs de protocol/ring_buffer se procesan después de este.

icd_proxy_sources = [
    'icd_proxy.cpp',
    '../../shared/protocol/protocol.cpp',
    '../ring_buffer/ring_buffer.cpp',
]

inc_client_ring_buffer = include_directories('../ring_buffer')

shared_library('agtl_vulkan_proxy', icd_proxy_sources,
    dependencies: [vulkan_dep],
    include_directories: [inc_shared, inc_shared_types, inc_shared_protocol, inc_client_ring_buffer],
    install: true,
)
