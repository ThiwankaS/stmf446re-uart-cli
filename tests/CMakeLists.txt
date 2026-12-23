add_executable(test_cli test_cli.cpp)
target_link_libraries(test_cli PRIVATE app core)
target_compile_options(test_cli PRIVATE -Wall -Wextra -Wpedantic)

add_test(NAME cli_unit_tests COMMAND test_cli)