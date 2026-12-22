# Agentic Orchestrator Skill - Tutorial

This tutorial walks you through using the agentic-orchestrator skill for complex multi-platform software development.

## Prerequisites

- OpenCode installed and configured
- Graphify installed (`uv tool install graphifyy`)
- Context7 MCP server configured (or API access)
- Git repository initialized

## Installation

### Project-Level (Recommended)
```bash
cd /your/project
mkdir -p .opencode/skills
cp -r /home/adrian/Projects/.opencode/skills/agentic-orchestrator .opencode/skills/
```

### Global (All Projects)
```bash
mkdir -p ~/.config/opencode/skills
cp -r /home/adrian/Projects/.opencode/skills/agentic-orchestrator ~/.config/opencode/skills/
```

### Install Graphify Integration
```bash
cd /your/project
graphify opencode install --project
```

### Verify Installation
```bash
opencode
# In OpenCode, type:
skill({ name: "agentic-orchestrator" })
```

## Quick Start

### 1. Initialize a New Project
```bash
mkdir my-cross-platform-app
cd my-cross-platform-app
git init
```

### 2. Start the Orchestration
```bash
opencode
```

In OpenCode:
```
/agentic-orchestrator "Build a real-time collaborative note-taking app with offline-first sync, running natively on Windows (WinUI 3), Linux (GTK4), and Android (Jetpack Compose). Uses CRDT for conflict resolution, WebRTC for P2P sync, SQLite for local storage. Must support end-to-end encryption."
```

### 3. Watch the Pipeline Execute

The system will automatically:
1. **Requirements Analyst** - Asks clarifying questions, produces `references/requirements-spec.md`
2. **Orchestrator** - Creates architecture, plan, assignments after your approval
3. **Specialists (Parallel)** - All 8 specialists work simultaneously
4. **Integration** - Results merged, tested, final deliverables produced

## Detailed Workflow

### Phase 1: Requirements Analysis

The requirements-analyst will ask up to 3 rounds of clarifying questions:

```
**Clarification Needed:**
1. What CRDT library? (Yjs, Automerge, custom?)
2. WebRTC signaling? (Custom server, Firebase, P2P DHT?)
3. Encryption: Double Ratchet (Signal) or simpler?
4. Conflict resolution UI? (Auto-merge, user choice, last-writer-wins?)
```

After you answer, it produces `references/requirements-spec.md` with:
- Functional requirements (FR-001, FR-002...)
- Non-functional requirements (NFR-001: p99 < 100ms local ops)
- Platform constraints (WinUI 3, GTK4, Compose)
- Risks & mitigations

**You approve** → Phase 2 begins.

### Phase 2: Architecture & Planning

The orchestrator:
1. Queries Graphify for codebase context (empty for new projects)
2. Uses Context7 to validate tech choices (Prisma, Tauri, etc.)
3. Produces three documents:

**`references/architecture.md`** - System architecture:
- Component diagram (Mermaid)
- Technology stack table with Context7 citations
- Platform-specific architecture sections
- Security threat model (STRIDE)

**`references/implementation-plan.md`** - Detailed plan:
- Task decomposition (T-001 through T-022)
- Dependency graph
- Parallelization waves
- Specialist assignment matrix
- Milestones with verification criteria

**`references/agent-assignments.md`** - Specialist tasks:
- Each specialist's assigned tasks
- Scope boundaries
- Integration contracts (traits/interfaces)
- Quality checklists

**You review and approve** → Phase 3 begins.

### Phase 3: Parallel Specialist Execution

All 8 specialists dispatch simultaneously:

| Specialist | Focus |
|------------|-------|
| backend | APIs, database, auth, sync protocol |
| frontend | Shared UI components, state management |
| testing | Unit, integration, E2E, load tests |
| security | Threat model, crypto review, compliance |
| lowlevel | SIMD optimizations, custom allocators |
| gamedev | (Not used unless game features) |
| ai | (Not used unless ML features) |
| crossplatform | Platform abstractions, FFI, build system, packaging |

Each writes to `references/specialist-outputs/<name>/`

### Phase 4: Integration & Delivery

Orchestrator:
1. Reads all specialist outputs
2. Detects conflicts (overlapping edits, contradictions)
3. Runs integration checks (build, test, lint)
4. Produces `integration-report.md` and `final-deliverables.md`

## Example: Cross-Platform Note App

### User Request
```
Build a note-taking app with:
- Offline-first (local SQLite)
- Real-time sync (WebRTC P2P)
- CRDT conflict resolution (Automerge)
- E2E encryption (Signal Protocol)
- Native UI: Windows (WinUI 3), Linux (GTK4), Android (Compose)
- Shared Rust core for sync/crypto/data
```

### Phase 1 Output (requirements-spec.md excerpt)
```markdown
## Functional Requirements
### FR-001: Create/Edit/Delete Notes
- Priority: Critical
- Acceptance: Note persists locally, syncs when online

### FR-002: Real-time Collaboration
- Priority: High
- Acceptance: Changes appear <500ms on other devices

### FR-003: Offline Support
- Priority: Critical
- Acceptance: Full read/write offline, auto-sync on reconnect

## Non-Functional Requirements
### NFR-001: Local Latency
- Metric: p99 note operation
- Target: <50ms

### NFR-002: Sync Reliability
- Target: 99.9% convergence

### NFR-005: Platform Compatibility
- Windows: WinUI 3, MSIX, Windows 10+
- Linux: GTK4, Flatpak, glibc 2.35+
- Android: Compose, API 24+, AAB
```

### Phase 2 Architecture (architecture.md excerpt)
```markdown
## Component Diagram
```mermaid
graph TB
    subgraph "Shared Core (Rust)"
        Core[Core Library]
        Sync[Sync Engine]
        Crypto[Crypto Provider]
        Storage[Storage Abstraction]
    end
    
    subgraph "Windows"
        WinUI[WinUI 3 App]
        WinFS[WinRT FS]
        WinNet[WinRT Network]
    end
    
    subgraph "Linux"
        GTK[GTK4 App]
        LinFS[Std FS]
        LinNet[Mio/IO_uring]
    end
    
    subgraph "Android"
        Compose[Compose App]
        AndFS[Scoped Storage]
        AndNet[OkHttp/Native]
    end
```

## Technology Stack
| Layer | Choice | Context7 Validation |
|-------|--------|---------------------|
| Core Language | Rust 1.79 | `/rust-lang/rust` - stable, no-std support |
| CRDT | Automerge | `/automerge/automerge` - v2.1, WASM support |
| Crypto | libsodium | `/jedisct1/libsodium` - X25519, XSalsa20-Poly1305 |
| SQLite | sqlx | `/launchbadge/sqlx` - compile-time checked |
| Build | xmake | `/xmake-io/xmake` - 2.9, cross-compile |
| FFI | uniffi | `/mozilla/uniffi-rs` - 0.28, Kotlin/Swift |
```

### Phase 3 Specialist Assignments (agent-assignments.md excerpt)
```markdown
| Task | Specialist | Deliverables |
|------|------------|--------------|
| T-001: Build system | crossplatform | xmake.lua, toolchains, CI |
| T-002: Platform traits | crossplatform | core/platform/*.rs |
| T-003: Windows impl | crossplatform | src/platform/windows/ |
| T-004: Linux impl | crossplatform | src/platform/linux/ |
| T-005: Android impl | crossplatform | src/platform/android/ |
| T-006: Core data models | backend | src/core/models/ |
| T-007: SQLite storage | backend | src/database/ |
| T-008: Auth (local) | backend | src/auth/ |
| T-009: Sync protocol | backend, ai | src/sync/ |
| T-010: Crypto layer | backend, security | src/crypto/ |
| T-011: API gateway | backend | src/gateway/ |
| T-012: Shared UI | frontend | src/ui/components/ |
| T-013: Windows UI | frontend, crossplatform | src/platform/windows/ui/ |
| T-014: Linux UI | frontend, crossplatform | src/platform/linux/ui/ |
| T-015: Android UI | frontend, crossplatform | src/platform/android/ui/ |
| T-016: Unit tests | testing | tests/unit/ |
| T-017: Integration tests | testing | tests/integration/ |
| T-018: E2E tests | testing | tests/e2e/ |
| T-019: Security audit | security | threat-model.md |
| T-020: Performance | lowlevel | benches/, profiles/ |
| T-021: Packaging | crossplatform | MSIX, Flatpak, AAB |
```

## Advanced Usage

### Customizing Specialist Models
Edit agent files in `.opencode/agents/`:
```markdown
---
model: "anthropic/claude-opus-4-20250514"  # Change model
---
```

### Adding Project-Specific Context
Create `references/project-context.md`:
```markdown
# Project Context
- Existing codebase: /path/to/legacy
- Team conventions: ...
- Deployment targets: ...
```

### Running Graphify Queries Manually
```bash
# In project directory
graphify query "How are database repositories structured?"
graphify explain "UserRepository"
graphify path "AuthService" "NewFeatureService"
```

### Using Context7 Directly
```bash
# In OpenCode execute tool
execute({
  code: `
    const lib = await tools.context7["resolve-library-id"]({
      libraryName: "Prisma",
      query: "PostgreSQL connection pooling"
    });
    const docs = await tools.context7["query-docs"]({
      libraryId: lib.id,
      query: "connection pool configuration",
      version: "5.18"
    });
  `
})
```

## Troubleshooting

### Skill Not Loading
```bash
# Check skill discovery
ls -la .opencode/skills/agentic-orchestrator/SKILL.md
# Verify name matches directory
grep "^name:" .opencode/skills/agentic-orchestrator/SKILL.md
```

### Graphify Not Found
```bash
# Install Graphify
uv tool install graphifyy
graphify opencode install --project
# Verify
graphify query "test"
```

### Specialist Failures
Check `references/specialist-outputs/<name>/blockers.md` for reported issues.

### Build Failures on Platform
```bash
# Check xmake config
xmake f -p windows -m release
xmake build --verbose
# Check CI logs in GitHub Actions
```

## Best Practices

1. **Be Specific in Requests** - More detail = better requirements
2. **Review Phase Outputs** - Approve each phase before continuing
3. **Use Graphify Early** - Understand codebase before planning
4. **Validate Tech with Context7** - Don't guess at APIs
5. **Monitor Specialist Outputs** - Check blockers.md during execution
6. **Run Integration Tests** - Verify cross-specialist compatibility

## File Structure After Execution

```
my-project/
├── .opencode/
│   ├── skills/agentic-orchestrator/
│   ├── agents/*.md
│   └── plugins/graphify.js
├── references/
│   ├── requirements-spec.md
│   ├── architecture.md
│   ├── implementation-plan.md
│   ├── agent-assignments.md
│   ├── integration-report.md
│   ├── final-deliverables.md
│   └── specialist-outputs/
│       ├── backend/
│       ├── frontend/
│       ├── testing/
│       ├── security/
│       ├── lowlevel/
│       ├── crossplatform/
│       └── ...
├── graphify-out/
│   ├── graph.json
│   ├── graph.html
│   └── GRAPH_REPORT.md
├── src/
│   ├── core/
│   ├── platform/
│   └── ...
├── tests/
├── packaging/
├── xmake.lua
└── Cargo.toml
```

## Next Steps

- Explore `references/` for detailed documentation
- Customize agent models in `.opencode/agents/`
- Add project-specific templates in `templates/`
- Integrate with your CI/CD pipeline
- Share skill with team via git

## Support

- Check `TUTORIAL.md` for this guide
- Read `SKILL.md` for full architecture
- Check `references/orchestrator-pattern.md` for internals
- OpenCode docs: https://opencode.ai/docs/skills