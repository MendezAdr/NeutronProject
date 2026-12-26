# setup-sh-arch-notes.md — Notas de setup.sh para Arch/CachyOS (T0.4)

**Proyecto**: AGTL (Android Graphics Translation Layer)  
**Especialista**: crossplatform-specialist  
**Fase**: 0 — Setup  
**Paso**: T0.4 — Actualizar .opencode/setup.sh para Arch/CachyOS  
**Ubicación**: `/home/adrian/Projects/NeutronProject/.opencode/setup.sh`  
**Fecha**: 2026-12-26

---

## 1. Resumen

El script `.opencode/setup.sh` ya incluye soporte para Arch Linux / CachyOS
vía el gestor de paquetes `pacman`. No se requirieron cambios estructurales;
se verificó que la rama `pacman` cubre todos los requisitos de T0.4.

## 2. Paquetes obligatorios (pacman)

La rama `pacman) ` del `case` instala:

```
git, gcc, meson, cmake, vulkan-devel, glslang, spirv-tools, ninja
```

| Paquete | Rol | Notas Arch |
|---------|-----|------------|
| git | Control de versiones | repositorio oficial |
| gcc | Compilador C/C++ | incluye g++ (no hay paquete gcc-c++ separado en Arch) |
| meson | Build system | >= 1.3 en repositorios actuales |
| cmake | Build system alternativo | requisito del plan |
| vulkan-devel | Headers + .pc de Vulkan | provee vulkan.pc para `dependency('vulkan')` |
| glslang | Shader frontend (ESSL → SPIR-V) | en Arch incluye headers/libs C++ (a diferencia de Fedora) |
| spirv-tools | Optimizador SPIR-V | en Arch incluye herramientas CLI |
| ninja | Backend de Meson | recomendado por Meson |

## 3. Paquetes opcionales

```bash
OPTIONAL_TOOLS=(dotnet clang ninja renderdoc apitrace valgrind ccache android-ndk)
```

- `dotnet`: opcional, solo para herramientas de usuario en C# (.NET 10+). El script avisa si falta pero no falla.
- `android-ndk`: opcional, solo para Fase 2+ (FEXCore/Box64). El script avisa que no es necesario para Fase 0/1.
- `clang`, `renderdoc`, `apitrace`, `valgrind`, `ccache`: útiles pero no bloqueantes.

Todos los opcionales se instalan con `|| log_warn` para que no bloqueen el script si faltan.

## 4. Detección de Arch/CachyOS

```bash
if command -v pacman &>/dev/null; then
    PKG_MGR="pacman"
fi
```

La detección ocurre antes del `case`, y la rama `pacman` se selecciona para
`arch`, `manjaro`, `cachyos`, etc. (cualquier distro con `pacman` en PATH).

## 5. Creación de directorios

`create_project_dirs()` crea:

```
references/specialist-outputs/{backend,frontend,testing,security,lowlevel,gamedev,ai,crossplatform}
graphify-out
tests/{unit,integration,cts}
```

Los directorios `client/`, `host/`, `shared/` ya existen en el repositorio
(creados en T0.1), por lo que no se recrean aquí.

## 6. Verificación de OpenCode skills

`check_opencode()` verifica:
1. Que `opencode` CLI esté en PATH.
2. Que `.opencode/skills/agentic-orchestrator/` y `.opencode/skills/graphify/` existan.

## 7. Método de prueba (T0.4)

```bash
bash .opencode/setup.sh
```

Resultado esperado: script completa sin errores (exit code 0), todas las
herramientas obligatorias instaladas o ya presentes, directorios creados,
skills verificados.

## 8. Limitaciones conocidas en este entorno de sandbox

La máquina actual es Fedora 45 (no Arch), por lo que `pacman` no está
disponible y no se pudo ejecutar la rama `pacman` directamente. La rama
fue revisada estáticamente y usa nombres de paquetes correctos para Arch
(`vulkan-devel`, `glslang`, `spirv-tools`, `ninja` — todos en repositorios
oficiales de Arch).

En Arch/CachyOS real, el script debería ejecutarse sin errores.
