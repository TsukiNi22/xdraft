# xdraft

> [!TIP]
> Documentation [TsukiNi22/xdraft](https://tsukini22.github.io/xdraft/docs/) (v1.1.0).

Designs, checks and maps the architecture of a project, readable and writable by an AI.

> [!NOTE]
> In development: nothing is released yet.

### Table of Contents
 - [Features](#features)
 - [Dependencies](#dependencies)
 - [Packages](#packages)
 - [Quick Setup 1 (All)](#quick-setup---1-all)
 - [Quick Setup 2 (Limited)](#quick-setup---2-limited)
 - [Windows](#windows)
 - [Usage](#usage)
 - [Unit tests](#unit-tests)
 - [Workflows/Release](#workflowsrelease)
 - [License](#license)

## Features
- **Model:** text files, diffable, the single truth
- **Editors:** terminal, Qt node canvas, web page, Android application
- **Checks:** cycles, missing methods, layer rules, your own rules
- **AI:** MCP server with `none`, `read`, `propose` and `write` levels
- **Map:** C, C++, Python, Rust, JavaScript, TypeScript scan, gaps with design
- **Output:** skeleton files, JSON, XML, Mermaid, DOT, SVG, PNG, pseudocode

## Dependencies
> [!CAUTION]
> This project's license does not apply to the content of the dependencies used by `xdraft`.

| Name + Link | Status | Last Update |
| ----------- | ------ | ----------- |
| [libutils](https://github.com/TsukiNi22/libutils) | ![](https://github.com/TsukiNi22/libutils/actions/workflows/dispatch.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libutils) |
| [libx](https://github.com/TsukiNi22/libx) | ![](https://github.com/TsukiNi22/libx/actions/workflows/ci.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libx) |

Build requirements (only needed for the [Quick Setup 1](#quick-setup---1-all)):

| Name | Version | Fedora (`dnf`) | Debian/Ubuntu (`apt`) |
| ---- | ------- | -------------- | --------------------- |
| clang | C++20 | `clang` | `clang` |
| CMake | 3.20 | `cmake` | `cmake` |
| Git | 2 | `git` | `git` |
| libutils | 5.0 | `libutils` | from sources |
| libx | 0.8 | `libx` | from sources |
| OpenSSL | 3.0 | `openssl-devel` | `libssl-dev` |
| nlohmann/json | 3 | `json-devel` | `nlohmann-json3-dev` |
| toml++ | 3 | `tomlplusplus-devel` | `libtomlplusplus-dev` |
| Python | 3 | `python3` | `python3` |
| Qt (window) | 6.5 | `libx-ui-dev` | `qt6-base-dev` |
| libclang (optional) | 17 | `clang-devel` | `libclang-dev` |

CMake downloads tree-sitter and its grammars while configuring.

## Packages
> [!NOTE]
> `<name>-pre` is the pre-release of `<name>`.

| File Name | Content |
| --------- | ------- |
| `xdraft` | program, packs, completions, desktop entry |
| `mingw64-xdraft` | Windows build in the MinGW sysroot |
| `xdraft-windows-x64-setup.exe` | Windows installer |
| `xdraft-windows-x64.zip` | Windows program, packs and DLLs |
| `xdraft.apk` | Android application |

Packages read C++ with tree-sitter only; a source build also uses libclang.

## Quick Setup - 1 (all)
> Setup into `/usr/local`

### Clone the repository
```bash
git clone https://github.com/TsukiNi22/xdraft.git
cd xdraft
```

### Build & install
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Optimized
sudo cmake --build build --target install --parallel $(nproc)
```

## Quick Setup - 2 (Limited)
> Setup into `/usr`

> [!WARNING]
> Fedora, Debian and Arch based distributions only, once the first release is out.

The script adds the package repository, imports its key, then installs `xdraft`.

```bash
curl -fsSL https://raw.githubusercontent.com/TsukiNi22/xdraft/main/setup.sh | bash -s -- --install
```

or with `wget`:
```bash
wget -qO- https://raw.githubusercontent.com/TsukiNi22/xdraft/main/setup.sh | bash -s -- --install
```

| Argument | Effect |
| -------- | ------ |
| `--install` | install `xdraft` after adding its repository |
| `--no-sudo` | run as root without `sudo` |
| `--pre` | the pre-release package (`xdraft-pre`) |

## Windows

Download from the [latest release](https://github.com/TsukiNi22/xdraft/releases/latest) and check it against `SHA256SUMS` (`Get-FileHash`):

| File | Install |
| ---- | ------- |
| `xdraft-windows-x64-setup.exe` | all users, PATH, Start menu; silent: `/S` |
| `xdraft-windows-x64.zip` | portable, or `install.ps1` for the current user |

```powershell
.\install.ps1                 # from the unzipped folder
.\install.ps1 -Uninstall      # remove the installed files, yours stay
```

> [!NOTE]
> Nothing is signed: SmartScreen warns on the first start (*More info*, then *Run anyway*).

> [!NOTE]
> Windows Firewall asks on the first `xdraft web --lan`: allow private networks for the phones.

**Limits:** C++ is scanned with tree-sitter only (no libclang). Script rules need `python` on the `PATH`.

**Cross build from Linux:** MinGW-w64 toolchain, `mingw64-libx*` and the `mingw64-` packages of the [dependencies](#dependencies).
The zip and the setup come from the scripts of a libx checkout (`mingw32-nsis`, `mingw64-qt6-qtsvg`).

```bash
LIBX=../libx
cmake -S . -B build-windows -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Optimized \
    -DXDRAFT_LIBCLANG=OFF -DCMAKE_RUNTIME_OUTPUT_DIRECTORY=$PWD/build-windows
cmake --build build-windows --parallel 4
bash $LIBX/ci/scripts/bundle-windows.sh build-windows/xdraft.exe dist/xdraft-windows-x64.zip \
    packs LICENSE THIRD_PARTY_NOTICES.md build-windows/licenses scripts/install.ps1
bash $LIBX/ci/scripts/make-setup.sh --name xdraft --license LICENSE --icon src/xdraft/platform/windows/xdraft.ico \
    --shortcut 'xdraft|gui' --path dist/xdraft-windows-x64.zip
```

## Usage
```bash
xdraft new shop --packs object,python     # create shop/shop.xdraft
cd shop
xdraft add core/Store class               # an element of the module core
xdraft member core/Store "- count: int"
xdraft check                              # 1 when the model has errors
xdraft                                    # editor: window, or terminal without display
xdraft web                                # the same editor in a browser
xdraft web --lan                          # also for phones: pairing code, then yes on this terminal
xdraft link-project ../src && xdraft scan # map of existing code, then `xdraft gaps`
xdraft mcp                                # MCP server for an AI agent
xdraft generate ../out                    # skeleton files, never over a file
xdraft export mermaid design.mmd
```

Every command and option: `xdraft --help`.

> [!IMPORTANT]
> A new phone needs the code, then `y` in the terminal within 60 s. Without a terminal it is refused.
> `--no-confirm` takes the code alone. Accepted devices are in `pairing/devices.json` of the data folder: delete it to forget them.

## Unit tests
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --parallel $(nproc)
ctest --test-dir build
```

What needs a screen, a phone or an AI client: [manual tests](docs/dev/MANUAL-TESTS.md).

## Workflows/Release
### Workflows
- `ci.yml`: style, tests, packages, Windows setup test, Android application, release, documentation
- `[packages]` in the head commit message: packages and application built and tested, nothing published

### Pre-Release (unstable)
Tag `vX.Y.Z-pre`.

### Release (stable)
Tag `vX.Y.Z`.

## License
[MIT](LICENSE), third-party code in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
