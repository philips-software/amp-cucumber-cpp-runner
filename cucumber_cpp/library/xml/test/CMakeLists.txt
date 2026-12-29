add_executable(cucumber_cpp.library.xml.test)
add_test(NAME cucumber_cpp.library.xml.test COMMAND cucumber_cpp.library.xml.test)

target_link_libraries(cucumber_cpp.library.xml.test PUBLIC
    cucumber_cpp.library.xml
    GTest::gmock
    GTest::gmock_main
)

target_sources(cucumber_cpp.library.xml.test PRIVATE
    TestXmlElement.cpp
)
