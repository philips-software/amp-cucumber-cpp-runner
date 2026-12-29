# A macro rather than a function: before CMake 3.30, gtest_discover_tests()
# needs a variable that include(GoogleTest) sets in the calling scope.
macro(ccr_enable_testing)
    include(GoogleTest)

    if (CCR_ENABLE_COVERAGE)
        add_compile_options(
            -g -O0 --coverage -fprofile-arcs -ftest-coverage -fno-inline
            $<$<COMPILE_LANGUAGE:CXX>:-fno-elide-constructors>
        )

        if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
            link_libraries(gcov)
        else()
            add_link_options(--coverage)
        endif()
    endif()
endmacro()
