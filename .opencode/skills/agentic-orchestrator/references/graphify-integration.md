---
name: graphify-integration
description: Graphify query patterns and integration guide for the agentic-orchestrator skill
---

# Graphify Integration Guide

This document describes how to use Graphify effectively within the agentic-orchestrator workflow.

## Graphify Commands Reference

### Core Commands

| Command | Purpose | When to Use |
|---------|---------|-------------|
| `graphify query "<question>"` | Broad BFS context search | Understanding architecture, finding related code |
| `graphify query "<question>" --dfs` | Deep path tracing | Tracing specific call chains |
| `graphify path "<from>" "<to>"` | Dependency route | Finding integration points |
| `graphify explain "<symbol>"` | Node neighborhood | Understanding a specific component |
| `graphify <path> --update` | Incremental rebuild | Start of Phase 2, after major changes |
| `graphify <path> --force` | Full rebuild | After deleting files, major restructure |

### Query Patterns by Phase

#### Phase 1: Requirements Analysis
```bash
# Understand existing domain boundaries
graphify query "What are the main bounded contexts in this codebase?"
graphify query "Show me the module structure for [domain]"
graphify query "What are the god nodes (highly connected components)?"
```

#### Phase 2: Architecture & Planning
```bash
# Validate architecture against existing code
graphify query "How are API layers organized?"
graphify query "What database patterns are used?"
graphify path "auth-module" "new-feature-integration-point"
graphify explain "UserService"  # Understand existing service
graphify query "Show me cross-cutting concerns: logging, config, errors"
```

#### Phase 3: Specialist Execution
```bash
# Backend specialist
graphify query "How are database repositories structured?"
graphify path "UserRepository" "NewFeatureRepository"
graphify explain "DatabaseConnectionPool"

# Frontend specialist
graphify query "What state management pattern is used?"
graphify query "Show me the component hierarchy for [feature]"
graphify path "AppRoot" "NewComponentMountPoint"

# Testing specialist
graphify query "What test utilities and fixtures exist?"
graphify path "TestHelper" "NewTestModule"
graphify query "Show me integration test patterns"

# Cross-platform specialist
graphify query "How are platform abstractions organized?"
graphify explain "PlatformInterface"
graphify path "WindowsImpl" "AndroidImpl"
```

## Understanding Graphify Output

### Edge Types
- **EXTRACTED**: Direct AST-parsed relationships (imports, calls, inheritance)
- **INFERRED**: Resolved by Graphify (likely relationships, semantic links)
- **AMBIGUOUS**: Flagged by model pass (uncertain, needs verification)

### Trust Hierarchy
1. EXTRACTED edges - Highest confidence, use for hard dependencies
2. INFERRED edges - Good for architectural understanding, verify before relying
3. AMBIGUOUS edges - Treat as hints only, investigate manually

### Community Detection
Graphify identifies communities (clusters of related nodes). Use for:
- Identifying bounded contexts
- Finding natural module boundaries
- Understanding coupling between areas

```bash
# Communities are in graphify-out/graph.json under "communities"
# Each community has: id, nodes, summary, centrality
```

## Integration with Orchestrator Workflow

### At Phase 2 Start (Mandatory)
```bash
# Always run at beginning of architecture phase
graphify . --update
```
This ensures the graph reflects current codebase state.

### During Architecture Design
```bash
# 1. Get high-level overview
graphify query "What are the top-level architectural components and their relationships?"

# 2. Deep dive into relevant areas
graphify query "How does the [subsystem] module interact with the rest of the system?"

# 3. Find integration points
graphify path "ExistingAuthModule" "PlannedNewFeature"
graphify path "DatabaseLayer" "NewServiceIntegration"

# 4. Understand key components
graphify explain "CoreService"
graphify explain "EventBus"
```

### For Specialist Assignments
Include relevant graphify queries in each specialist's prompt:
```markdown
## Codebase Context
Run these graphify queries for your scope:
- graphify query "How are [domain] repositories structured?"
- graphify explain "[KeyExistingComponent]"
- graphify path "[ExistingIntegrationPoint]" "[YourNewComponent]"
```

## Graphify Output Locations

```
graphify-out/
├── graph.json          # Full queryable graph (nodes, edges, communities)
├── graph.html          # Interactive visualization
├── GRAPH_REPORT.md     # High-level summary with insights
├── .graphify_detect.json  # File detection results
├── .graphify_python      # Python interpreter path
└── wiki/               # Generated wiki (if --wiki used)
```

## Query Budget Management

- Default budget: 1500 tokens per query
- Use `--budget N` to adjust
- Prefer multiple focused queries over one broad query
- Combine with `--dfs` for deep traces, default BFS for broad context

## Best Practices

1. **Query early, query often** - Don't guess, ask the graph
2. **Cite sources** - Graphify returns file:line citations, include them
3. **Verify INFERRED/AMBIGUOUS** - Don't assume inferred edges are correct
4. **Update before planning** - Always `--update` at Phase 2 start
5. **Use communities** - They reveal natural boundaries for task decomposition
6. **Combine with grep** - Graphify for structure, grep for details

## Troubleshooting

| Issue | Solution |
|-------|----------|
| Stale graph | Run `graphify . --update` or `graphify . --force` |
| No graph.json | Run `graphify .` first to build |
| Query too broad | Narrow question, use `--dfs` for specific paths |
| Missing nodes | Check `.graphify_detect.json` for detected files |
| Slow queries | Reduce `--budget`, use more specific questions |

## MCP Server Alternative

For persistent sessions, can run Graphify MCP server:
```bash
graphify . --mcp
# Then configure in opencode.json MCP servers
```
This provides `graphify_query`, `graphify_path`, `graphify_explain` tools directly.