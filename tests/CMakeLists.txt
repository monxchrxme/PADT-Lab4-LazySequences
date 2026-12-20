add_executable(tests_lazy context_tests.cpp sequence_tests.cpp ordinal_tests.cpp)
target_link_libraries(tests_lazy PRIVATE PADT::LazySequences GTest::gtest_main)
gtest_discover_tests(tests_lazy)

add_executable(tests_streams streams_tests.cpp)
target_link_libraries(tests_streams PRIVATE PADT::Streams GTest::gtest_main)
gtest_discover_tests(tests_streams)

add_executable(tests_fsm fsm_tests.cpp)
target_link_libraries(tests_fsm PRIVATE PADT::FSM GTest::gtest_main)
gtest_discover_tests(tests_fsm)
