---
name: context7-integration
description: Context7 usage patterns for library documentation lookup in the agentic-orchestrator skill
---

# Context7 Integration Guide

This document describes how to use Context7 effectively within the agentic-orchestrator workflow for current library documentation.

## Context7 Tools Reference

### Two-Step Process

1. **Resolve Library ID** - `resolve-library-id`
   - Input: `libraryName` (e.g., "React", "Next.js", "Prisma")
   - Input: `query` (what you're looking for, improves relevance)
   - Output: List of matching libraries with IDs, scores, versions

2. **Query Documentation** - `query-docs`
   - Input: `libraryId` (from step 1, e.g., `/vercel/next.js`)
   - Input: `query` (specific concept, one topic per query)
   - Input: `version` (optional, e.g., "15.4.3", "^15.4.3", "14")
   - Output: Current documentation and code examples

## When to Use Context7

### During Architecture Phase (Orchestrator)
- Validating technology choices
- Comparing alternatives (e.g., "React vs Vue for this use case")
- Getting current best practices
- Version-specific migration guides

### During Specialist Execution
- API reference for assigned libraries
- Current patterns and examples
- Breaking changes in versions
- Configuration options

## Query Patterns by Specialist

### Backend Specialist
```javascript
// API frameworks
resolve-library-id({ libraryName: "FastAPI", query: "async database integration" })
query-docs({ libraryId: "/tiangolo/fastapi", query: "SQLAlchemy async session management", version: "0.110" })

// Databases
resolve-library-id({ libraryName: "Prisma", query: "PostgreSQL connection pooling" })
query-docs({ libraryId: "/prisma/prisma", query: "connection pool configuration", version: "5.18" })

// Messaging
resolve-library-id({ libraryName: "RabbitMQ", query: "publisher confirms" })
query-docs({ libraryId: "/rabbitmq/rabbitmq-server", query: "publisher confirms and reliability", version: "3.13" })
```

### Frontend Specialist
```javascript
// React
resolve-library-id({ libraryName: "React", query: "server components data fetching" })
query-docs({ libraryId: "/facebook/react", query: "useActionState and server actions", version: "19" })

// State management
resolve-library-id({ libraryName: "TanStack Query", query: "server state caching" })
query-docs({ libraryId: "/tanstack/query", query: "query invalidation and mutations", version: "5" })

// Styling
resolve-library-id({ libraryName: "Tailwind CSS", query: "container queries" })
query-docs({ libraryId: "/tailwindlabs/tailwindcss", query: "container queries and modern features", version: "3.4" })
```

### Testing Specialist
```javascript
// Vitest
resolve-library-id({ libraryName: "Vitest", query: "browser mode testing" })
query-docs({ libraryId: "/vitest/vitest", query: "browser mode and Playwright integration", version: "2" })

// Playwright
resolve-library-id({ libraryName: "Playwright", query: "parallel test execution" })
query-docs({ libraryId: "/microsoft/playwright", query: "parallel execution and sharding", version: "1.47" })
```

### Security Specialist
```javascript
// OWASP
resolve-library-id({ libraryName: "OWASP Cheat Sheets", query: "authentication best practices" })
query-docs({ libraryId: "/owasp/cheat-sheets", query: "authentication cheat sheet", version: "2024" })

// Crypto libraries
resolve-library-id({ libraryName: "libsodium", query: "secretbox encryption" })
query-docs({ libraryId: "/jedisct1/libsodium", query: "secretbox authenticated encryption", version: "1.0.18" })
```

### Low-Level Specialist
```javascript
// Rust
resolve-library-id({ libraryName: "Tokio", query: "async runtime tuning" })
query-docs({ libraryId: "/tokio-rs/tokio", query: "runtime configuration and tuning", version: "1.38" })

// C++
resolve-library-id({ libraryName: "CMake", query: "modern CMake target-based" })
query-docs({ libraryId: "/kitware/cmake", query: "modern CMake practices and targets", version: "3.29" })
```

### Game Dev Specialist
```javascript
// Unity
resolve-library-id({ libraryName: "Unity", query: "DOTS ECS performance" })
query-docs({ libraryId: "/unity-technologies/unity", query: "DOTS ECS and Burst Compiler", version: "2022.3" })

// Godot
resolve-library-id({ libraryName: "Godot", query: "GDExtension C++" })
query-docs({ libraryId: "/godotengine/godot", query: "GDExtension development", version: "4.3" })
```

### AI/ML Specialist
```javascript
// LLM integration
resolve-library-id({ libraryName: "LangChain", query: "RAG implementation" })
query-docs({ libraryId: "/langchain-ai/langchain", query: "RAG with vector stores", version: "0.2" })

// Vector DB
resolve-library-id({ libraryName: "Qdrant", query: "hybrid search" })
query-docs({ libraryId: "/qdrant/qdrant", query: "hybrid dense+sparse search", version: "1.10" })

// Local LLM
resolve-library-id({ libraryName: "llama.cpp", query: "server mode" })
query-docs({ libraryId: "/ggml-org/llama.cpp", query: "server mode and API", version: "b4500" })
```

### Cross-Platform Specialist
```javascript
// Build systems
resolve-library-id({ libraryName: "xmake", query: "cross-platform configuration" })
query-docs({ libraryId: "/xmake-io/xmake", query: "multi-platform targets and toolchains", version: "2.9" })

// FFI
resolve-library-id({ libraryName: "uniffi", query: "Rust to Kotlin/Swift bindings" })
query-docs({ libraryId: "/mozilla/uniffi-rs", query: "generating bindings for mobile", version: "0.28" })

// Android NDK
resolve-library-id({ libraryName: "Android NDK", query: "CMake integration" })
query-docs({ libraryId: "/android/ndk", query: "CMake and native library build", version: "r27" })
```

## Best Practices

### 1. One Concept Per Query
```bash
# BAD - too broad
query-docs({ libraryId: "/vercel/next.js", query: "routing and auth and caching" })

# GOOD - focused
query-docs({ libraryId: "/vercel/next.js", query: "app router nested layouts" })
query-docs({ libraryId: "/vercel/next.js", query: "server actions authentication" })
query-docs({ libraryId: "/vercel/next.js", query: "cache control headers" })
```

### 2. Include Version When Known
```bash
# If project uses specific version
query-docs({ libraryId: "/vercel/next.js", query: "app router", version: "14.2" })

# If unsure, omit for latest
query-docs({ libraryId: "/vercel/next.js", query: "app router" })
```

### 3. Use Specific Queries for Better Ranking
```bash
# Vague
query: "database"

# Specific
query: "Prisma PostgreSQL connection pool sizing for serverless"
```

### 4. Cite Sources in Outputs
When writing architecture.md or specialist outputs, cite Context7:
```markdown
## Technology Choice: Prisma ORM
**Source**: Context7 `/prisma/prisma` v5.18 - "Connection pool configuration"
**Rationale**: Prisma's connection pooling handles serverless cold starts...
```

## Integration with Orchestrator Workflow

### Phase 2: Architecture
```markdown
## Technology Stack Decisions

### Database: PostgreSQL + Prisma
- **Validation**: Context7 `/prisma/prisma` v5.18
- **Key Findings**: 
  - Connection pooling via `datasource db { provider = "postgresql" url = env("DATABASE_URL") }`
  - Serverless optimizations: `prisma generate --no-engine`
- **Alternative Considered**: Drizzle ORM - Context7 `/drizzle-team/drizzle-orm` - lighter but less migration tooling
```

### Phase 3: Specialist Prompts
Include Context7 guidance in each specialist prompt:
```markdown
## Library Documentation
Use Context7 for current APIs:
- resolve-library-id for library identification
- query-docs for specific implementation patterns
- Always cite version and source in your outputs
```

## Common Library IDs Reference

| Library | Context7 ID | Common Versions |
|---------|-------------|-----------------|
| React | `/facebook/react` | 18, 19 |
| Next.js | `/vercel/next.js` | 14, 15 |
| Vue | `/vuejs/core` | 3 |
| Svelte | `/sveltejs/svelte` | 4, 5 |
| TypeScript | `/microsoft/typescript` | 5 |
| Tailwind | `/tailwindlabs/tailwindcss` | 3 |
| Prisma | `/prisma/prisma` | 5, 6 |
| Drizzle | `/drizzle-team/drizzle-orm` | 0.33 |
| PostgreSQL | `/postgres/postgres` | 16, 17 |
| Redis | `/redis/redis` | 7, 8 |
| Kafka | `/apache/kafka` | 3.7 |
| RabbitMQ | `/rabbitmq/rabbitmq-server` | 3.13 |
| Kubernetes | `/kubernetes/kubernetes` | 1.29 |
| Docker | `/docker/docker` | 25, 26 |
| Terraform | `/hashicorp/terraform` | 1.8 |
| GitHub Actions | `/actions/setup-node` | 4 |
| Vitest | `/vitest/vitest` | 1, 2 |
| Playwright | `/microsoft/playwright` | 1.47 |
| Rust | `/rust-lang/rust` | 1.78, 1.79 |
| Tokio | `/tokio-rs/tokio` | 1.38 |
| Unity | `/unity-technologies/unity` | 2022.3, 6000 |
| Godot | `/godotengine/godot` | 4.2, 4.3 |
| llama.cpp | `/ggml-org/llama.cpp` | b4500 |
| LangChain | `/langchain-ai/langchain` | 0.1, 0.2 |
| Qdrant | `/qdrant/qdrant` | 1.9, 1.10 |
| xmake | `/xmake-io/xmake` | 2.8, 2.9 |
| uniffi | `/mozilla/uniffi-rs` | 0.27, 0.28 |

## Troubleshooting

| Issue | Solution |
|-------|----------|
| Library not found | Try alternate names (e.g., "Next.js" not "nextjs") |
| Old version returned | Specify `version` parameter explicitly |
| Irrelevant results | Make query more specific, single concept |
| Rate limited | Cache results, batch queries |
| No code examples | Add "with examples" or "code sample" to query |

## Caching Strategy

- Resolve library IDs once per session, cache results
- Query-docs results can be cached per specialist per library
- Store in `references/context7-cache/` as JSON
- Invalidate on version change or explicit refresh