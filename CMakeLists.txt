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
if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY) # -D to build out of the source tree
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
endif()
if(WIN32)
    add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
find_package(libx 0.8 CONFIG REQUIRED COMPONENTS app design security net web mcp term) # xsuite library
if(XDRAFT_GUI)
    find_package(libx 0.8 CONFIG QUIET OPTIONAL_COMPONENTS ui) # Qt6 widgets of the node editor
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
    src/xdraft/ui/gui/canvas/NameBox.cpp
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
    include(${libx_CMAKE_DIR}/XWindows.cmake)
    x_windows_resources(${TARGET} # icon, manifest (UTF-8), version
        ICON src/xdraft/platform/windows/xdraft.ico
        DESCRIPTION "Design, check and map the architecture of a project"
        COPYRIGHT "Copyright (c) 2026 TsukiNi"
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
    target_link_options(${TARGET} PRIVATE -static-libgcc -static-libstdc++) # Qt stays in its dll, shipped next to the .exe
endif()

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY packs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/${TARGET}/packs)
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})
install(DIRECTORY ${CMAKE_BINARY_DIR}/licenses/ DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})
if(TARGET ${TARGET}_gui AND NOT WIN32)
    install(FILES packaging/${TARGET}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/${TARGET}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()

## Completions, written by the program itself (not when it is cross compiled)
if(NOT CMAKE_CROSSCOMPILING)
    set(XDRAFT_COMPLETIONS ${CMAKE_BINARY_DIR}/completions)
    set(XDRAFT_COMPLETION_FILES
        ${XDRAFT_COMPLETIONS}/${TARGET}.bash
        ${XDRAFT_COMPLETIONS}/_${TARGET}
        ${XDRAFT_COMPLETIONS}/${TARGET}.fish
    )
    add_custom_command(
        OUTPUT ${XDRAFT_COMPLETION_FILES}
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${TARGET}> -DOUTPUT=${XDRAFT_COMPLETIONS}
            -P ${CMAKE_SOURCE_DIR}/cmake/scripts/completions.cmake
        DEPENDS ${TARGET} ${CMAKE_SOURCE_DIR}/cmake/scripts/completions.cmake
        COMMENT "Shell completions of ${TARGET}"
        VERBATIM
    )
    add_custom_target(${TARGET}_completions ALL DEPENDS ${XDRAFT_COMPLETION_FILES})
    install(FILES ${XDRAFT_COMPLETIONS}/${TARGET}.bash
        DESTINATION ${CMAKE_INSTALL_DATADIR}/bash-completion/completions RENAME ${TARGET}
    )
    install(FILES ${XDRAFT_COMPLETIONS}/_${TARGET} DESTINATION ${CMAKE_INSTALL_DATADIR}/zsh/site-functions)
    install(FILES ${XDRAFT_COMPLETIONS}/${TARGET}.fish DESTINATION ${CMAKE_INSTALL_DATADIR}/fish/vendor_completions.d)
endif()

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
# The soname of libclang differs between distributions: packages read C++ with tree-sitter only
add_custom_target(package_release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized -DXDRAFT_LIBCLANG=OFF
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target package --parallel
    VERBATIM
)

include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL "https://github.com/TsukiNi22/xdraft"
    STABLE ${XDRAFT_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
# DEB and Arch packages list no shared library by themselves, the MinGW ones none at all
set(XDRAFT_RPM openssl-libs)
set(XDRAFT_DEB "libssl3 | libssl3t64")
set(XDRAFT_ARCH openssl)
if(WIN32)
    set(XDRAFT_RPM mingw64-openssl)
    set(XDRAFT_DEB "")
    set(XDRAFT_ARCH "")
endif()
if(TARGET ${TARGET}_gui)
    if(WIN32)
        list(APPEND XDRAFT_RPM mingw64-qt6-qtbase)
    else()
        list(APPEND XDRAFT_DEB "libqt6widgets6t64 | libqt6widgets6")
        list(APPEND XDRAFT_ARCH qt6-base)
    endif()
endif()
x_package(NAME ${TARGET} SUMMARY "Architecture designer: model, checks, editors and MCP server"
    RPM ${XDRAFT_RPM}
    DEB ${XDRAFT_DEB}
    ARCH ${XDRAFT_ARCH}
)
x_packaging_end()

# setup.sh of the package mirror: the template of libx, written in the sources
include(${libx_CMAKE_DIR}/XSetup.cmake)
x_setup_script(
    NAME ${TARGET}
    URL https://tsukini22.github.io/${TARGET}
    OUTPUT setup.sh
)
