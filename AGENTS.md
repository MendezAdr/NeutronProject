# AGENTS.md — Configuración de Agentes AGTL

**Proyecto**: NeutronProject / AGTL (Android Graphics Translation Layer)  
**Versión**: 1.0  
**Fecha**: 2026-12-26  
**Enlazado con**: `@PLAN.md`, `@TEORIA.md`

---

## 1. Reglas de Graphify

Cuando `graphify-out/graph.json` existe, ejecutar `graphify query "<pregunta>"` ANTES del primer grep, search o lectura de archivo fuente para preguntas de codebase. Poner esta regla en cada prompt de subagente que explore código.

- Usar `graphify query`, `graphify path`, `graphify explain`, `graphify section`, `graphify update .`
- Leer archivos solo para líneas que el graph ya ubicó
- Después de modificar código, ejecutar `graphify update .`
- No flaggear como churn el gran diff de graph.json en builds

---

## 2. Especialistas Disponibles para agentic-orchestrator

Los agentes especialistas se definen en `.opencode/skills/agentic-orchestrator/agents/`. Para invocarlos, usar `subagent` con `agent: "general"` y un prompt detallado que defina el rol, alcance, documentos obligatorios y entregables.

| Especialista | Tipo subagent | Scope Principal | Fases |
|--------------|---------------|-----------------|-------|
| **backend-specialist** | general | Core translation, daemon host, ring buffer, dma-buf, serializador, Vulkan backend | 1, 2, 3, 4 |
| **frontend-specialist** | general | Config UI, profiler UI, compat DB UI (C# opcional) | 3, 4 |
| **testing-specialist** | general | CTS, unit/integration/e2e, benchmarks, métodos de prueba | 0, 1, 2, 3, 4 |
| **security-specialist** | general | Memory safety, sandboxing, input validation, security audit | 3, 4 |
| **lowlevel-specialist** | general | ICD proxy, ring buffer IPC, thunk tables, memory mapping, futex/eventfd | 1, 2, 4 |
| **gamedev-specialist** | general | Game compatibility, render pipeline analysis, perf optimization, extensiones propietarias | 3, 4 |
| **ai-specialist** | general | Shader compilation pipeline (glslang, SPIRV-Tools), SPIR-V optimization | 1, 2, 3 |
| **crossplatform-specialist** | general | Linux/Windows compat, FFI, build system (meson/cmake), Waydroid integración | 0, 1, 2, 3, 4 |

---

## 3. Protocolo de Despacho

Cuando el orchestrator necesite ejecutar una fase:

1. Leer `PLAN.md` para identificar los pasos pendientes de esa fase
2. Despachar a todos los especialistas con sus tareas asignadas en **paralelo** (una subagent call por especialista)
3. Cada especialista recibe su prompt con scope, contexto obligatorio y entregables
4. Los especialistas escriben outputs en `references/specialist-outputs/[nombre]/`
5. El orchestrator revisa e integra los outputs
6. Marcar pasos como cumplidos **solo cuando estén terminados y verificados**

---

## 4. Prompt Template para Especialistas

```markdown
You are the [SPECIALIST-NAME] specialist for AGTL (Android Graphics Translation Layer).

## Your Assignment
[From PLAN.md - specific small steps for current phase]

## Context Documents (READ FIRST)
1. /home/adrian/Projects/NeutronProject/PLAN.md
2. /home/adrian/Projects/NeutronProject/TEORIA.md
3. /home/adrian/Projects/NeutronProject/AGENTS.md

## Your Scope
[Defined in assignment - what you can/cannot modify]

## Tools Obligatorios
- context7: para documentación de librerías (IDs en asignación)
- graphify: para queries de codebase
- read/write/edit: para operaciones de archivo

## Deliverables
[Defined in assignment - each small step has its deliverable]

## Restrictions
- Do not modify files outside your scope
- Write all outputs to references/specialist-outputs/[name]/
- Use context7 for library documentation
- Use graphify for codebase understanding
- Report blockers immediately
- Each small step must have its test method defined
- Do NOT mark steps as completed unless finished and verified
```

---

## 5. Manejo de Fallos

| Escenario | Acción |
|-----------|--------|
| Especialista no entrega un paso pequeño | Re-dispatch con scope reducido (máx 2 retries) |
| Conflictos entre especialistas | Orchestrator resuelve, convoca especialistas afectados |
| Context7 no disponible | websearch como fallback, documentar limitación |
| Graphify stale | `graphify update .` antes de dispatch |
| Prueba falla | El paso no se da por completado; se revisa y re-ejecuta |

---

## 6. Documentos Obligatorios (Orden de Lectura)

| Prioridad | Documento | Propósito |
|-----------|-----------|-----------|
| **CRÍTICA** | `PLAN.md` | Plan maestro consolidado (este proyecto) |
| **CRÍTICA** | `TEORIA.md` | Diseño teórico detallado |
| **CRÍTICA** | `AGENTS.md` (este archivo) | Reglas de graphify y navegación |
| **ALTA** | `diseno.md` | Propuesta técnica de arquitectura 4 capas |
| **MEDIA** | `agent-assignments.md` | Asignaciones por especialista |

Todos los documentos residen en `/home/adrian/Projects/NeutronProject/`

---

**ID de Sesión**: 20261226T000000Z  
**Última actualización**: 2026-12-26