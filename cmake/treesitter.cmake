# =========================
# Tree-sitter
# =========================
# Parser runtime and grammars of the scan, built from their pinned sources into one static library
include(FetchContent)

# SOURCE_SUBDIR names no folder: the sources are fetched, their own CMake is not used
# A macro: FetchContent_MakeAvailable gives <name>_SOURCE_DIR to its caller only
macro(xdraft_fetch name tag)
    FetchContent_Declare(
        ${name}
        URL https://github.com/tree-sitter/${name}/archive/refs/tags/${tag}.tar.gz
        SOURCE_SUBDIR none
    )
    FetchContent_MakeAvailable(${name})
    # Shipped with the program (install, Windows archive)
    configure_file(${${name}_SOURCE_DIR}/LICENSE ${CMAKE_BINARY_DIR}/licenses/LICENSE-${name}.txt COPYONLY)
endmacro()

xdraft_fetch(tree-sitter v0.25.10)
xdraft_fetch(tree-sitter-c v0.24.1)
xdraft_fetch(tree-sitter-cpp v0.23.4)
xdraft_fetch(tree-sitter-python v0.25.0)
xdraft_fetch(tree-sitter-rust v0.24.0)
xdraft_fetch(tree-sitter-javascript v0.25.0)
xdraft_fetch(tree-sitter-typescript v0.23.2)

add_library(${TARGET}_tree_sitter STATIC
    # Runtime
    ${tree-sitter_SOURCE_DIR}/lib/src/lib.c

    # Grammars
    ${tree-sitter-c_SOURCE_DIR}/src/parser.c
    ${tree-sitter-cpp_SOURCE_DIR}/src/parser.c
    ${tree-sitter-cpp_SOURCE_DIR}/src/scanner.c
    ${tree-sitter-python_SOURCE_DIR}/src/parser.c
    ${tree-sitter-python_SOURCE_DIR}/src/scanner.c
    ${tree-sitter-rust_SOURCE_DIR}/src/parser.c
    ${tree-sitter-rust_SOURCE_DIR}/src/scanner.c
    ${tree-sitter-javascript_SOURCE_DIR}/src/parser.c
    ${tree-sitter-javascript_SOURCE_DIR}/src/scanner.c
    ${tree-sitter-typescript_SOURCE_DIR}/typescript/src/parser.c
    ${tree-sitter-typescript_SOURCE_DIR}/typescript/src/scanner.c
    ${tree-sitter-typescript_SOURCE_DIR}/tsx/src/parser.c
    ${tree-sitter-typescript_SOURCE_DIR}/tsx/src/scanner.c
)
set_target_properties(${TARGET}_tree_sitter
    PROPERTIES
        C_STANDARD 11
)
target_include_directories(${TARGET}_tree_sitter
    SYSTEM PUBLIC ${tree-sitter_SOURCE_DIR}/lib/include
    PRIVATE ${tree-sitter_SOURCE_DIR}/lib/src
    PRIVATE ${tree-sitter-typescript_SOURCE_DIR}/typescript/src # tree_sitter/parser.h of common/scanner.h
)
target_compile_definitions(${TARGET}_tree_sitter PRIVATE _DEFAULT_SOURCE _POSIX_C_SOURCE=200112L _DARWIN_C_SOURCE)
target_compile_options(${TARGET}_tree_sitter PRIVATE -w) # third party code
