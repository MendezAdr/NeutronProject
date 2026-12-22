---
name: agentic-orchestrator
description: "Multi-agent orchestration system for software development at any level. Provides: requirements analysis, architecture planning, and specialist agent delegation (backend, frontend, testing, security, low-level, game dev, AI programming, cross-platform compatibility). Integrates with graphify for codebase knowledge, context7 for library docs, and supports granular task decomposition. Use for complex multi-file, multi-layer, or cross-platform development tasks."
license: MIT
compatibility: "opencode>=1.0"
metadata:
  version: "1.0.0"
  author: "agentic-orchestrator"
  category: "orchestration"
---

# Agentic Orchestrator Skill

A comprehensive multi-agent orchestration system that decomposes complex software development tasks into specialized agents, each with focused expertise. The system follows a three-stage pipeline: **Analyze → Plan → Execute**, with persistent state management and tool integration.

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────────┐
│                      USER REQUEST                                │
└─────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌─────────────────────────────────────────────────────────────────┐
│              1. REQUIREMENTS ANALYST AGENT                       │
│  • Extracts functional & non-functional requirements             │
│  • Identifies constraints, risks, dependencies                  │
│  • Produces: requirements-spec.md                               │
└─────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌─────────────────────────────────────────────────────────────────┐
│              2. ORCHESTRATOR AGENT                               │
│  • Transforms requirements into architecture                    │
│  • Creates detailed implementation plan                         │
│  • Assigns specialist agents with clear scopes                  │
│  • Produces: architecture.md, implementation-plan.md, agent-assignments.md │
└─────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌─────────────────────────────────────────────────────────────────┐
│              3. SPECIALIST AGENTS (Parallel)                     │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐ ┌────────────┐ │
│  │  Backend    │ │  Frontend   │ │  Testing    │ │  Security  │ │
│  └─────────────┘ └─────────────┘ └─────────────┘ └────────────┘ │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐ ┌────────────┐ │
│  │  Low-Level  │ │  Game Dev   │ │  AI/ML      │ │Cross-Platform│
│  └─────────────┘ └─────────────┘ └─────────────┘ └────────────┘ │
└─────────────────────────────────────────────────────────────────┘
                                │
                                ▼
┌─────────────────────────────────────────────────────────────────┐
│              4. INTEGRATION & REVIEW                             │
│  • Merge results, resolve conflicts                              │
│  • Run integration checks                                        │
│  • Produce final deliverables                                    │
└─────────────────────────────────────────────────────────────────┘
```

## Agent Definitions

All agents are defined as subagents in `.opencode/agents/` with specific permissions and models.

### 1. Requirements Analyst Agent (`requirements-analyst`)

**Purpose**: Deeply analyze user requests to extract complete, unambiguous requirements.

**Capabilities**:
- Requirements elicitation and clarification
- Functional & non-functional requirement extraction
- Constraint identification (technical, business, regulatory)
- Risk assessment and dependency mapping
- Acceptance criteria definition

**Tools**: read, write, edit, grep, glob, webfetch, websearch, execute (context7, graphify query)

**Output**: `references/requirements-spec.md`

---

### 2. Orchestrator Agent (`orchestrator`)

**Purpose**: Transform requirements into actionable architecture and implementation plans with agent assignments.

**Capabilities**:
- System architecture design (components, interfaces, data flows)
- Technology stack selection with context7 validation
- Task decomposition into independent work units
- Specialist agent assignment with clear scopes
- Dependency ordering and parallelization strategy
- Integration point definition

**Tools**: read, write, edit, grep, glob, execute (context7, graphify query/path/explain)

**Outputs**:
- `references/architecture.md` - System architecture document
- `references/implementation-plan.md` - Detailed step-by-step plan
- `references/agent-assignments.md` - Agent task assignments with scopes

---

### 3. Specialist Agents

Each specialist operates independently with a focused scope. They receive assignments from the orchestrator and produce verifiable deliverables.

#### Backend Specialist (`backend-specialist`)
- API design (REST, GraphQL, gRPC)
- Database schema & optimization
- Authentication/authorization
- Caching strategies
- Message queues & event systems
- Microservices patterns

#### Frontend Specialist (`frontend-specialist`)
- UI component architecture
- State management
- Performance optimization
- Accessibility (WCAG)
- Responsive design
- Build tooling

#### Testing Specialist (`testing-specialist`)
- Unit/integration/e2e test design
- Test automation frameworks
- Coverage analysis
- Property-based testing
- Contract testing
- Performance/load testing

#### Security Specialist (`security-specialist`)
- Threat modeling (STRIDE)
- Secure coding practices
- Vulnerability assessment
- Authentication/authorization review
- Data protection & encryption
- Compliance (OWASP, GDPR)

#### Low-Level Specialist (`lowlevel-specialist`)
- Systems programming (C, C++, Rust, Zig)
- Memory management
- Concurrency & synchronization
- Compiler/toolchain internals
- Embedded systems
- Performance-critical code

#### Game Dev Specialist (`gamedev-specialist`)
- Game engines (Unity, Unreal, Godot, custom)
- Rendering pipelines
- Physics simulation
- Asset pipelines
- Multiplayer networking
- Performance profiling

#### AI/ML Specialist (`ai-specialist`)
- LLM integration (RAG, agents, fine-tuning)
- ML model deployment (ONNX, TensorRT)
- Vector databases
- Prompt engineering
- Evaluation frameworks
- MLOps pipelines

#### Cross-Platform Specialist (`crossplatform-specialist`)
- Windows/Linux/Android compatibility layers
- FFI/JNI/bindings
- Build system abstraction (CMake, Bazel, xmake)
- Platform-specific APIs
- Retrocompatibility strategies
- Adapter patterns for system differences

---

## Workflow Execution

### Phase 1: Requirements Analysis (Sequential)
```
User Request → Requirements Analyst → requirements-spec.md
```
The analyst may ask clarifying questions. User approval required before proceeding.

### Phase 2: Architecture & Planning (Sequential)
```
requirements-spec.md → Orchestrator → architecture.md + implementation-plan.md + agent-assignments.md
```
The orchestrator consults graphify for codebase context and context7 for library docs. User reviews and approves the plan.

### Phase 3: Parallel Execution (Concurrent)
```
agent-assignments.md → Dispatch all specialists in ONE message
```
Each specialist receives:
- Their specific assignment from `agent-assignments.md`
- Relevant sections of `architecture.md` and `implementation-plan.md`
- Access to graphify for codebase queries
- Access to context7 for library documentation

Specialists write results to `references/specialist-outputs/<specialist-name>/`

### Phase 4: Integration & Review (Sequential)
```
All specialist outputs → Orchestrator merges → Integration checks → Final deliverables
```

---

## Integration with External Tools

### Graphify Integration
- **Query**: `graphify query "<question>"` - Broad context search
- **Path**: `graphify path "<from>" "<to>"` - Dependency routes
- **Explain**: `graphify explain "<symbol>"` - Node neighborhood
- **Update**: `graphify <path> --update` - Incremental rebuild

Use graphify for:
- Understanding existing codebase structure before planning
- Finding integration points for new code
- Tracing dependencies between components
- Identifying god nodes and community boundaries

### Context7 Integration
- **Resolve**: `resolve-library-id` - Find library IDs
- **Query**: `query-docs` - Fetch current documentation

Use context7 for:
- Validating technology choices during architecture
- Getting current API references for specialists
- Version-specific implementation guidance
- Migration guides for upgrades

---

## State Management

All durable state lives in `references/` directory:

```
references/
├── requirements-spec.md          # Phase 1 output
├── architecture.md               # Phase 2 output
├── implementation-plan.md        # Phase 2 output
├── agent-assignments.md          # Phase 2 output
├── specialist-outputs/           # Phase 3 outputs (per specialist)
│   ├── backend/
│   ├── frontend/
│   ├── testing/
│   ├── security/
│   ├── lowlevel/
│   ├── gamedev/
│   ├── ai/
│   └── crossplatform/
├── integration-report.md         # Phase 4 output
└── final-deliverables.md         # Phase 4 output
```

Session identifier: `SESSION_ID=$(date -u +%Y%m%dT%H%M%SZ)`

---

## Usage

### Explicit Invocation
```
/agentic-orchestrator "Build a real-time collaborative code editor with WebRTC sync, supporting Windows/Linux/Android"
```

### Auto-Trigger Conditions
The skill activates automatically when a request:
- Touches >3 files across >2 project layers (frontend + backend + infra)
- Involves >1 platform target (desktop + mobile, or Windows + Linux + Android)
- Requires specialist expertise (security audit, game engine, ML deployment, low-level optimization)
- Is a "refactor across", "migrate to", or "integrate with" task
- Has multiple independent work units

### Skill Loading
```
skill({ name: "agentic-orchestrator" })
```

---

## Agent Invocation Protocol

### Dispatching Specialists (Single Message, Parallel)
```javascript
// In orchestrator, dispatch ALL specialists at once:
await Promise.all([
  subagent({ agent: "backend-specialist", prompt: backendPrompt }),
  subagent({ agent: "frontend-specialist", prompt: frontendPrompt }),
  subagent({ agent: "testing-specialist", prompt: testingPrompt }),
  subagent({ agent: "security-specialist", prompt: securityPrompt }),
  // ... etc
]);
```

### Specialist Prompt Template
Each specialist receives:
```
You are the [SPECIALIST-NAME] specialist.

## Your Assignment
[From agent-assignments.md]

## Architecture Context
[Relevant sections from architecture.md]

## Implementation Plan Context
[Relevant sections from implementation-plan.md]

## Codebase Context
[Run graphify queries as needed]

## Library Documentation
[Use context7 for any libraries in your scope]

## Deliverables
[Specific, verifiable outputs expected]

## Constraints
- Do not modify files outside your assigned scope
- Write all outputs to references/specialist-outputs/[specialist-name]/
- Use graphify query/explain for codebase understanding
- Use context7 for library documentation
- Report blockers immediately
```

---

## Quality Gates

### Phase 1 Gate (Requirements)
- [ ] All functional requirements captured
- [ ] Non-functional requirements quantified (latency, throughput, availability)
- [ ] Constraints explicitly listed
- [ ] Risks identified with mitigation strategies
- [ ] Acceptance criteria are testable
- [ ] User sign-off obtained

### Phase 2 Gate (Architecture & Plan)
- [ ] Architecture diagram with components & interfaces
- [ ] Technology choices justified with context7 data
- [ ] Tasks are independent (no shared mutable state)
- [ ] Each task has clear done criteria
- [ ] Specialist assignments cover all tasks
- [ ] Dependencies between tasks mapped
- [ ] User sign-off obtained

### Phase 3 Gate (Specialist Outputs)
- [ ] Each specialist produced verifiable deliverables
- [ ] No specialist modified files outside scope
- [ ] Cross-specialist integration points documented
- [ ] Blockers resolved or escalated

### Phase 4 Gate (Integration)
- [ ] All specialist outputs merged without conflicts
- [ ] Integration tests pass
- [ ] Architecture compliance verified
- [ ] Documentation updated
- [ ] Final deliverables complete

---

## Configuration

### Model Recommendations
| Agent | Model | Reasoning |
|-------|-------|-----------|
| requirements-analyst | High reasoning (Claude Opus, GPT-5) | Complex analysis, clarification |
| orchestrator | High reasoning | Architecture, planning, coordination |
| backend-specialist | Coding-optimized (Claude Sonnet, GPT-5-mini) | Implementation focus |
| frontend-specialist | Coding-optimized | Implementation focus |
| testing-specialist | Coding-optimized | Test generation |
| security-specialist | High reasoning | Threat modeling, review |
| lowlevel-specialist | Coding-optimized + systems knowledge | Systems programming |
| gamedev-specialist | Coding-optimized + graphics knowledge | Engine-specific |
| ai-specialist | High reasoning + coding | ML systems design |
| crossplatform-specialist | Coding-optimized + platform expertise | FFI, build systems |

### Permission Model
- **requirements-analyst**: read-only (no write/edit/bash)
- **orchestrator**: read/write references/ only
- **specialists**: read/write their assigned scope + references/specialist-outputs/
- **integration**: read/write across all specialist outputs

---

## Error Handling & Recovery

### Specialist Failure
1. Orchestrator detects incomplete/failed deliverable
2. Re-dispatch specialist with clarified scope or reduced complexity
3. Maximum 2 retries per specialist
4. Escalate to human if persistent

### Integration Conflicts
1. Orchestrator identifies overlapping edits or contradictory outputs
2. Convene affected specialists (subagent calls) to reconcile
3. Orchestrator makes final decision
4. Re-run integration checks

### Stale Graphify Data
- Always run `graphify <path> --update` at start of Phase 2
- Specialists can call `graphify query` for fresh context
- Graph freshness checked at each phase gate

---

## Example: Cross-Platform Mobile App

**User Request**: "Build a note-taking app with offline sync, running on Windows, Linux, and Android with native UI on each"

### Phase 1 Output (requirements-spec.md)
- Functional: CRUD notes, offline-first, conflict resolution, cross-device sync
- Non-functional: <100ms local ops, 99.9% sync reliability, native look/feel
- Constraints: No Electron on mobile, SQLite local storage, WebRTC or custom protocol
- Platforms: Windows (WinUI), Linux (GTK), Android (Jetpack Compose)

### Phase 2 Output (architecture.md)
- Core: Shared Rust library (data model, sync logic, crypto)
- Platform adapters: Windows (C#/WinRT), Linux (C/GTK), Android (Kotlin/JNI)
- Sync: CRDT-based conflict resolution over WebRTC
- Build: xmake for cross-platform builds

### Phase 3 Assignments
- backend-specialist: Rust core library, sync protocol, CRDT implementation
- frontend-specialist: Platform-specific UI implementations
- crossplatform-specialist: JNI/FFI bindings, build system, platform abstractions
- testing-specialist: Cross-platform test matrix, sync correctness tests
- security-specialist: Crypto audit, local data encryption

---

## References

- `references/orchestrator-pattern.md` - Detailed orchestrator prompt mechanics
- `references/agent-config-reference.md` - Agent configuration fields
- `references/graphify-integration.md` - Graphify query patterns
- `references/context7-integration.md` - Context7 usage patterns
- `references/cross-platform-patterns.md` - Compatibility layer patterns
- `templates/requirements-spec.template.md`
- `templates/architecture.template.md`
- `templates/implementation-plan.template.md`
- `templates/agent-assignment.template.md`