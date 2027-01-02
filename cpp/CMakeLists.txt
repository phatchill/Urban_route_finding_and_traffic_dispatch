cmake_minimum_required(VERSION 3.10)
project(GroupXX_TopicName CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)
file(GLOB SRC_FILES src/*.cpp)
add_executable(main ${SRC_FILES})

add_executable(run_tests tests/test_main.cpp)

# Benchmark worker intentionally excludes Floyd-Warshall.
add_executable(benchmark_worker
    benchmarks/benchmark_worker.cpp
    src/graph.cpp
    src/bellman_ford.cpp
    src/bfs_dfs.cpp
    src/dijkstra.cpp
)

# BFS/DFS: chương trình dòng lệnh để chạy thử
add_executable(bfs_dfs_cli tools/bfs_dfs_cli.cpp src/graph.cpp src/bfs_dfs.cpp)
