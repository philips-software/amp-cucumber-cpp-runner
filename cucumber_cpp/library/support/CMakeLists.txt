add_library(cucumber_cpp.library.support ${CCR_EXCLUDE_FROM_ALL})

target_sources(cucumber_cpp.library.support PRIVATE
    BindingSession.cpp
    BindingSession.hpp
    BindingValidation.cpp
    BindingValidation.hpp
    DefinitionRegistration.cpp
    DefinitionRegistration.hpp
    HookRegistry.cpp
    HookRegistry.hpp
    MatchStepDefinitions.cpp
    MatchStepDefinitions.hpp
    ParameterMap.cpp
    ParameterMap.hpp
    StepRegistry.cpp
    StepRegistry.hpp
    StepType.hpp
    SupportCodeLibrary.cpp
    SupportCodeLibrary.hpp
    Types.hpp
)

target_include_directories(cucumber_cpp.library.support PUBLIC
    ../../..
)

target_link_libraries(cucumber_cpp.library.support PUBLIC
    GTest::gmock
    cucumber::cucumber_expressions
    cucumber::tag_expressions
    cucumber_cpp.library.util
    fmt::fmt
)

if (CCR_BUILD_TESTS)
    add_subdirectory(test)
    # add_subdirectory(test_helper)
endif()
