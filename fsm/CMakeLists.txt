add_library(fsm_lib INTERFACE)
add_library(PADT::FSM ALIAS fsm_lib)
target_include_directories(fsm_lib INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(fsm_lib INTERFACE PADT::Streams)
