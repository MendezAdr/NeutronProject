# T1.5 + T1.6 + T1.9 — Ring buffer mmap + futex (lowlevel-specialist)

## Archivos escritos

| Archivo | Contenido |
|---------|-----------|
| `client/ring_buffer/ring_buffer.h` | `RingHeader` (64 B, atomics `write_index`/`read_index` + `capacity`), `AGTL_RING_INFO_DEFAULT`, API `agtl_ring_*` (incl. `publish`/`connect`) y aliases del contrato con backend-specialist |
| `client/ring_buffer/ring_buffer.cpp` | `memfd_create("agtl_ring", MFD_CLOEXEC)` + `ftruncate` + `mmap(MAP_SHARED)`, `export_fd` / `attach` / `detach` / `publish` / `connect`, `write` / `read` SPSC, `agtl_ring_signal_consumer` (futex wake) |
| `client/ring_buffer/meson.build` | expone `inc_ring_buffer`, `ring_buffer_lib`, `ring_buffer_dep` |
| `host/sync/sync.h` | declaraciones futex del consumidor/productor |
| `host/sync/sync.cpp` | `FUTEX_WAIT_PRIVATE` / `FUTEX_WAKE_PRIVATE` vía `syscall(SYS_futex, ...)`: `wait_data`, `wait_consumer`, `wait_space`, `signal_producer` + stub existente de timeline semaphore |
| `host/renderer/renderer.cpp` | consumidor: `agtl_ring_connect(path)` (argv[1], `AGTL_RING_PATH` o `/tmp/agtl_ring.info`), fallback a fd numerico/`AGTL_RING_FD`, `wait_data(100)` con timeout, `read` + `opcode_to_string()`, `SIGTERM`/`SIGINT` limpios |
| `host/renderer/meson.build` | enlaza `ring_buffer_lib`, compila `sync.cpp` + `protocol.cpp` |

## Contrato para backend-specialist (`icd_proxy.cpp`)

En `client/ring_buffer/ring_buffer.h`, namespace `agtl`:
- `int agtl_ring_export_fd()` — llamar una vez para crear el memfd y obtener el fd a pasar al host.
- `bool agtl_ring_publish(const char* path = AGTL_RING_INFO_DEFAULT)` — escribe `"<pid> <fd>\n"` de forma atomica (tmp+rename) para que el daemon en otro proceso conecte sin heredar fds.
- `bool ring_buffer_write(const uint8_t* data, uint32_t size)` (alias inline de `agtl_ring_write`) — `data` es la trama **completa** `Opcode(1) | Size(4 LE) | Payload` generada con `write_frame_header()`; `size` incluye la cabecera de 5 bytes y se valida `Size == size - 5`.
- `void ring_buffer_signal_consumer()` (alias inline de `agtl_ring_signal_consumer`) — futex wake tras la escritura.
- `bool ring_buffer_read(uint8_t* out, uint32_t cap, uint32_t& out_size)` (alias inline de `agtl_ring_read`) — `out_size` recibe el total de bytes de la trama (`5 + size`).

`client/icd_proxy/meson.build` (fuera de este scope) debe añadir `ring_buffer_dep` a `include_directories`/`link_with` (o `dependencies: [..., ring_buffer_dep]`).

## Diseño

- Capacidad por defecto: 1 MiB (potencia de 2), `RingHeader` de 64 B alineado; `used = w - r` (uint32 wrap-safe), `pos = index & (capacity - 1)`; tramas que cruzan el final se copian en dos `memcpy`.
- SPSC: productor carga `read_index` con `acquire`, escribe bytes, publica `write_index` con `release` y despierta futex sobre `write_index`. Consumidor carga `write_index` con `acquire`, lee, publica `read_index` con `release` y despierta futex sobre `read_index`. `static_assert` garantiza atomics lock-free de 4 bytes.
- `agtl_ring_write` copia `size` bytes tal cual (sin anadir 5 bytes de cabecera) tras validar `size >= 5`, `size <= capacity` y `Size(LE) == size - 5`.
- `agtl_ring_read` valida `size <= capacity - 5` y `5 + size <= used` antes de avanzar; si el buffer `out` es pequeño devuelve `false` sin consumir la trama y reporta `out_size` necesario.
- `agtl_ring_connect` abre `/proc/<pid>/fd/<fd>`, mapea con `MAP_SHARED` y cierra el fd local; el mapeo y los futex sobre el header sobreviven al cierre del fd (verificado en el arnés C11).
- Sin busy-wait: `FUTEX_WAIT_PRIVATE` con `expected` = valor leído antes del wait (evita lost wakeup vía EAGAIN del kernel); timeout relativo de 100 ms por defecto para que SIGTERM no bloquee el daemon. `timeout_ms == 0` convierte la espera en non-blocking.
- `shortcut: futex privado asume cliente y host comparten el mismo mapping MAP_SHARED (memfd / SCM_RIGHTS), no FUTEX_SHARED namespaces; suficiente para Fase 1, migrar a eventfd si se requiere separación de namespaces de contenedores.`

## Verificación realizada en este sandbox

**No hay compilador C++ (`g++`/`clang++` ausentes, sin `/usr/include/c++`) ni headers de Vulkan; el código C++ NO ha sido compilado aquí.**

Sí se verificaron los primitivos del kernel con un arnés C11 (`_Atomic uint32_t`, mismo layout y orden de memoria) en `/tmp/opencode/ring_futex_probe.c`:
```
gcc -std=c11 -O2 -Wall -Wextra -o ring_futex_probe ring_futex_probe.c && timeout 30 ./ring_futex_probe
```
Resultado: `memfd_create + MAP_SHARED + FUTEX_PRIVATE cross-process: PASS` (1000 tramas de 21 B en un ring de 64 B entre dos procesos, orden preservado, wrap-around y wake/wait sin deadlock).

Segundo arnés C11 `/tmp/opencode/ring_publish_probe.c`:
```
gcc -std=c11 -O2 -Wall -Wextra -o ring_publish_probe ring_publish_probe.c && timeout 30 ./ring_publish_probe
```
Resultado: `publish/connect /proc/<pid>/fd + close-before-futex: PASS` (200 tramas entre dos procesos tras abrir `/proc/<pid>/fd/<fd>` y cerrar el fd inmediatamente despues del mmap).

Sintaxis de `client/ring_buffer/meson.build` y `host/renderer/meson.build` validada con `mparser.Parser`.

## Pruebas en Arch/CachyOS (pendientes de ejecutar por el usuario)

Prerrequisitos: `sudo pacman -S gcc meson ninja vulkan-devel glslang` (o `.opencode/setup.sh`).

### 1. Compilar el proyecto
```bash
cd /home/adrian/Projects/NeutronProject
meson setup build --wipe
meson compile -C build
```

### 2. Test unitario SPSC entre procesos (wrap-around, orden, wait_data/wait_space)
Guardar como `/tmp/opencode/test_ring.cpp`:
```cpp
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
#include "ring_buffer.h"

int main() {
    const int fd = agtl::agtl_ring_export_fd();
    assert(fd >= 0);
    const uint32_t cap = agtl::agtl_ring_capacity();
    assert(cap == agtl::kRingDefaultCapacity);

    pid_t pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        assert(agtl::agtl_ring_attach(fd));
        std::vector<uint8_t> frame(cap);
        for (uint32_t seq = 0; seq < 50000; ++seq) {
            while (!agtl::agtl_ring_wait_data(1000)) {}
            uint32_t got = 0;
            assert(agtl::agtl_ring_read(frame.data(), cap, got));
            assert(frame[0] == 0x03);
            uint32_t payload = 0;
            std::memcpy(&payload, frame.data() + 5, 4);
            assert(payload == seq);
            agtl::agtl_ring_signal_producer();
        }
        _exit(0);
    }

    std::vector<uint8_t> frame(5 + 16, 0);
    frame[0] = 0x03;
    frame[1] = 16; frame[2] = 0; frame[3] = 0; frame[4] = 0;
    for (uint32_t seq = 0; seq < 50000; ++seq) {
        std::memcpy(frame.data() + 5, &seq, 4);
        for (;;) {
            if (agtl::ring_buffer_write(frame.data(), static_cast<uint32_t>(frame.size()))) {
                agtl::ring_buffer_signal_consumer();
                break;
            }
            agtl::agtl_ring_wait_space(static_cast<uint32_t>(frame.size()), 1000);
        }
    }
    int status = 0;
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    agtl::agtl_ring_detach();
    std::puts("ring buffer SPSC + futex: PASS");
    return 0;
}
```
```bash
g++ -std=c++17 -Wall -Wextra -Iclient/ring_buffer -Ishared/types \
    $(pkg-config --cflags vulkan) \
    /tmp/opencode/test_ring.cpp \
    client/ring_buffer/ring_buffer.cpp host/sync/sync.cpp \
    -o /tmp/opencode/test_ring
/tmp/opencode/test_ring
```

### 3. Integración daemon (`agtl_renderer` ← publish/connect + futex + SIGTERM)
```bash
python3 - <<'PY'
import ctypes, mmap, os, signal, struct, subprocess, time
fd = os.memfd_create("agtl_ring", flags=os.MFD_CLOEXEC)
CAP = 1 << 20
os.ftruncate(fd, 64 + CAP)
mem = mmap.mmap(fd, 64 + CAP)
struct.pack_into("<II", mem, 0, 0, 0)   # write_index, read_index
struct.pack_into("<I", mem, 8, CAP)     # capacity
with open("/tmp/agtl_ring.info", "w") as f:
    f.write(f"{os.getpid()} {fd}\n")    # agtl_ring_publish
proc = subprocess.Popen(["build/host/renderer/agtl_renderer"])
libc = ctypes.CDLL(None, use_errno=True)
addr = ctypes.addressof(ctypes.c_char.from_buffer(mem))
def wake(offset):
    libc.syscall(202, addr + offset, 129, 1, None, None, 0)  # SYS_futex, FUTEX_WAKE_PRIVATE
frame = struct.pack("<BI", 0x03, 4) + b"\x01\x02\x03\x04"
mem[64:64 + len(frame)] = frame
struct.pack_into("<I", mem, 0, 64 + len(frame))
wake(0)
time.sleep(0.2)
proc.send_signal(signal.SIGTERM)
assert proc.wait(timeout=3) == 0, "daemon no salio limpiamente"
mem.close(); os.close(fd); os.unlink("/tmp/agtl_ring.info")
print("renderer integracion + SIGTERM: PASS (espera [AGTL] opcode=VK_QUEUE_SUBMIT size=4)")
PY
```
Nota: el daemon tambien acepta una ruta en `argv[1]` o `AGTL_RING_PATH`; si se pasa un fd numerico (o `AGTL_RING_FD`), usa `agtl_ring_attach` como fallback y el fd debe heredarse sin `FD_CLOEXEC` (`fcntl(fd, F_SETFD, 0)`) antes del `exec`.
