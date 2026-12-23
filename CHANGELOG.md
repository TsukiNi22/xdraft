# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

| Scope | Content |
| ----- | ------- |
| `In Progress` | Work that hasn't been completed yet (typically listed under [pre-release]) |
| `Added`       | New features, files, or sections introduced in this release |
| `Removed`     | Existing features, files, or sections that have been deleted |
| `Changed`     | Existing features or sections that were modified (behavior, structure, or content) |
| `Fixed`       | Bugs or issues that have been resolved |

---

## [0.1.0]

### Added
- Model format in text files (`docs/dev/FORMAT.md`): design, map, layout, versions, history, proposals
- Neutral packs: object oriented and functional
- Checks: cycles, structure, semantics, project rules, trusted script rules
- Command line and terminal editor, with undo and redo
- MCP server on stdio or HTTP (loopback, token), with `none` / `read` / `propose` / `write` levels
