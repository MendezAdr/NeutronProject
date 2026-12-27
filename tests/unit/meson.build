# tests/unit/meson.build — Tests unitarios C++
# Compilan protocol.cpp y types.cpp directamente en el ejecutable de prueba
# para evitar el link roto de vulkan_dep en shared/protocol (meson pasa la
# ruta completa del .so como archivo fuente en este entorno rootless).
# protocol.cpp solo usa <vulkan/vulkan.h> (tipos), no símbolos de libvulkan.

test_unit_sources = [
    'test_unit.cpp',
    meson.current_source_dir() + '/../../shared/protocol/protocol.cpp',
    meson.current_source_dir() + '/../../shared/types/types.cpp',
]

agtl_test_unit = executable('agtl_test_unit', test_unit_sources,
    include_directories: [inc_shared, inc_shared_types, inc_shared_protocol],
    install: false,
)

test('agtl unit tests', agtl_test_unit)
