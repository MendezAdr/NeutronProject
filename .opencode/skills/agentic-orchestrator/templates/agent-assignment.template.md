# Agent Assignments

## Overview
[Summary of how tasks are distributed among specialists]

## Assignment Matrix

| Task ID | Specialist | Scope | Deliverables | Integration Points |
|---------|------------|-------|--------------|-------------------|
| T-001 | crossplatform | Project structure, build config | xmake.lua, CMakeLists.txt, .github/workflows/ | All tasks |
| T-002 | crossplatform | Platform abstraction layer | core/platform/, include/platform.h | T-004, T-005, T-009, T-010, T-011 |
| T-003 | crossplatform | CI/CD pipelines | .github/workflows/*.yml | All tasks |
| T-004 | backend | Core data models | src/core/models/, serialization | T-005, T-006, T-007 |
| T-005 | backend | Database layer | migrations/, repositories/, database/ | T-006, T-007, T-008 |
| T-006 | backend, security | Auth service | src/auth/, tokens/, oauth/ | T-005, T-008, T-009, T-010, T-011 |
| T-007 | backend, ai | Sync protocol | src/sync/, crdt/, protocol/ | T-005, T-008, T-009, T-010, T-011 |
| T-008 | backend | API gateway | src/gateway/, routes/, middleware/ | T-006, T-007, T-009, T-010, T-011 |
| T-009 | frontend, crossplatform | Windows UI | src/platform/windows/, WinUI 3 app | T-002, T-006, T-008 |
| T-010 | frontend, crossplatform | Linux UI | src/platform/linux/, GTK4 app | T-002, T-006, T-008 |
| T-011 | frontend, crossplatform | Android UI | src/platform/android/, Compose app | T-002, T-006, T-008 |
| T-012 | frontend | Shared UI components | src/ui/components/, design-system/ | T-009, T-010, T-011 |
| T-013 | testing | Unit tests | tests/unit/, coverage reports | T-004, T-005, T-006, T-007 |
| T-014 | testing | Integration tests | tests/integration/, testcontainers | T-005, T-006, T-007, T-008 |
| T-015 | testing | E2E tests | tests/e2e/, playwright/, platform-specific | T-009, T-010, T-011 |
| T-016 | security | Security audit | threat-model.md, security-review.md | T-006, T-007, T-008 |
| T-017 | lowlevel, testing | Performance benchmarks | benchmarks/, profiles/, reports | T-005, T-007 |
| T-018 | testing | Load testing | tests/load/, k6 scripts, results | T-008 |
| T-019 | crossplatform | Platform packaging | MSIX, Flatpak, AAB artifacts | T-009, T-010, T-011 |
| T-020 | crossplatform | Store submission | Store metadata, screenshots, privacy policy | T-019 |
| T-021 | all | Documentation | docs/, README.md, API docs | All |
| T-022 | crossplatform | Release automation | release.sh, changelog generation | T-019 |

## Specialist Scope Boundaries

### crossplatform-specialist
**Owns:**
- `build/` (xmake.lua, CMakeLists.txt, toolchains)
- `core/platform/` (abstraction traits, factory)
- `src/platform/windows/` (Win32/WinRT implementations)
- `src/platform/linux/` (GTK/Wayland implementations)
- `src/platform/android/` (JNI/Kotlin implementations)
- `src/platform/macos/` (Cocoa/Swift implementations)
- `src/platform/ios/` (UIKit/Swift implementations)
- `.github/workflows/` (CI/CD for all platforms)
- `packaging/` (MSIX, Flatpak, AAB, DMG configs)

**Interfaces with:**
- backend: Core library linkage, FFI signatures
- frontend: Platform UI entry points, window management
- All: Build system, CI/CD

### backend-specialist
**Owns:**
- `src/core/models/` (data structures, serialization)
- `src/database/` (migrations, repositories, connection pool)
- `src/auth/` (JWT, OAuth2, sessions, password hashing)
- `src/sync/` (CRDT/OT implementation, conflict resolution)
- `src/gateway/` (HTTP server, routing, middleware)
- `src/services/` (business logic services)

**Interfaces with:**
- crossplatform: FFI signatures, platform-specific storage paths
- frontend: API contracts (OpenAPI), WebSocket events
- testing: Test fixtures, database setup/teardown
- security: Threat model inputs, crypto review

### frontend-specialist
**Owns:**
- `src/ui/components/` (shared component library)
- `src/ui/state/` (state management, stores)
- `src/ui/styles/` (design tokens, theme, global styles)
- `src/platform/windows/ui/` (WinUI 3 pages, controls)
- `src/platform/linux/ui/` (GTK4 widgets, windows)
- `src/platform/android/ui/` (Compose screens, navigation)

**Interfaces with:**
- backend: API client generation, WebSocket clients
- crossplatform: Platform window handles, lifecycle events
- testing: Component test utilities, storybook stories

### testing-specialist
**Owns:**
- `tests/unit/` (unit tests for all specialists)
- `tests/integration/` (cross-component tests)
- `tests/e2e/` (Playwright, platform-specific)
- `tests/load/` (k6 scripts, scenarios)
- `tests/property/` (fast-check/hypothesis/proptest)
- `tests/mutation/` (stryker config)
- `tests/fixtures/` (shared test data, factories)

**Interfaces with:**
- All: Test contracts, coverage requirements
- backend: Database test helpers, API test clients
- frontend: Component test utils, visual regression

### security-specialist
**Owns:**
- `security/threat-model.md` (STRIDE analysis)
- `security/security-review.md` (code review findings)
- `security/hardening/` (configs, rules, policies)
- `security/compliance/` (checklists, evidence)
- `security/sbom/` (software bill of materials)

**Interfaces with:**
- backend: Auth implementation review, crypto usage
- crossplatform: Platform-specific security (Keychain, Keystore, DPAPI)
- All: Dependency scanning, SAST integration

### lowlevel-specialist
**Owns:**
- `src/core/performance/` (hot paths, SIMD, lock-free)
- `src/core/memory/` (custom allocators, arenas)
- `benchmarks/` (criterion, bencher, custom)
- `profiles/` (perf.data, Instruments, VTune)

**Interfaces with:**
- backend: Database query optimization, serialization
- crossplatform: Platform-specific optimizations
- ai: Model inference optimization

### ai-specialist
**Owns:**
- `src/ai/` (LLM integration, RAG, embeddings)
- `src/ai/models/` (ONNX/TensorRT models)
- `src/ai/evaluation/` (benchmarks, golden sets)
- `src/sync/ml/` (ML-enhanced conflict resolution)

**Interfaces with:**
- backend: Vector DB integration, embedding pipelines
- lowlevel: Inference optimization
- testing: Evaluation harnesses

### gamedev-specialist
**Owns:**
- `src/game/` (if applicable - rendering, physics, networking)
- `assets/` (pipeline, shaders, models)
- `benchmarks/gpu/` (frame profiling)

**Interfaces with:**
- crossplatform: Graphics API abstraction (Vulkan/DX12/Metal)
- lowlevel: SIMD math, compute shaders
- frontend: Game UI integration

## Integration Contracts

### Contract: Platform Abstraction (crossplatform → all)
```rust
// Provided by crossplatform, consumed by all
pub trait Platform: Send + Sync {
    fn fs(&self) -> &dyn FileSystem;
    fn network(&self) -> &dyn NetworkStack;
    fn threading(&self) -> &dyn Threading;
    fn gui(&self) -> &dyn GuiBackend;
    fn crypto(&self) -> &dyn CryptoProvider;
    fn config(&self) -> &Config;
}
```

### Contract: Core API (backend → frontend, crossplatform)
```rust
// Provided by backend via FFI
pub trait CoreApi: Send + Sync {
    fn authenticate(&self, creds: Credentials) -> Result<AuthToken>;
    fn sync(&self, token: AuthToken) -> Result<SyncResult>;
    fn query(&self, token: AuthToken, query: Query) -> Result<Data>;
    fn mutate(&self, token: AuthToken, mutation: Mutation) -> Result<Data>;
    fn subscribe(&self, token: AuthToken, query: Query) -> Result<Subscription>;
}
```

### Contract: UI Platform (crossplatform → frontend)
```rust
// Provided by crossplatform, consumed by frontend
pub trait UiPlatform: Send + Sync {
    fn create_window(&self, config: WindowConfig) -> Result<WindowHandle>;
    fn run_event_loop(&self, handler: Box<dyn EventHandler>) -> !;
    fn dispatch(&self, event: PlatformEvent);
    fn clipboard(&self) -> &dyn Clipboard;
    fn notifications(&self) -> &dyn Notifications;
}
```

## Communication Protocol

### Specialist Output Format
Each specialist writes to: `references/specialist-outputs/<specialist-name>/`

```
references/specialist-outputs/<specialist-name>/
├── deliverables.md          # Summary of what was produced
├── files/                   # Actual implementation files (mirrored to src/)
├── tests/                   # Test files produced
├── docs/                    # Documentation produced
├── integration-notes.md     # Notes for other specialists
├── blockers.md              # Any blocking issues
└── metrics.json             # Coverage, performance, etc.
```

### Blocker Reporting
If a specialist encounters a blocker:
1. Write to `references/specialist-outputs/<name>/blockers.md`
2. Include: Task ID, Description, Dependencies, Proposed Resolution
3. Orchestrator reviews and coordinates resolution

### Integration Notes
Each specialist must document:
- Files modified outside their scope (with justification)
- API changes that affect other specialists
- Configuration changes needed
- Test requirements for integration

## Quality Checklist Per Specialist

### crossplatform
- [ ] Builds on Windows, Linux, Android (CI passes)
- [ ] Platform abstractions cover all required operations
- [ ] No platform-specific code leaks into core
- [ ] FFI signatures stable and versioned
- [ ] Packaging produces valid artifacts

### backend
- [ ] All API endpoints documented (OpenAPI)
- [ ] Database migrations reversible
- [ ] Auth tokens properly validated
- [ ] Sync protocol converges (property tests)
- [ ] Error handling consistent

### frontend
- [ ] Components accessible (WCAG AA)
- [ ] State management predictable
- [ ] Bundle size within budget
- [ ] Works on all target platforms
- [ ] Visual regression tests pass

### testing
- [ ] Unit coverage >80% new code
- [ ] Integration tests cover all API flows
- [ ] E2E tests cover critical user paths
- [ ] Load tests meet NFR targets
- [ ] Mutation score >70%

### security
- [ ] Threat model complete (STRIDE)
- [ ] No critical/high vulnerabilities
- [ ] Crypto implementations reviewed
- [ ] Dependencies scanned (SBOM)
- [ ] Compliance checklist complete

### lowlevel
- [ ] Benchmarks show improvement
- [ ] No memory leaks (valgrind/ASan clean)
- [ ] Thread safety verified (TSan clean)
- [ ] SIMD used appropriately
- [ ] Profiles guide optimization

### ai
- [ ] Evaluation harness runs automatically
- [ ] Golden set accuracy targets met
- [ ] Latency within budget
- [ ] Cost per request estimated
- [ ] Guardrails prevent misuse

### gamedev
- [ ] Frame time budget met (16.6ms/60fps)
- [ ] GPU/CPU profiling shows no bottlenecks
- [ ] Asset pipeline automated
- [ ] Network sync deterministic
- [ ] Works on target hardware specs

## Handoff Procedures

### Phase 3 → Phase 4 Handoff
1. All specialists complete deliverables
2. Orchestrator runs integration check:
   ```bash
   # Build all platforms
   xmake build -a
   
   # Run all tests
   xmake test -a
   
   # Security scan
   cargo audit && npm audit
   ```
3. Conflicts resolved via follow-up subagent calls
4. Integration report written to `references/integration-report.md`

### Final Deliverables
Orchestrator produces `references/final-deliverables.md` with:
- Complete file inventory
- Build instructions per platform
- Test results summary
- Known limitations
- Future work recommendations