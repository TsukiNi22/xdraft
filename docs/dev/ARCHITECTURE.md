# Architecture

Rules: [common architecture of xsuite](https://github.com/TsukiNi22/libx/blob/main/docs/dev/ARCHITECTURE.md).

```text
xdraft/
├── include/xdraft/ · src/xdraft/ · tests/
│   ├── core/                 no interface
│   │   ├── model/            elements, links, store, operations, history, diff
│   │   ├── view/             boxes, links and the tree of both node editors
│   │   ├── check/            engine; rules per language
│   │   ├── pack/             node pack loader, import, export
│   │   ├── scan/             parser interface: tree-sitter, libclang
│   │   ├── generate/         skeletons; exports/: the file formats and GitHub
│   │   └── mcp/              tools, permissions
│   ├── platform/windows/     resource and manifest
│   └── ui/
│       ├── shared/           state of an open project, the same for both node editors
│       ├── cli/              command line
│       ├── tty/              tree, checks, exports
│       ├── gui/              Qt node editor
│       └── web/              server of the web node editor: access, state, actions, LAN pairing
├── cmake/                    tree-sitter fetch, completions, MinGW toolchain
├── packaging/                desktop entry, icon
├── web/app/                  page of the web node editor, packed into the binary
├── android/                  shell around the web editor
├── packs/                    neutral/, cpp/, c/, rust/, python/, web/ (data only)
└── docs/                     HTML documentation; dev/: idea, format, architecture, manual tests
```
Both editors send the same `model/` operations and read the same design values.

| Replaced by libx | In xdraft |
| ---------------- | --------- |
| `ui`, `web`, `design/` | theme, shortcuts and texts of both editors |
| `net` | local server of the web editor and MCP transport |
| `app`, `suite` | settings, logs, packaging |
| `term` | TUI widgets |
