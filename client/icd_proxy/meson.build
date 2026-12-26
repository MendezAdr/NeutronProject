# client/icd_proxy/meson.build — libagtl_vulkan_proxy.so
# ICD proxy cargado vía VK_ICD_FILENAMES. Intercepta llamadas Vulkan del cliente.

icd_proxy_sources = [
    'icd_proxy.cpp',
]

shared_library('agtl_vulkan_proxy', icd_proxy_sources,
    dependencies: [vulkan_dep],
    include_directories: [inc_shared, inc_shared_types],
    install: true,
)
