cmake_minimum_required(VERSION 3.20)
set(TARGET xdraft)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_C_COMPILER clang) # tree-sitter and its grammars
project(${TARGET} VERSION 1.1.0 LANGUAGES C CXX)

# =========================
# Options
# =========================
option(XDRAFT_STABLE_RELEASE "Channel as stable release" OFF)
option(XDRAFT_GUI "Build the Qt node editor, when Qt and x::ui are there" ON)
option(XDRAFT_LIBCLANG "Read C++ with libclang and compile_commands.json, when it is there" ON)
option(BUILD_TESTS "Build unit tests" OFF)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
if(WIN32)
    add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
find_package(libx 0.6 CONFIG REQUIRED COMPONENTS app design security net web mcp term) # xsuite library
if(XDRAFT_GUI)
    find_package(libx 0.6 CONFIG QUIET OPTIONAL_COMPONENTS ui) # Qt6 widgets of the node editor
    if(NOT TARGET x::ui)
        message(STATUS "x::ui not found: xdraft is built without the Qt editor")
    endif()
endif()

if(XDRAFT_LIBCLANG)
    find_path(LIBCLANG_INCLUDE clang-c/Index.h HINTS /usr/lib64/llvm/include /usr/lib/llvm/include)
    find_library(LIBCLANG_LIBRARY NAMES clang libclang HINTS /usr/lib64/llvm/lib64 /usr/lib/llvm/lib)
    if(NOT LIBCLANG_INCLUDE OR NOT LIBCLANG_LIBRARY)
        message(STATUS "libclang not found: C++ is read by tree-sitter only")
    endif()
endif()

# ccache
find_program(CCACHE_PROGRAM ccache)
if (CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

# =========================
# Warnings
# =========================
add_compile_options(
    -W
    -Wall
    -Wextra
    -Wpedantic
    -Wunused-parameter
    -Wshadow
    -Wuninitialized
)

# =========================
# Sources
# =========================
set(SRC_CORE
    # Model
    src/xdraft/core/model/codec.cpp
    src/xdraft/core/model/declaration.cpp
    src/xdraft/core/model/diff.cpp
    src/xdraft/core/model/ids.cpp
    src/xdraft/core/model/layout.cpp
    src/xdraft/core/model/operations.cpp
    src/xdraft/core/model/outline.cpp
    src/xdraft/core/model/proposals.cpp
    src/xdraft/core/model/stamp.cpp
    src/xdraft/core/model/store.cpp
    src/xdraft/core/model/versions.cpp
    src/xdraft/core/model/Workspace.cpp

    # View
    src/xdraft/core/view/tree.cpp
    src/xdraft/core/view/view.cpp

    # Packs
    src/xdraft/core/pack/PackSet.cpp

    # Checks
    src/xdraft/core/check/checks.cpp
    src/xdraft/core/check/Context.cpp
    src/xdraft/core/check/graph.cpp
    src/xdraft/core/check/rules.cpp
    src/xdraft/core/check/scripts.cpp
    src/xdraft/core/check/semantics.cpp
    src/xdraft/core/check/structure.cpp
    src/xdraft/core/check/trust.cpp

    # Generate
    src/xdraft/core/generate/files.cpp
    src/xdraft/core/generate/render.cpp
    src/xdraft/core/generate/skeleton.cpp
    src/xdraft/core/generate/tags.cpp

    ## Generate (sub-part: exports)
    src/xdraft/core/generate/exports/exports.cpp
    src/xdraft/core/generate/exports/github.cpp
    src/xdraft/core/generate/exports/graph.cpp
    src/xdraft/core/generate/exports/svg.cpp
    src/xdraft/core/generate/exports/text.cpp

    # Scan
    src/xdraft/core/scan/assemble.cpp
    src/xdraft/core/scan/files.cpp
    src/xdraft/core/scan/gaps.cpp
    src/xdraft/core/scan/includes.cpp
    src/xdraft/core/scan/Scanner.cpp
    src/xdraft/core/scan/syntax.cpp
    src/xdraft/core/scan/TreeSitterParser.cpp

    ## Scan (sub-part: languages)
    src/xdraft/core/scan/languages/c_family.cpp
    src/xdraft/core/scan/languages/python.cpp
    src/xdraft/core/scan/languages/rust.cpp
    src/xdraft/core/scan/languages/script.cpp

    # MCP
    src/xdraft/core/mcp/McpService.cpp
)
set(SRC_LIBCLANG
    # Scan of C++ with libclang
    src/xdraft/core/scan/ClangParser.cpp
)

set(SRC_FRONT
    # Shared by the front ends
    src/xdraft/ui/actions.cpp
    src/xdraft/ui/shared/Board.cpp
    src/xdraft/ui/shared/serve.cpp

    # Command line
    src/xdraft/ui/cli/Arguments.cpp
    src/xdraft/ui/cli/check_commands.cpp
    src/xdraft/ui/cli/commands.cpp
    src/xdraft/ui/cli/export_commands.cpp
    src/xdraft/ui/cli/mcp_command.cpp
    src/xdraft/ui/cli/model_commands.cpp
    src/xdraft/ui/cli/pack_commands.cpp
    src/xdraft/ui/cli/record_commands.cpp
    src/xdraft/ui/cli/scan_commands.cpp

    # Terminal editor
    src/xdraft/ui/tty/draw.cpp
    src/xdraft/ui/tty/edits.cpp
    src/xdraft/ui/tty/gaps.cpp
    src/xdraft/ui/tty/run.cpp
    src/xdraft/ui/tty/Screen.cpp

    # Web editor
    src/xdraft/ui/web/api.cpp
    src/xdraft/ui/web/Lan.cpp
    src/xdraft/ui/web/run.cpp
    src/xdraft/ui/web/WebService.cpp
)

set(SRC_GUI
    # Qt editor
    src/xdraft/ui/gui/canvas/Canvas.cpp
    src/xdraft/ui/gui/canvas/items.cpp
    src/xdraft/ui/gui/dialogs.cpp
    src/xdraft/ui/gui/export_actions.cpp
    src/xdraft/ui/gui/page_actions.cpp
    src/xdraft/ui/gui/picture.cpp
    src/xdraft/ui/gui/ProjectPage.cpp
    src/xdraft/ui/gui/run.cpp
    src/xdraft/ui/gui/Window.cpp
)

set(SRC
    # Entry
    src/xdraft/main.cpp
    src/xdraft/App.cpp
)

include(cmake/treesitter.cmake)

add_library(${TARGET}_core STATIC ${SRC_CORE})
if(XDRAFT_LIBCLANG AND LIBCLANG_INCLUDE AND LIBCLANG_LIBRARY)
    target_sources(${TARGET}_core PRIVATE ${SRC_LIBCLANG})
    target_include_directories(${TARGET}_core SYSTEM PRIVATE ${LIBCLANG_INCLUDE})
    target_link_libraries(${TARGET}_core PRIVATE ${LIBCLANG_LIBRARY})
    target_compile_definitions(${TARGET}_core PRIVATE XDRAFT_LIBCLANG)
endif()
add_library(${TARGET}_front STATIC ${SRC_FRONT})
add_executable(${TARGET} ${SRC})
if(XDRAFT_GUI AND TARGET x::ui)
    add_library(${TARGET}_gui STATIC ${SRC_GUI})
endif()
if(WIN32)
    enable_language(RC)
    target_sources(${TARGET} PRIVATE src/xdraft/platform/windows/xdraft.rc) # UTF-8 code page
    set_source_files_properties(src/xdraft/platform/windows/xdraft.rc
        PROPERTIES COMPILE_FLAGS "-I ${CMAKE_SOURCE_DIR}/src/xdraft/platform/windows"
    )
endif()

# =========================
# Special Targets
# =========================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =========================
# Dependencies
# =========================
target_include_directories(${TARGET}_core PUBLIC include)
target_compile_definitions(${TARGET}_core PUBLIC
    XDRAFT_VERSION="${PROJECT_VERSION}"
    XDRAFT_SOURCE_PACKS="${CMAKE_SOURCE_DIR}/packs"
)
target_link_libraries(${TARGET}_core PUBLIC
    utils::utils
    x::app
    x::design
    x::security
    x::mcp
)
target_link_libraries(${TARGET}_core PRIVATE ${TARGET}_tree_sitter)
target_link_libraries(${TARGET}_front PUBLIC
    ${TARGET}_core
    x::net
    x::web
    x::term
)
x_web_pack(${TARGET}_front FOLDER web/app NAME app_pack NAMESPACE xdraft::web) # the page, inside the binary
target_link_libraries(${TARGET} PRIVATE ${TARGET}_front)
if(TARGET ${TARGET}_gui)
    target_link_libraries(${TARGET}_gui PUBLIC
        ${TARGET}_front
        x::ui
    )
    target_link_libraries(${TARGET} PRIVATE ${TARGET}_gui)
    target_compile_definitions(${TARGET} PRIVATE XDRAFT_GUI)
endif()

# =========================
# Modes
# =========================
include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
x_build_types(${TARGET}_core)
x_build_types(${TARGET}_front)
x_build_types(${TARGET})
if(TARGET ${TARGET}_gui)
    x_build_types(${TARGET}_gui)
endif()
if(WIN32)
    target_link_options(${TARGET} PRIVATE -static-libgcc -static-libstdc++ -static)
endif()

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY packs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/${TARGET}/packs)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})

# =========================
# Utils
# =========================
add_custom_target(get_unregistered_files
    COMMAND bash cmake/scripts/check_files.sh unregistered ${SRC} ${SRC_CORE} ${SRC_LIBCLANG} ${SRC_FRONT} ${SRC_GUI}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    VERBATIM
)

# =========================
# Package Building
# =========================
include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL "https://github.com/TsukiNi22/xdraft"
    STABLE ${XDRAFT_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
x_package(
    NAME ${TARGET}
    SUMMARY "Architecture designer: model, checks, editors and MCP server"
)
x_packaging_end()
