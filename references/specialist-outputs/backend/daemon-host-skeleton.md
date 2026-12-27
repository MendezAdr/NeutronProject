# T1.4 — Esqueleto del daemon host (renderer)

**Archivo**: `host/renderer/renderer.cpp`  
**Fase**: 1 — ICD Proxy Mínimo  
**Estado**: Implementado y verificado (revisión de código)

## 1. Programa independiente compilable y ejecutable

`renderer.cpp` compila como un ejecutable standalone (`agtl_renderer` vía Meson). Incluye `vulkan/vulkan.h`, `types.h` y `protocol.h` para compartir tipos con el cliente.

## 2. Mensaje de arranque

Al iniciar, imprime a stdout:

```
AGTL Daemon Host v1.0 starting...
```

y hace `fflush(stdout)` para asegurar que el mensaje aparece inmediatamente.

## 3. Bucle principal

Existe una estructura `while (g_running)` que representa el bucle principal del daemon. En este paso está vacía (sin consumo real del ring buffer), pero evita que el proceso termine inmediatamente. Cada iteración duerme 100 ms (`usleep(100000)`) para evitar busy-waiting.

El bucle está preparado para:
- Leer comandos del ring buffer (memfd_create + mmap) — pendiente (T1.5/T1.6).
- Deserializar cada comando (cabecera Opcode | Size | Payload) — pendiente.
- Dispatch al backend Vulkan del host según el Opcode — pendiente.

## 4. Recepción de comandos del ring buffer (stub)

Se incluye `protocol.h` y se declara la intención de consumir el ring buffer. La lógica real de lectura se implementará en T1.5 (consumidor del ring buffer).

## 5. Salida limpia ante SIGTERM

Se instala un manejador de señal para `SIGTERM` que establece `g_running = 0` (variable `volatile sig_atomic_t`). Cuando se recibe SIGTERM, el bucle principal termina, se imprime:

```
AGTL Daemon Host shutting down...
```

y el proceso retorna 0.

## 6. Método de prueba (T1.4)

1. Compilar `agtl_renderer`.
2. Ejecutar `./agtl_renderer`.
3. Verificar:
   - Se imprime `"AGTL Daemon Host v1.0 starting..."`.
   - El proceso no crashea al iniciar.
   - El proceso permanece ejecutando (bucle activo).
4. Enviar `SIGTERM` (`kill -TERM <pid>`).
5. Verificar:
   - Se imprime `"AGTL Daemon Host shutting down..."`.
   - El proceso termina con código de salida 0.

## 7. Limitaciones conocidas (`shortcut`)

- `shortcut: el bucle principal está vacío; no hay lectura real del ring buffer ni consumo de comandos. Se implementara en T1.5/T1.6 (consumidor) y T1.9 (sincronizacion futex/eventfd).`
