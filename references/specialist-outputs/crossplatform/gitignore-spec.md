# gitignore-spec.md — Especificación de .gitignore (T0.6)

**Proyecto**: AGTL (Android Graphics Translation Layer)  
**Especialista**: crossplatform-specialist  
**Fase**: 0 — Setup  
**Paso**: T0.6 — Configurar .gitignore  
**Ubicación**: `/home/adrian/Projects/NeutronProject/.gitignore`  
**Fecha**: 2026-12-26

---

## 1. Resumen

El archivo `.gitignore` ignora artefactos de compilación, logs, caché de Python,
directorios de IDE y el archivo graph.json de Graphify (que se regenera en cada
build y genera churn esperado).

## 2. Contenido del .gitignore

```text
# Directorio de compilación (meson/cmake)
build/

# Archivos objeto y bibliotecas compiladas
*.o
*.so
*.a

# Ejecutables
*.exe

# Graphify: graph.json se regenera en cada build (cambio esperado, no versionar)
graphify-out/graph.json

# IDEs
.vscode/
.idea/

# Logs
*.log

# Python cache
__pycache__/
```

## 3. Patrón por patrón

| Patrón | Qué ignora | Razón |
|--------|-----------|-------|
| `build/` | Directorio de build de Meson/CMake | Artefactos de compilación; regenerables |
| `*.o` | Archivos objeto intermedios | Resultado de compilación |
| `*.so` | Bibliotecas compartidas | Resultado de compilación (libagtl_*.so) |
| `*.a` | Bibliotecas estáticas | Resultado de compilación |
| `*.exe` | Ejecutables de Windows | Si se compila en Windows |
| `graphify-out/graph.json` | Grafo de conocimiento Graphify | Se regenera en cada build; churn esperado (ver AGENTS.md) |
| `.vscode/` | Configuración de VS Code | Local al desarrollador |
| `.idea/` | Configuración de IntelliJ/CLion | Local al desarrollador |
| `*.log` | Archivos de log | Generados en runtime |
| `__pycache__/` | Caché de bytecode Python | Generado automáticamente |

## 4. Nota sobre Graphify

Per AGENTS.md: "No flaggear como churn el gran diff de graph.json en builds".
Al ignorar `graphify-out/graph.json`, se evita que el grafo regenerado aparezca
como cambio en cada commit. El archivo `graphify-out/` puede contener otros
archivos; solo `graph.json` se ignora específicamente.

## 5. Método de prueba (T0.6)

```bash
git status
```

Resultado esperado: `build/` no aparece como untracked; no hay ruido de
`.gitkeep` ni artefactos de compilación (`*.o`, `*.so`, etc.).

## 6. Integración con Meson

Meson crea automáticamente un `.gitignore` dentro del directorio de build
(por ejemplo `build/.gitignore`) que ignora todo su contenido. El `build/`
en el `.gitignore` raíz evita que el directorio de build en sí sea rastreado.
