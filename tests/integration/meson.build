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

# Prueba end-to-end T1.10: vkcube → ICD proxy → ring buffer → daemon host
test('agtl e2e vkcube', 'test_e2e_vkcube.sh', workflow: 'standalone')
