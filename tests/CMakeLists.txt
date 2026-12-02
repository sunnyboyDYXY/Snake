add_executable(snake_tests test_core.cpp)

target_link_libraries(snake_tests PRIVATE snake)

target_compile_definitions(snake_tests PRIVATE
    SNAKE_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)

add_test(NAME snake_core COMMAND snake_tests)
