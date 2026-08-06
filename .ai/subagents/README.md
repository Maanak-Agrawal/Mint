# Mint Subagents

Custom Cursor subagents for this repository. Each file is a `.md` definition with YAML frontmatter and a system prompt body.

## Agents

| Agent | File | Purpose |
|-------|------|---------|
| Architecture Analysis | [architecture-analysis.md](./architecture-analysis.md) | Read-only architectural analysis: purpose, dependencies, invariants, risks, and documentation generation |
| Algorithm Analysis | [algorithm-analysis.md](./algorithm-analysis.md) | Deep algorithm analysis: correctness, complexity, memory, cache locality, scalability, test cases, and alternatives |

## Activation

Cursor discovers project subagents from `.cursor/agents/`. This folder is symlinked there:

```
.cursor/agents → ../.ai/subagents
```

To invoke an agent, ask Cursor to use it by name, e.g.:

```
Use the architecture-analysis subagent to analyze the allocator layer.
Use the algorithm-analysis subagent to analyze arena_alloc.
```

## Adding agents

1. Create a new `.md` file in this folder following the create-subagent format (`name`, `description` frontmatter + prompt body).
2. Add a row to the table above.
