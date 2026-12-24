#!/usr/bin/env bash
#
# Edition:
##  24/12/2026 by Tsukini
#
# File Name:
##  bundle_windows.sh
#
# File Description:
##  Cross compile xdraft.exe (MinGW-w64), pack it with the node packs, the licences and every dll it needs (stripped):
##  dist/xdraft-windows-x64.zip, and with --installer the setup: dist/xdraft-windows-x64-setup.exe (NSIS, LZMA)
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SYSROOT="${MINGW_SYSROOT:-/usr/x86_64-w64-mingw32/sys-root/mingw}"
BUILD="$ROOT/build-windows"
DIST="$ROOT/dist/xdraft-windows-x64"
ZIP="$ROOT/dist/xdraft-windows-x64.zip"
SETUP="$ROOT/dist/xdraft-windows-x64-setup.exe"
OBJDUMP="${OBJDUMP:-x86_64-w64-mingw32-objdump}"
STRIP="${STRIP:-x86_64-w64-mingw32-strip}"
MAKENSIS="${MAKENSIS:-makensis}" # (mingw32-nsis)
BUILD_EXE=1
INSTALLER=0

usage() {
    echo "Usage: scripts/bundle_windows.sh [--no-build] [--installer]"
    echo "  --no-build   pack the xdraft.exe already built in build-windows/"
    echo "  --installer  also build the setup (NSIS: mingw32-nsis, MAKENSIS=<command> for another makensis)"
    echo "  JOBS=<n>     compile jobs (default: every core)"
    exit 1
}

for arg in "$@"; do
    case "$arg" in
        --no-build) BUILD_EXE=0 ;;
        --installer) INSTALLER=1 ;;
        -h|--help) usage ;;
        *) echo "Error: unknown argument '$arg'" >&2; usage ;;
    esac
done

die() { echo "bundle_windows: $*" >&2; exit 1; }
QT_PLUGINS="$SYSROOT/lib/qt6/plugins"
[[ -d "$SYSROOT/bin" ]] || die "MinGW sysroot not found ($SYSROOT)"
[[ -f "$QT_PLUGINS/platforms/qwindows.dll" ]] || die "Qt 6 for MinGW missing (mingw64-qt6-qtbase)"
[[ -f "$QT_PLUGINS/iconengines/qsvgicon.dll" ]] || die "Qt 6 SVG for MinGW missing (mingw64-qt6-qtsvg)"
command -v "$OBJDUMP" > /dev/null || die "$OBJDUMP missing (mingw64-binutils)"
command -v zip > /dev/null || die "zip missing"
command -v "$STRIP" > /dev/null || die "$STRIP missing (mingw64-binutils)"
command -v rpm > /dev/null || die "rpm missing (licences of the shipped dlls)"
if [[ "$INSTALLER" -eq 1 ]]; then
    command -v "${MAKENSIS%% *}" > /dev/null || die "makensis missing (sudo dnf install mingw32-nsis)"
fi

# Build: as the packages, C++ is read with tree-sitter only
if [[ "$BUILD_EXE" -eq 1 ]]; then
    cmake -S "$ROOT" -B "$BUILD" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchain/mingw-w64.cmake" \
        -DCMAKE_BUILD_TYPE=Optimized -DXDRAFT_LIBCLANG=OFF -DCMAKE_RUNTIME_OUTPUT_DIRECTORY="$BUILD"
    cmake --build "$BUILD" --target xdraft --parallel "${JOBS:-$(nproc)}"
fi
[[ -f "$BUILD/xdraft.exe" ]] || die "xdraft.exe not built"

imports() { "$OBJDUMP" -p "$1" | sed -n 's/^\s*DLL Name: //p'; }

# A dll out of the sysroot must be one of Windows: an api set, or a dll MinGW has an import library for
windows_dll() {
    local name="${1,,}"
    [[ "$name" == api-ms-win-* || "$name" == ext-ms-* || -f "$SYSROOT/lib/lib${name%.*}.a" ]]
}

# Without it the window is silently left out of the build
listed="$(imports "$BUILD/xdraft.exe")"
grep -qx "Qt6Widgets.dll" <<< "$listed" || die "xdraft.exe was built without the Qt editor (x::ui of mingw64-libx)"

# The exe, the packs, the Qt plugins it loads at run time, then every dll they import (recursively, from the sysroot).
# No tls plugin: the program has no Qt Network, its TLS is OpenSSL, imported by the exe
rm -rf "$DIST"
mkdir -p "$DIST/platforms" "$DIST/styles" "$DIST/iconengines" "$DIST/imageformats" "$DIST/packs" "$DIST/licenses"
cp "$BUILD/xdraft.exe" "$DIST/"
cp -r "$ROOT/packs/." "$DIST/packs/"
cp "$QT_PLUGINS/platforms/qwindows.dll" "$DIST/platforms/"
cp "$QT_PLUGINS"/styles/*.dll "$DIST/styles/"
cp "$QT_PLUGINS/iconengines/qsvgicon.dll" "$DIST/iconengines/"
cp "$QT_PLUGINS/imageformats/qsvg.dll" "$DIST/imageformats/"

declare -A seen=()
unresolved=()
queue=("$DIST/xdraft.exe" "$DIST"/*/*.dll) # every plugin, whatever it imports
while [[ ${#queue[@]} -gt 0 ]]; do
    file="${queue[0]}"
    queue=("${queue[@]:1}")
    listed="$(imports "$file")"
    for dll in $listed; do
        [[ -n "${seen[$dll]:-}" ]] && continue
        seen[$dll]=1
        if [[ -f "$SYSROOT/bin/$dll" ]]; then
            cp "$SYSROOT/bin/$dll" "$DIST/"
            queue+=("$DIST/$dll")
        elif ! windows_dll "$dll"; then
            unresolved+=("$dll (needed by ${file#"$DIST/"})")
        fi
    done
done
[[ ${#unresolved[@]} -eq 0 ]] || die "unresolved dll: ${unresolved[*]}"

# Licences of what is shipped: every package owning a shipped dll, its licence texts when the package has them
declare -A packages=()
while IFS= read -r dll; do
    origin="$(find "$SYSROOT/bin" "$QT_PLUGINS" -name "$dll" -print -quit)"
    package="$(rpm -qf --qf '%{NAME}' "$origin")" || die "no package owns $dll: licence unknown"
    packages[$package]=1
done < <(find "$DIST" -name '*.dll' -printf '%f\n')
for package in "${!packages[@]}"; do
    rpm -q --qf '%{NAME} %{VERSION}: %{LICENSE} (%{URL})\n' "$package" >> "$DIST/licenses/THIRD_PARTY.txt"
    # A MinGW package without a licence file (openssl, zlib): the text of the native one is the same
    for owner in "$package" "${package#mingw64-}-libs" "${package#mingw64-}"; do
        texts="$(rpm -qL "$owner" 2> /dev/null)" && [[ -n "$texts" ]] && break
    done
    while IFS= read -r text; do
        if [[ -f "$text" ]]; then
            mkdir -p "$DIST/licenses/$package"
            cp "$text" "$DIST/licenses/$package/"
        fi
    done <<< "$texts"
done
sort -o "$DIST/licenses/THIRD_PARTY.txt" "$DIST/licenses/THIRD_PARTY.txt"

# Licences of what is linked into the program: the notices, and the texts of the fetched tree-sitter sources
cp "$BUILD"/licenses/*.txt "$DIST/licenses/"
cp "$ROOT/scripts/install.ps1" "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "$DIST/"
printf '[Paths]\nPlugins = .\n' > "$DIST/qt.conf"

# No debug symbols in what is shipped
find "$DIST" \( -name "*.dll" -o -name "*.exe" \) -exec "$STRIP" --strip-unneeded {} +

(cd "$ROOT/dist" && rm -f "$ZIP" && zip -qr "$ZIP" xdraft-windows-x64)
echo "bundle_windows: $ZIP ($(du -h "$ZIP" | cut -f1))"

# Installer: the same files, LZMA solid
if [[ "$INSTALLER" -eq 1 ]]; then
    # shellcheck disable=SC2016 # ${TARGET} is the text of CMakeLists.txt
    VERSION="$(sed -n 's/^project(${TARGET} VERSION \([0-9.]*\) .*/\1/p' "$ROOT/CMakeLists.txt")"
    [[ -n "$VERSION" ]] || die "version not found in CMakeLists.txt"
    # What the uninstaller removes: the files of the bundle, then their folders (deepest first, only when empty)
    FILES="$ROOT/dist/xdraft-windows-x64-uninstall.nsh"
    {
        find "$DIST" -type f -printf '%P\n' | sed 's/\$/$$/g; s|/|\\|g; s/.*/Delete "$INSTDIR\\&"/'
        find "$DIST" -mindepth 1 -depth -type d -printf '%P\n' | sed 's/\$/$$/g; s|/|\\|g; s/.*/RMDir "$INSTDIR\\&"/'
    } > "$FILES"
    # shellcheck disable=SC2086 # MAKENSIS may be a command with its arguments (a wrapper)
    $MAKENSIS -V2 -DVERSION="$VERSION" -DSOURCE="$DIST" -DFILES="$FILES" -DOUTFILE="$SETUP" "$ROOT/packaging/windows/xdraft.nsi"
    echo "bundle_windows: $SETUP ($(du -h "$SETUP" | cut -f1))"
fi
