# tests/unit/meson.build — Tests unitarios C++
# Prueban funciones individuales: serializador, ring buffer, mapeo de formatos.

test_unit_sources = [
    'test_unit.cpp',
]

agtl_test_unit = executable('agtl_test_unit', test_unit_sources,
    include_directories: [inc_shared, inc_shared_types, inc_shared_protocol],
    install: false,
)

test('agtl unit tests', agtl_test_unit)
