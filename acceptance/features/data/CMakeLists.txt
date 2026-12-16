add_library(acceptance.features.data EXCLUDE_FROM_ALL)

target_sources(acceptance.features.data PRIVATE
  parameter_feature/NotDefaultConstructable.cpp
)

target_link_libraries(acceptance.features.data PRIVATE
    cucumber_cpp
)
