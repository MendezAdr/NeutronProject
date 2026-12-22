# AGTL — Android Graphics Translation Layer

> Traductor de llamadas gráficas Android (OpenGL ES / Vulkan) a APIs nativas de PC
> (Vulkan / OpenGL / DirectX), siguiendo el modelo Wine/Proton/DXVK.
> **Sin emulación de GPU.**

---

## 📦 Instalación automática en OpenCode

Este proyecto incluye configuración para que, al abrirlo en otra computadora con OpenCode,
los **skills** y **herramientas** se instalen y carguen automáticamente.

### 1. Clonar el repositorio

```bash
git clone https://github.com/MendezAdr/NeutronProject.git
cd NeutronProject
```

### 2. Ejecutar el script de setup

```bash
bash .opencode/setup.sh
```

Esto instalará:
- **Herramientas OBLIGATORIAS (Fase 0 y 1)**: git, gcc, meson, cmake, vulkan-sdk, glslang, spirv-tools
- **Herramientas OPCIONALES**: dotnet-sdk-10 (solo para herramientas C#), clang, ninja, renderdoc, apitrace, valgrind, ccache, android-ndk (solo Fase 2+)
- **Android NDK**: para compilación cruzada ARM → x86-64
- **Directorios de trabajo**: `src/`, `native/`, `tests/`, `references/specialist-outputs/`, `graphify-out/`

### 3. Abrir en OpenCode

Simplemente abre el directorio del proyecto en OpenCode:

```bash
opencode .
```

Los skills declarados en `.opencode/opencode.yaml` se cargarán automáticamente:
- **agentic-orchestrator** — Orquestación multi-agente (8 especialistas)
- **graphify** — Knowledge graph del codebase

---

## 📄 Documentos maestros (leer en orden)

| Archivo | Propósito |
|---------|-----------|
| `@AGENTS.md` | Reglas de graphify y navegación del conocimiento |
| `@PLAN.md` | Plan maestro: arquitectura, requisitos, fases, asignaciones de agentes |
| `@TEORIA.md` | Diseño teórico: problemas, integración con Waydroid/FEXCore/Box64, modo depuración |

**Regla importante:** Ningún agente debe escribir código sin leer estos tres documentos primero.

---

## 🛠️ Estructura del proyecto

```
NeutronProject/
├── AGENTS.md              # Reglas de graphify + enlace a documentos maestros
├── PLAN.md                # Plan maestro consolidado
├── TEORIA.md              # Diseño teórico detallado
├── .opencode/
│   ├── opencode.yaml      # Configuración de OpenCode (skills requeridos)
│   ├── setup.sh           # Script de instalación automática de dependencias
│   ├── skills/            # Skills de OpenCode (agentic-orchestrator, graphify)
│   └── plugins/           # Plugins de OpenCode (graphify.js)
├── references/            # Documentos de planificación (outputs de agentes)
│   ├── requirements-spec.md
│   ├── architecture.md
│   ├── implementation-plan.md
│   ├── agent-assignments.md
│   └── specialist-outputs/   # Outputs por especialista (se crean al despachar)
├── src/                   # Código C# (opcional, para herramientas de usuario)
├── native/                # Código C/C++ (core de traducción)
├── tests/                 # Pruebas unitarias, integración y CTS
└── graphify-out/          # Knowledge graph generado por graphify
```

---

## 🚀 Flujo de desarrollo

1. **Revisar** `PLAN.md`, `TEORIA.md` y `AGENTS.md`
2. **Despachar especialistas** usando la skill `agentic-orchestrator` (Fase 0: Setup)
3. **Especialistas escriben** código en `references/specialist-outputs/[nombre]/`
4. **Revisar e integrar** los outputs antes de fusionar al código base
5. **Ejecutar** `graphify update .` tras modificar código para mantener el knowledge graph actualizado

---

## ⚠️ Perfil del desarrollador

Si vienes de desarrollo web / backend con C# y tu conocimiento de C++ es básico:

- **No necesitas escribir el core en C++.** Los especialistas `lowlevel-specialist` y `backend-specialist` se encargan de eso.
- **Tu rol:** definir requisitos, revisar diseños, aprobar entregas y (opcionalmente) construir herramientas de usuario en C# (UI de configuración, profiler, base de datos de compatibilidad).
- **Aprende progresivamente:** los especialistas entregarán documentación paso a paso en lenguaje llano.

---

## 📞 Soporte

- **Issues:** Usa GitHub Issues en este repositorio para reportar bugs o sugerir mejoras.
- **Discusiones:** GitHub Discussions para preguntas generales.

---

**ID de Sesión del plan:** 20261222T000000Z  
**Versión:** 1.0