# tests/integration/meson.build — Tests de integración cliente↔host
# Prueban ICD proxy → ring buffer → daemon host.
#
# NOTA: icd_proxy.cpp, ring_buffer.cpp, protocol.cpp y types.cpp se compilan
# directamente en los ejecutables de prueba para evitar el link roto de
# vulkan_dep en client/ y shared/ (meson pasa la ruta completa del .so como
# archivo fuente en este entorno rootless RPM; no se puede editar client/,
# host/ ni shared/).

# Rutas relativas desde tests/integration/
AGTL_ICD_PROXY = '../../client/icd_proxy'
AGTL_RING_BUFFER = '../../client/ring_buffer'
AGTL_PROTOCOL = '../../shared/protocol'
AGTL_TYPES = '../../shared/types'

# ---------------------------------------------------------------------------
# Tests de integración (C++): T1.1, T1.2, T1.3, T1.5, T1.6, T1.7, T1.9
# ---------------------------------------------------------------------------
integration_sources = [
    'test_integration.cpp',
    AGTL_ICD_PROXY + '/icd_proxy.cpp',
    AGTL_RING_BUFFER + '/ring_buffer.cpp',
    AGTL_PROTOCOL + '/protocol.cpp',
    AGTL_TYPES + '/types.cpp',
    '../../host/sync/sync.cpp',
]

agtl_test_integration = executable('agtl_test_integration', integration_sources,
    include_directories: [
        inc_shared, inc_shared_types, inc_shared_protocol,
        include_directories(AGTL_ICD_PROXY),
        include_directories(AGTL_RING_BUFFER),
        include_directories('../../host/sync'),
    ],
    install: false,
)

test('agtl integration tests', agtl_test_integration)

# ---------------------------------------------------------------------------
# Prueba end-to-end T1.10: vkcube → ICD proxy → ring buffer → daemon host
# (script de shell envolvente ejecutable por meson test)
# ---------------------------------------------------------------------------
agtl_test_e2e_vkcube = custom_target(
    'agtl_test_e2e_vkcube',
    command: ['bash', '-c',
              'echo "#!/bin/bash" > @OUTPUT@ && echo "exec bash ' +
              meson.current_source_dir() + '/test_e2e_vkcube.sh" >> @OUTPUT@ && chmod +x @OUTPUT@'],
    output: 'run_e2e_vkcube.sh',
    install: false,
)

test('agtl e2e vkcube', agtl_test_e2e_vkcube)
