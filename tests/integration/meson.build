# tests/integration/meson.build — Tests de integración cliente↔host
# Prueban ICD proxy → ring buffer → daemon host.

test_integration_sources = [
    'test_integration.cpp',
]

agtl_test_integration = executable('agtl_test_integration', test_integration_sources,
    dependencies: [vulkan_dep],
    include_directories: [inc_shared, inc_shared_types, inc_shared_protocol],
    install: false,
)

test('agtl integration tests', agtl_test_integration)
