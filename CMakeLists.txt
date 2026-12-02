cmake_minimum_required(VERSION 3.20)

project(
    snake
    VERSION 1.0.0
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Include paths
include_directories(${PROJECT_SOURCE_DIR}/include)

# 把地图复制到构建目录，方便从 build/ 直接运行。
file(COPY ${PROJECT_SOURCE_DIR}/maps DESTINATION ${CMAKE_BINARY_DIR})

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
