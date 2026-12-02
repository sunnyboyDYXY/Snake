add_library(snake)

target_sources(snake
    PRIVATE
    display.cpp
    game.cpp
    map.cpp
)

add_executable(snake_game main.cpp)

find_package(Threads REQUIRED)

target_link_libraries(snake_game PRIVATE snake Threads::Threads)
