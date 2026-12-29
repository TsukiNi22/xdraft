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

## [v1.1.0] - 2026-12-25

### Added
- Skeleton files of the design (`xdraft generate`, `Ctrl+Shift+G`): templates of the packs, never over a file
- Exports of the design or the map (`xdraft export`, `Ctrl+Shift+E`): JSON, XML, Mermaid, DOT, SVG, PNG, pseudocode tree, to a file or to a GitHub repository through `gh`
- `xdraft web --lan`: the editor for the phones of the local network and tailnet, over TLS with a pairing code, also held by its QR code and `xdraft://` link
- `web --lan`: a new device also needs a yes on the terminal of the computer (name and address shown, `y/N`, no by default, refused after 60 s or without a terminal); a device accepted once only needs the code; `--no-confirm` turns the question off
- Android application around the web editor, with touch editing of the canvas
- Windows: resource and manifest (UTF-8, long paths), UTF-8 console
- Windows: `setup.exe`, `install.ps1` and a zip with every DLL and licence; an update removes the files the new version no longer has
- CI: the Windows zip and setup run on Windows before anything is published
- Packaging: RPM, DEB, Arch and Windows files, `setup.sh`, bash / zsh / fish completions, desktop entry, third-party notices
- CI from the libx workflows: style, tests, packages, Android application, release, documentation
- HTML documentation and project graph
- Canvas of the window and the web page: several elements selected (`Shift`+click, rectangle, `Ctrl+A`), moved by drag or arrows and removed together, zoom buttons and `Ctrl` `+` / `-` / `0`, pinch on a touch screen
- Canvas: a double click names a new element or renames one on the drawing, an empty drawing has a button that creates the first element
- Window: the welcome page lists the recent projects, the size of the window is kept
- Web editor: the state of the connection is shown, it comes back by itself after a cut or a sleep, a resent change is applied once

### Changed
- A move on the canvas is an undo step
- A change made from a dialog opened on an older value is refused instead of overwriting the newer one
- Web editor: an ended session is said, with a button that reloads the page
- Requires libx 0.8.0: the wait for Ctrl+C, the count of the wrong tries of a pairing code, the session after a pairing and the Windows zip and setup come from it
- DEB and Arch packages are built in their own distribution, and every package is installed in a clean container before it is published
- The pairing page sends the code the Android application hands it; a pairing leaves the link of the start usable

### Fixed
- A text refused or not answered stays in its field, in the three editors
- Terminal editor: long lines and messages are wrapped, a summary too long for its field is never written back shortened
- A summary of several lines stays one line in the generated files
- The sources of tree-sitter are found by CMake once downloaded
- Windows: the uninstaller and `install.ps1 -Uninstall` delete only the files they installed, other files of the folder stay; `install.ps1` refuses a folder holding something else
- `web --lan` pairing: the code is valid 10 minutes for one phone, five wrong tries ban the address for 10 minutes, the code is typed on a pairing page or comes with the app link and its QR code (never in an `https://` URL), a client not paired reads that page only

## [1.0.0]

### Added
- Scan of an existing project (`xdraft link-project`, `xdraft scan`): C, C++, Python, Rust, JavaScript / TypeScript, with tree-sitter, and libclang for C and C++ when a `compile_commands.json` is found
- Gaps between the design and the code (`xdraft gaps`, `xdraft accept`), in the three editors and as an MCP reading tool
- Include cycles found by the scan, reported by the checks
- The former map is saved as a version before a scan changes it

## [0.4.0]

### Added
- Packs for web projects: JavaScript / TypeScript, React, HTML / CSS, REST / WebSocket, database, Docker, build / CI
- Custom packs: `xdraft packs new`, `use` and `drop`, beside `import` and `export`

## [0.3.0]

### Added
- Web editor (`xdraft web`): the same canvas, panels and shortcuts, served on the loopback behind a link that works once
- Packs: C and Rust

## [0.2.0]

### Added
- Qt node editor (`XDRAFT_GUI`), opened by default when a display exists: boxes and modules dragged on a canvas, their positions saved
- Several projects open in tabs; details, checks and proposals beside the canvas; edits made elsewhere picked up live
- Packs: C++ and Python

## [0.1.0]

### Added
- Model format in text files (`docs/dev/FORMAT.md`): design, map, layout, versions, history, proposals
- Neutral packs: object oriented and functional
- Checks: cycles, structure, semantics, project rules, trusted script rules
- Command line and terminal editor, with undo and redo
- MCP server on stdio or HTTP (loopback, token), with `none` / `read` / `propose` / `write` levels
