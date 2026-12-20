add_library(streams_lib INTERFACE)
add_library(PADT::Streams ALIAS streams_lib)
target_include_directories(streams_lib INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(streams_lib INTERFACE PADT::LazySequences)
