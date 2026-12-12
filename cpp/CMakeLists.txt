cmake_minimum_required(VERSION 3.10)
project(GroupXX_TopicName CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)
file(GLOB SRC_FILES src/*.cpp)
add_executable(main ${SRC_FILES})

add_executable(run_tests tests/test_main.cpp)
