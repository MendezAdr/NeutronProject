# Agentic Orchestrator - AGENTS.md Integration

This file integrates the agentic-orchestrator skill with OpenCode's agent system. Add this to your project's AGENTS.md or include it.

## Agent Definitions

All agents are defined in `.opencode/agents/` and loaded automatically by OpenCode.

### Primary Agent: orchestrator
```yaml
# .opencode/agents/orchestrator.md (already created)
description: "Transforms requirements into architecture, implementation plans, and specialist assignments. Use after requirements-analyst produces requirements-spec.md."
mode: "subagent"
model: "anthropic/claude-opus-4-20250514"
```

### Subagents (Specialists)

All 10 specialists are defined as subagents:
- requirements-analyst
- orchestrator
- backend-specialist
- frontend-specialist
- testing-specialist
- security-specialist
- lowlevel-specialist
- gamedev-specialist
- ai-specialist
- crossplatform-specialist

## OpenCode Configuration

Add to your `.opencode/opencode.json` or `opencode.jsonc`:

```json
{
  "agent": {
    "requirements-analyst": {
      "description": "Analyzes user requests to extract complete, unambiguous requirements with acceptance criteria.",
      "mode": "subagent",
      "model": "anthropic/claude-opus-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": false, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "orchestrator": {
      "description": "Transforms requirements into architecture, implementation plans, and specialist assignments.",
      "mode": "subagent",
      "model": "anthropic/claude-opus-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": false, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "backend-specialist": {
      "description": "Implements backend systems: APIs, databases, auth, caching, messaging, microservices.",
      "mode": "subagent",
      "model": "anthropic/claude-sonnet-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": true, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "frontend-specialist": {
      "description": "Implements frontend systems: UI components, state management, performance, accessibility.",
      "mode": "subagent",
      "model": "anthropic/claude-sonnet-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": true, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "testing-specialist": {
      "description": "Designs and implements comprehensive testing: unit, integration, e2e, contract, performance.",
      "mode": "subagent",
      "model": "anthropic/claude-sonnet-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": true, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "security-specialist": {
      "description": "Performs security analysis: threat modeling, secure code review, vulnerability assessment.",
      "mode": "subagent",
      "model": "anthropic/claude-opus-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": false, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "lowlevel-specialist": {
      "description": "Implements systems programming: C/C++/Rust/Zig, memory management, concurrency, compiler internals.",
      "mode": "subagent",
      "model": "anthropic/claude-sonnet-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": true, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "gamedev-specialist": {
      "description": "Implements game systems: engines, rendering, physics, networking, asset pipelines.",
      "mode": "subagent",
      "model": "anthropic/claude-sonnet-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": true, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "ai-specialist": {
      "description": "Implements AI/ML systems: LLM integration, RAG, model deployment, MLOps, evaluation.",
      "mode": "subagent",
      "model": "anthropic/claude-opus-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": true, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    },
    "crossplatform-specialist": {
      "description": "Implements cross-platform compatibility: Windows/Linux/Android/iOS abstractions, FFI/JNI, build systems.",
      "mode": "subagent",
      "model": "anthropic/claude-sonnet-4-20250514",
      "temperature": 0.1,
      "tools": { "read": true, "write": true, "edit": true, "bash": true, "grep": true, "glob": true, "webfetch": true, "websearch": true, "execute": true }
    }
  },
  "permission": {
    "skill": {
      "agentic-orchestrator": "allow"
    }
  }
}
```

## Skill Invocation

### Manual Invocation
```bash
opencode
# In OpenCode:
skill({ name: "agentic-orchestrator" })
```

### Command-Line Invocation
```bash
opencode run --agent orchestrator "Build a cross-platform note-taking app with offline sync"
```

### With Custom Model
```bash
opencode run --model "anthropic/claude-opus-4-20250514" --agent orchestrator "Your request"
```

## Graphify Integration

The skill expects Graphify to be installed and configured:

```bash
# Install Graphify
uv tool install graphifyy

# Install OpenCode integration
graphify opencode install --project

# Build initial graph
graphify .
```

This creates:
- `.opencode/plugins/graphify.js` - Plugin for graph reminders
- `AGENTS.md` section - Graphify usage guidance
- `.opencode/skills/graphify/SKILL.md` - Graphify skill

## Context7 Integration

Context7 is used via MCP. Ensure MCP server is configured:

```json
// ~/.config/opencode/mcp.json or project .opencode/mcp.json
{
  "mcpServers": {
    "context7": {
      "command": "npx",
      "args": ["-y", "@context7/mcp-server"]
    }
  }
}
```

Or use the hosted version:
```json
{
  "mcpServers": {
    "context7": {
      "url": "https://api.context7.com/mcp"
    }
  }
}
```

## Session Workflow

### 1. Start New Orchestration
```bash
SESSION_ID=$(date -u +%Y%m%dT%H%M%SZ)
mkdir -p .agent/$SESSION_ID
```

### 2. Run Orchestration
```bash
opencode run --agent orchestrator "Your complex request here"
```

### 3. Monitor Progress
- Check `references/` for phase outputs
- Check `references/specialist-outputs/<name>/` for specialist work
- Check `references/specialist-outputs/<name>/blockers.md` for issues

### 4. Review Results
- `references/integration-report.md` - Conflict resolution, test results
- `references/final-deliverables.md` - Complete deliverable inventory

### 5. Continue Session
```bash
opencode -c  # Continue last session
# or
opencode -s ses_xxxxxxxxxxxx  # Resume specific session
```

## Directory Structure

After running, your project will have:

```
project/
├── .opencode/
│   ├── skills/agentic-orchestrator/
│   ├── agents/*.md
│   ├── plugins/graphify.js
│   └── opencode.json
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
│       ├── gamedev/
│       ├── ai/
│       └── crossplatform/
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

## Permissions

The skill requires these tool permissions for agents:

| Agent | read | write | edit | bash | execute |
|-------|------|-------|------|------|---------|
| requirements-analyst | ✅ | references/ | references/ | ❌ | context7, graphify |
| orchestrator | ✅ | references/ | references/ | ❌ | context7, graphify |
| backend-specialist | ✅ | scope + outputs | scope + outputs | ✅ | context7, graphify |
| frontend-specialist | ✅ | scope + outputs | scope + outputs | ✅ | context7, graphify |
| testing-specialist | ✅ | tests/ + outputs | tests/ + outputs | ✅ | context7, graphify |
| security-specialist | ✅ | outputs only | outputs only | ❌ | context7, graphify |
| lowlevel-specialist | ✅ | scope + outputs | scope + outputs | ✅ | context7, graphify |
| gamedev-specialist | ✅ | scope + outputs | scope + outputs | ✅ | context7, graphify |
| ai-specialist | ✅ | scope + outputs | scope + outputs | ✅ | context7, graphify |
| crossplatform-specialist | ✅ | scope + outputs | scope + outputs | ✅ | context7, graphify |

## Troubleshooting

### Agents Not Found
```bash
# Verify agent files exist
ls -la .opencode/agents/

# Restart OpenCode
opencode --reset
```

### Skill Not Auto-Invoking
```bash
# Check skill discovery
skill({ name: "agentic-orchestrator" })

# Check description matches your request
grep "description:" .opencode/skills/agentic-orchestrator/SKILL.md
```

### Graphify Plugin Errors
```bash
# Reinstall
graphify claude uninstall
graphify opencode install --project

# Check plugin loads
cat .opencode/plugins/graphify.js
```

### MCP Connection Issues
```bash
# Test MCP
opencode mcp list
opencode mcp test context7
```

## Customization

### Modify Specialist Models
Edit `.opencode/agents/<name>.md`:
```yaml
model: "openai/gpt-5"  # or your preferred model
```

### Add Project-Specific Agents
Create `.opencode/agents/custom-agent.md`:
```markdown
---
description: "Your custom agent description"
mode: "subagent"
model: "anthropic/claude-sonnet-4-20250514"
---
# Custom Agent
Your instructions...
```

### Extend Templates
Modify `templates/*.template.md` for your project's documentation standards.

## Version Compatibility

- OpenCode: >= 1.0
- Graphify: >= 0.8 (for opencode install --project)
- Context7 MCP: Latest
- Rust: 1.79+ (for cross-platform core)
- xmake: 2.9+

## License

MIT - See skill's LICENSE file.