cmake_minimum_required(VERSION 3.16)
project(search_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(${CMAKE_SOURCE_DIR}/src)

add_executable(search_engine
    src/main.cpp
    src/SearchEngine.cpp
)

target_include_directories(search_engine PRIVATE ${CMAKE_SOURCE_DIR}/src)

add_executable(search_engine_tests
    tests/search_engine_tests.cpp
    src/SearchEngine.cpp
)

target_include_directories(search_engine_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
