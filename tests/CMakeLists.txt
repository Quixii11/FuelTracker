add_executable(input_tests input_tests.cpp)
target_link_libraries(input_tests PRIVATE FuelTracker_core)
add_test(NAME input_tests COMMAND input_tests)

add_executable(repository_tests repository_tests.cpp)
target_link_libraries(repository_tests PRIVATE FuelTracker_core)
add_test(NAME repository_tests COMMAND repository_tests)
