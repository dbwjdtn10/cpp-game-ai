#include "pathfinding/grid.h"
#include "pathfinding/astar.h"
#include "pathfinding/jps.h"
#include <cassert>
#include <iostream>
#include <cmath>

using namespace gameai::pathfinding;

void test_grid_basics() {
    Grid grid(10, 10);
    assert(grid.width() == 10);
    assert(grid.height() == 10);
    assert(grid.is_walkable(0, 0));

    grid.set(5, 5, Tile::Wall);
    assert(!grid.is_walkable(5, 5));

    assert(!grid.in_bounds(-1, 0));
    assert(!grid.in_bounds(10, 0));

    // neighbors4 returns walkable neighbors of the given position
    // (5,5) is a wall, but its neighbors (4,5), (6,5), (5,4), (5,6) are all Floor
    auto n = grid.neighbors4({5, 5});
    assert(n.size() == 4);

    // neighbors of (4,5): (3,5)=floor, (5,5)=wall-skip, (4,4)=floor, (4,6)=floor -> 3 neighbors
    auto n2 = grid.neighbors4({4, 5});
    assert(n2.size() == 3);

    std::cout << "[PASS] test_grid_basics\n";
}

void test_grid_from_string() {
    std::string map_str =
        "..#..\n"
        "..#..\n"
        ".....\n";
    auto grid = Grid::from_string(map_str);
    assert(grid.width() == 5);
    assert(grid.height() == 3);
    assert(!grid.is_walkable(2, 0));
    assert(!grid.is_walkable(2, 1));
    assert(grid.is_walkable(2, 2));

    std::cout << "[PASS] test_grid_from_string\n";
}

void test_astar_simple() {
    std::string map_str =
        ".....\n"
        ".....\n"
        ".....\n";
    auto grid = Grid::from_string(map_str);

    AStar astar(Heuristic::Manhattan, false);
    auto result = astar.find_path(grid, {0, 0}, {4, 2});

    assert(result.found);
    assert(result.path.front().x == 0 && result.path.front().y == 0);
    assert(result.path.back().x == 4 && result.path.back().y == 2);
    assert(result.path_cost == 6.0); // Manhattan distance
    assert(result.nodes_expanded > 0);

    std::cout << "[PASS] test_astar_simple (cost=" << result.path_cost
              << ", nodes=" << result.nodes_expanded << ")\n";
}

void test_astar_with_obstacles() {
    std::string map_str =
        "......\n"
        "####..\n"
        "......\n"
        "..####\n"
        "......\n";
    auto grid = Grid::from_string(map_str);

    AStar astar(Heuristic::Manhattan, false);
    auto result = astar.find_path(grid, {0, 0}, {5, 4});

    assert(result.found);
    // Path should navigate around obstacles.
    for (auto& p : result.path) {
        assert(grid.is_walkable(p.x, p.y));
    }

    std::cout << "[PASS] test_astar_with_obstacles (cost=" << result.path_cost << ")\n";
}

void test_astar_no_path() {
    std::string map_str =
        "..#..\n"
        "..#..\n"
        "..#..\n";
    auto grid = Grid::from_string(map_str);

    AStar astar(Heuristic::Manhattan, false);
    auto result = astar.find_path(grid, {0, 0}, {4, 0});

    assert(!result.found);
    std::cout << "[PASS] test_astar_no_path\n";
}

void test_astar_diagonal() {
    std::string map_str =
        "....\n"
        "....\n"
        "....\n"
        "....\n";
    auto grid = Grid::from_string(map_str);

    AStar astar(Heuristic::Euclidean, true);
    auto result = astar.find_path(grid, {0, 0}, {3, 3});

    assert(result.found);
    // Diagonal path should be shorter than Manhattan.
    assert(result.path_cost < 6.0);

    std::cout << "[PASS] test_astar_diagonal (cost=" << result.path_cost << ")\n";
}

void test_jps_simple() {
    std::string map_str =
        "...........\n"
        "...........\n"
        "...........\n"
        "...........\n"
        "...........\n";
    auto grid = Grid::from_string(map_str);

    JPS jps;
    auto result = jps.find_path(grid, {0, 0}, {10, 4});

    assert(result.found);
    assert(result.path.front().x == 0 && result.path.front().y == 0);
    assert(result.path.back().x == 10 && result.path.back().y == 4);

    std::cout << "[PASS] test_jps_simple (cost=" << result.path_cost
              << ", nodes=" << result.nodes_expanded << ")\n";
}

void test_jps_with_obstacles() {
    std::string map_str =
        "...........\n"
        ".....#.....\n"
        ".....#.....\n"
        ".....#.....\n"
        "...........\n";
    auto grid = Grid::from_string(map_str);

    JPS jps;
    auto result = jps.find_path(grid, {0, 0}, {10, 4});

    assert(result.found);
    for (auto& p : result.path) {
        assert(grid.is_walkable(p.x, p.y));
    }

    std::cout << "[PASS] test_jps_with_obstacles (nodes=" << result.nodes_expanded << ")\n";
}

void test_jps_vs_astar_consistency() {
    // Both should find paths of similar cost.
    auto grid = Grid::generate_random(20, 20, 0.2, 123);
    Vec2i start = {0, 0}, goal = {19, 19};
    grid.set(start.x, start.y, Tile::Floor);
    grid.set(goal.x, goal.y, Tile::Floor);

    AStar astar(Heuristic::Euclidean, true);
    auto astar_result = astar.find_path(grid, start, goal);

    JPS jps;
    auto jps_result = jps.find_path(grid, start, goal);

    // Both should agree on path existence.
    assert(astar_result.found == jps_result.found);

    if (astar_result.found) {
        // Costs should be similar (JPS might differ slightly due to path reconstruction).
        double diff = std::abs(astar_result.path_cost - jps_result.path_cost);
        assert(diff < 2.0); // allow small difference

        // JPS should expand fewer nodes.
        std::cout << "[PASS] test_jps_vs_astar_consistency "
                  << "(A* nodes=" << astar_result.nodes_expanded
                  << ", JPS nodes=" << jps_result.nodes_expanded << ")\n";
    } else {
        std::cout << "[PASS] test_jps_vs_astar_consistency (no path exists)\n";
    }
}

int main() {
    std::cout << "=== Pathfinding Tests ===\n";
    test_grid_basics();
    test_grid_from_string();
    test_astar_simple();
    test_astar_with_obstacles();
    test_astar_no_path();
    test_astar_diagonal();
    test_jps_simple();
    test_jps_with_obstacles();
    test_jps_vs_astar_consistency();
    std::cout << "All pathfinding tests passed!\n";
    return 0;
}
