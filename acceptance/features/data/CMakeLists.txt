add_library(acceptance.features.data EXCLUDE_FROM_ALL)

target_sources(acceptance.features.data PRIVATE
  parameter.feature/not-default-constructable.cpp
)

target_link_libraries(acceptance.features.data PRIVATE
    cucumber_cpp
)
