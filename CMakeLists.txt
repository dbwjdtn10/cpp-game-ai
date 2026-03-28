cmake_minimum_required(VERSION 3.16)
project(GameAI VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# ---- Libraries ----

# Minimax library
add_library(minimax STATIC
    src/minimax/connect4.cpp
    src/minimax/minimax_agent.cpp
)

# MCTS library
add_library(mcts STATIC
    src/mcts/hex_game.cpp
    src/mcts/mcts_agent.cpp
)

# Pathfinding library
add_library(pathfinding STATIC
    src/pathfinding/grid.cpp
    src/pathfinding/astar.cpp
    src/pathfinding/jps.cpp
)

# FSM library
add_library(fsm STATIC
    src/fsm/fsm.cpp
    src/fsm/enemy_states.cpp
)

# Behavior Tree library
add_library(behavior_tree STATIC
    src/behavior_tree/bt_node.cpp
    src/behavior_tree/bt_composite.cpp
    src/behavior_tree/behavior_tree.cpp
)

# ---- Demo Executables ----

add_executable(demo_connect4 demos/demo_connect4.cpp)
target_link_libraries(demo_connect4 PRIVATE minimax)

add_executable(demo_hex demos/demo_hex.cpp)
target_link_libraries(demo_hex PRIVATE mcts)

add_executable(demo_pathfinding demos/demo_pathfinding.cpp)
target_link_libraries(demo_pathfinding PRIVATE pathfinding)

add_executable(demo_fsm demos/demo_fsm.cpp)
target_link_libraries(demo_fsm PRIVATE fsm)

add_executable(demo_behavior_tree demos/demo_behavior_tree.cpp)
target_link_libraries(demo_behavior_tree PRIVATE behavior_tree)

# ---- Test Executables ----

enable_testing()

add_executable(test_minimax tests/test_minimax.cpp)
target_link_libraries(test_minimax PRIVATE minimax)
add_test(NAME test_minimax COMMAND test_minimax)

add_executable(test_mcts tests/test_mcts.cpp)
target_link_libraries(test_mcts PRIVATE mcts)
add_test(NAME test_mcts COMMAND test_mcts)

add_executable(test_pathfinding tests/test_pathfinding.cpp)
target_link_libraries(test_pathfinding PRIVATE pathfinding)
add_test(NAME test_pathfinding COMMAND test_pathfinding)

add_executable(test_fsm tests/test_fsm.cpp)
target_link_libraries(test_fsm PRIVATE fsm)
add_test(NAME test_fsm COMMAND test_fsm)

add_executable(test_behavior_tree tests/test_behavior_tree.cpp)
target_link_libraries(test_behavior_tree PRIVATE behavior_tree)
add_test(NAME test_behavior_tree COMMAND test_behavior_tree)

# ---- Benchmark Executable ----

add_executable(bench_pathfinding benchmarks/bench_pathfinding.cpp)
target_link_libraries(bench_pathfinding PRIVATE pathfinding)

# ---- Install ----

install(TARGETS minimax mcts pathfinding fsm behavior_tree
        ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)

# Print summary
message(STATUS "")
message(STATUS "=== Game AI Algorithms ===")
message(STATUS "C++ Standard:  C++${CMAKE_CXX_STANDARD}")
message(STATUS "Build type:    ${CMAKE_BUILD_TYPE}")
message(STATUS "Demos:         demo_connect4, demo_hex, demo_pathfinding, demo_fsm, demo_behavior_tree")
message(STATUS "Tests:         test_minimax, test_mcts, test_pathfinding, test_fsm, test_behavior_tree")
message(STATUS "Benchmarks:    bench_pathfinding")
message(STATUS "")
