add_library(cucumber_cpp.library.xml ${CCR_EXCLUDE_FROM_ALL})

target_sources(cucumber_cpp.library.xml PRIVATE
    XmlElement.cpp
    XmlElement.hpp
)

target_include_directories(cucumber_cpp.library.xml PUBLIC
    ../../..
)

target_link_libraries(cucumber_cpp.library.xml PRIVATE
    fmt::fmt
)

if (CCR_BUILD_TESTS)
    add_subdirectory(test)
endif()
