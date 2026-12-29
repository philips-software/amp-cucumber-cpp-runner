cmake_minimum_required(VERSION 3.25)
# list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")

project(cucumber-cpp-runner LANGUAGES C CXX VERSION 4.6.1) # x-release-please-version

include(cmake/ccr_link_whole_archive.cmake)
include(cmake/ccr_test_helpers.cmake)

if (PROJECT_IS_TOP_LEVEL)
    set(CCR_EXCLUDE_FROM_ALL "")
else()
    set(CCR_EXCLUDE_FROM_ALL "EXCLUDE_FROM_ALL")
endif()

option(CCR_FETCH_DEPS "Fetch dependencies via FetchContent." Off )
option(CCR_BUILD_TESTS "Enable build of the tests" Off)
option(CCR_BUILD_EXAMPLES "Enable build of the examples" Off)
option(CCR_BUILD_BENCHMARKS "Enable build of the benchmarks" Off)

option(CCR_ENABLE_COVERAGE "Enable compiler flags for code coverage measurements" Off)
option(CCR_ENABLE_SANITIZERS "Enable compiler flags for the address and undefined behaviour sanitizers" Off)
option(CCR_ENABLE_TIME_PROFILE "Enable compiler flags for time profiling measurements" Off)

option(CCR_USE_RE2 "Use the RE2 regex engine (fetched when CCR_FETCH_DEPS is set, otherwise auto-detected)" On)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(CCR_ENABLE_SANITIZERS AND CCR_ENABLE_COVERAGE)
    message(FATAL_ERROR "CCR_ENABLE_SANITIZERS and CCR_ENABLE_COVERAGE are mutually exclusive.")
endif()

if(CCR_ENABLE_COVERAGE AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    message(WARNING "Code coverage is only enabled with the GNU compiler.")
endif()

if (CCR_BUILD_TESTS)
    ccr_enable_testing()
endif()

if (CCR_ENABLE_COVERAGE)
    find_program(GCOVR_PROGRAM gcovr REQUIRED)

    add_custom_target(
        generate-lcov-report
        COMMAND ${GCOVR_PROGRAM}
            --root ${PROJECT_SOURCE_DIR}
            --merge-lines --delete --exclude-unreachable-branches --exclude-throw-branches --exclude-noncode-lines
            --filter cucumber_cpp
            --exclude=.*/example/.*
            --exclude=.*/external/.*
            --exclude=.*/test/.*
            --exclude=.*/test_helper/.*
            "--exclude-lines-by-pattern=.*assert\\(.*\\);|.*really_assert\\(.*\\);|.*std::abort\\(\\);"
            --txt-summary
            --lcov ${CMAKE_CURRENT_BINARY_DIR}/lcov.info
            --cobertura ${CMAKE_CURRENT_BINARY_DIR}/cobertura.xml --cobertura-pretty
            --markdown-summary ${CMAKE_CURRENT_BINARY_DIR}/coverage-summary.md
            --sonarqube ${CMAKE_CURRENT_BINARY_DIR}/sonarqube.xml

        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
        COMMENT "Generating code coverage reports"
        VERBATIM
    )
endif()

if (CCR_ENABLE_TIME_PROFILE)
    if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-ftime-trace)
    endif()
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED On)
set(CMAKE_CXX_EXTENSIONS Off)

# Compiler cache
#
# sccache is checked before ccache: GitHub-hosted Windows runners ship a Strawberry Perl
# installation that includes its own 'ccache.exe' on PATH, which would otherwise shadow the
# sccache binary installed by CI, causing builds to use an unconfigured, unrestored cache.
find_program(SCCACHE_PROGRAM sccache)
if(SCCACHE_PROGRAM)
    set(CMAKE_C_COMPILER_LAUNCHER "${SCCACHE_PROGRAM}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${SCCACHE_PROGRAM}")
    message(STATUS "Using sccache: ${SCCACHE_PROGRAM}")
else()
    find_program(CCACHE_PROGRAM ccache)
    if(CCACHE_PROGRAM)
        set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
        set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
        message(STATUS "Using ccache: ${CCACHE_PROGRAM}")
    endif()
endif()

if(MSVC AND (SCCACHE_PROGRAM OR CCACHE_PROGRAM))
    # Neither ccache nor sccache support MSVC's /Zi (and /ZI) debug-information format, which
    # writes debug info to a single .pdb file shared by every translation unit in a target.
    # sccache strips the /FS flag (which would otherwise serialize writes to that shared .pdb
    # via mspdbsrv) whenever it has to fall back to invoking the real compiler, so parallel
    # builds fail with "fatal error C1041: cannot open program database". Switch to /Z7, which
    # embeds debug info directly into each .obj file instead of a shared .pdb, avoiding the
    # race entirely and allowing the compiler cache to work as expected.
    #
    # The top-level project() decides CMP0141 for the whole tree. With NEW (this project when
    # built standalone) the format comes from CMAKE_MSVC_DEBUG_INFORMATION_FORMAT and the
    # default flags no longer contain /Zi. With OLD (a consumer whose top level requires an
    # older CMake) that variable is ignored and /Zi must be replaced in the flags instead.
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
    foreach(flags_var
        CMAKE_C_FLAGS_DEBUG CMAKE_CXX_FLAGS_DEBUG
        CMAKE_C_FLAGS_RELWITHDEBINFO CMAKE_CXX_FLAGS_RELWITHDEBINFO
    )
        string(REPLACE "/Zi" "/Z7" ${flags_var} "${${flags_var}}")
    endforeach()
endif()

set_directory_properties(PROPERTY USE_FOLDERS ON)

include(FetchContent)
include(GNUInstallDirs)
include(CTest)

include(cmake/dependencies.cpm.cmake)
add_subdirectory(external)

if (CCR_ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        add_compile_options(-fsanitize=address -fsanitize=undefined)
        add_link_options(-fsanitize=address -fsanitize=undefined)
    endif()
endif()

if (TARGET re2::re2)
    set(CCR_HAS_RE2 On)
else()
    set(CCR_HAS_RE2 Off)
endif()

if (PROJECT_IS_TOP_LEVEL)
    set(CMAKE_COMPILE_WARNING_AS_ERROR On)
endif()

add_subdirectory(cucumber_cpp)

if (CCR_BUILD_EXAMPLES)
    add_subdirectory(example)
endif()

if (CCR_BUILD_TESTS)
    add_subdirectory(compatibility)
    add_subdirectory(acceptance)
endif()
