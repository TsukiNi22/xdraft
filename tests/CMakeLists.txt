# =========================
# Requirement
# =========================
find_package(GTest QUIET) # test framework of the system
if (NOT GTest_FOUND)
    include(FetchContent) # cross compiling: the sysroot has no GoogleTest
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()
find_package(libx 0.7 CONFIG REQUIRED COMPONENTS testkit) # sandbox of the user folders
include(GoogleTest)

# =========================
# Sources
# =========================
set(SRC_TESTS
    # Core (sub-part: model)
    core/model/declaration.cpp
    core/model/ids.cpp
    core/model/operations.cpp
    core/model/outline.cpp
    core/model/proposals.cpp
    core/model/store.cpp
    core/model/Workspace.cpp

    # Core (sub-part: check)
    core/check/checks.cpp

    # Core (sub-part: generate)
    core/generate/files.cpp
    core/generate/render.cpp
    core/generate/skeleton.cpp
    core/generate/tags.cpp
    core/generate/exports/exports.cpp
    core/generate/exports/github.cpp

    # Core (sub-part: pack)
    core/pack/PackSet.cpp

    # Core (sub-part: view)
    core/view/tree.cpp
    core/view/view.cpp

    # Core (sub-part: mcp)
    core/mcp/McpService.cpp

    # Core (sub-part: scan)
    core/scan/gaps.cpp
    core/scan/Scanner.cpp

    # Ui
    ui/cli/commands.cpp
    ui/shared/Board.cpp
    ui/tty/Screen.cpp
    ui/web/api.cpp
    ui/web/WebService.cpp
)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}) # TARGET destination
add_executable(unit_tests ${SRC_TESTS})

# =========================
# Dependencies
# =========================
target_include_directories(unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(unit_tests PRIVATE ${TARGET}_front x::testkit GTest::gtest_main)

# GoogleTest
if (CMAKE_CROSSCOMPILING)
    gtest_discover_tests(unit_tests DISCOVERY_MODE PRE_TEST)
else()
    gtest_discover_tests(unit_tests)
endif()
