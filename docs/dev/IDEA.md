# xdraft: idea

Status: idea validated on 2026-12-23, no code. `(assumed)` = decided by the writer, not yet confirmed.

## Goal
Draft, check and keep up to date the architecture of a project, by nodes or text.
It works with or without a language. AI agents read or write it under permissions.

## Users
A developer starting a project, or taking over an existing one, often working with AI agents.

## What exists

| Tool | Strength | Missing |
| ---- | -------- | ------- |
| Mermaid, PlantUML, LikeC4, Structurizr | diagrams as text | no language rules, no real code |
| StarUML, Enterprise Architect (paid) | rich UML | heavy, no AI access, dated |
| Code-graph MCP servers (tree-sitter based) | real code, cycle detection | read-only, no design side |
| Blueprint-style editors | intuitive nodes | executable languages, tied to an engine |

Gap: design and real map in one local tool, language-aware checks, AI read and write.

## Three parts, one model
1. **Model**: text files, the single truth.
2. **Editor**: nodes (Qt and web) and tree (TTY).
3. **Map**: a scan of a linked project, compared with the design.

```text
design (yours) ──┐
                 ├── gaps listed, accepted one by one
map (scanned) ───┘   both versioned, with rollback
```
The linked project is only read. Skeletons are written to a folder you choose, never over existing files.

## Features

| Feature | Milestone |
| ------- | --------- |
| Model format, object and functional neutral modes, checks, CLI / TTY | M1 |
| MCP: compact read, controlled write | M1 |
| Qt node editor, several projects in tabs | M2 |
| Web editor with the same look and shortcuts | M3 |
| Node packs: C++, C, Rust, Python | M2-M3 |
| Node packs: web (list below) | M4 |
| Custom nodes, import / export of packs | M4 |
| Scan / link of a project, design-against-map diff, versions | M5 |
| Skeleton generation | M6 |
| Exports (list below), to a folder or GitHub | M6 |

- Web packs: JS / TS + Node, React, HTML / CSS + Tailwind, REST / WebSocket, database, Docker, build / CI.
- Exports: JSON, XML, Mermaid, DOT, SVG, PNG, pseudocode tree.

## Checks
Run live on every edit, on the design and on the map.

| Check | Note |
| ----- | ---- |
| Dependency cycles, circular includes / imports | exact |
| Recursion without a declared exit | a warning: termination cannot be proven in general |
| Missing interface methods, incoherent inheritance | exact on the model |
| Layer rules (`ui` must not touch `storage`) | your rules |
| Duplicates, unknown types, orphans, visibility | exact |
| Custom rules | declarative; script rules only after an explicit trust |

"Executing" the architecture means walking its graph to find problems. It never runs code.

## Model on disk
```text
<project>.xdraft/
  project.toml          languages, packs, rules
  design/<module>/...   one TOML file per element, folders = modules
  map/<module>/...      same shape, generated
  layout/               node positions, apart so diffs stay clean
  packs/                custom node packs
```
TOML `(assumed)`. The folder can live in the project, apart, or in its own git repository.

## Node packs
A pack is data: node types, fields, ports, allowed links, checks, skeleton templates. Adding a language means adding
a pack and, for scanning, a parser.

## MCP
- Read: compact outline by module and depth, checks, gaps.
- Write: typed operations, shown as a diff.
- Levels per project: none, read, propose `(assumed default)`, write.

## Platforms

| Front-end | Linux | Windows | Android | macOS |
| --------- | :---: | :-----: | :-----: | :---: |
| TTY + CLI + MCP | first | next | - | not a target |
| Qt editor | first | next | - | not a target |
| Web editor | M3 | next | - | browser only |
| APK (web editor, light editing) | - | - | M6 | - |

Two editors (Qt and web) were chosen. That doubles the editor work. To keep them alike: every edit is an operation
of the core, one set of design tokens and shortcuts, parity checked by shared scenarios.

## Architecture
```text
include/xdraft/ and src/xdraft/
  model/       elements/, links/, store/, history/, diff/
  check/       engine/, rules/{neutral,cpp,c,rust,python,web}/
  pack/        loader/, builtin/
  scan/        parser interface, treesitter/, libclang/
  generate/    skeleton/, export/
  mcp/         tools/, permissions/
  ui/{gui,tty}/
web/           editor
packs/         neutral/, cpp/, c/, rust/, python/, web/
tests/
```

## Reused

| From | What |
| ---- | ---- |
| xnote | graph renderer and layout ideas (3D / 2D graph), MCP plan |
| xcluster | permission model, MCP server experience |
| libx | ui, web, app, MCP helper if added |

xdraft stays a separate application: inside xnote or xcluster it would make either much bigger for little gain. xnote
can display an export.

## Libraries

| Need | Choice | Licence |
| ---- | ------ | ------- |
| Parsing | tree-sitter and its grammars | MIT |
| Precise C++ | libclang with `compile_commands.json` `(assumed)` | Apache 2.0 + LLVM exception |
| Qt node editor | own scene, or QtNodes `(to check)` | BSD |

## Security
- A scanned project and an imported pack are untrusted: parsing only, no script run, no network.
- MCP listens on loopback with a token; every write is logged with its author.
- Exports and GitHub pushes are asked for; the design may describe private code.

## Risks

| Risk | Answer |
| ---- | ------ |
| Too broad: weaker than each specialised tool | M1 narrow and useful alone |
| Map imprecise (templates, macros, dynamic calls) | show confidence, never claim complete |
| Two editors drift | shared operations and tokens |
| Design goes stale | gap view and one-click accept |

## Decisions

| Round | Decision |
| ----- | -------- |
| 1 | Name `xdraft`; model + node editor + code analysis; separate application |
| 1 | Skeletons; live checks; never edits the linked project |
| 1 | Neutral, C++, C, Rust, Python, web |
| 2 | Qt + web editors, alike; design and map apart; all web packs |

## Open points
- UML import (XMI, PlantUML): parked.
- Several people editing one model: not asked, not planned.
