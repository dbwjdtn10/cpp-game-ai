#include "pathfinding/grid.h"
#include "pathfinding/astar.h"
#include "pathfinding/jps.h"
#include <iostream>
#include <chrono>

using namespace gameai::pathfinding;

int main() {
    std::cout << "=== A* and JPS Pathfinding Demo ===\n\n";

    // Create a hand-crafted map.
    std::string map_str =
        "...........#........\n"
        "...........#........\n"
        ".....###...#........\n"
        ".....#.....#........\n"
        ".....#.....####.....\n"
        ".....#..............\n"
        ".....#.....####.....\n"
        ".....###...#........\n"
        "...........#........\n"
        "...........#........\n"
        ".....###...#........\n"
        ".....#..............\n"
        ".....#..............\n"
        ".....###............\n"
        "....................\n";

    auto grid = Grid::from_string(map_str);
    Vec2i start = {1, 1};
    Vec2i goal = {18, 13};

    // Ensure start and goal are walkable.
    grid.set(start.x, start.y, Tile::Floor);
    grid.set(goal.x, goal.y, Tile::Floor);

    std::cout << "Map (" << grid.width() << "x" << grid.height() << "):\n";
    grid.print(std::cout, {}, start, goal);
    std::cout << "\n";

    // A* with Manhattan heuristic (4-directional).
    {
        AStar astar(Heuristic::Manhattan, false);
        auto t0 = std::chrono::steady_clock::now();
        auto result = astar.find_path(grid, start, goal);
        auto t1 = std::chrono::steady_clock::now();
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

        std::cout << "--- A* (Manhattan, 4-dir) ---\n";
        if (result.found) {
            std::cout << "Path found! Length: " << result.path.size()
                      << ", Cost: " << result.path_cost
                      << ", Nodes expanded: " << result.nodes_expanded
                      << ", Time: " << us << "us\n";
            grid.print(std::cout, result.path, start, goal);
        } else {
            std::cout << "No path found.\n";
        }
        std::cout << "\n";
    }

    // A* with Euclidean heuristic (8-directional).
    {
        AStar astar(Heuristic::Euclidean, true);
        auto t0 = std::chrono::steady_clock::now();
        auto result = astar.find_path(grid, start, goal);
        auto t1 = std::chrono::steady_clock::now();
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

        std::cout << "--- A* (Euclidean, 8-dir) ---\n";
        if (result.found) {
            std::cout << "Path found! Length: " << result.path.size()
                      << ", Cost: " << result.path_cost
                      << ", Nodes expanded: " << result.nodes_expanded
                      << ", Time: " << us << "us\n";
            grid.print(std::cout, result.path, start, goal);
        } else {
            std::cout << "No path found.\n";
        }
        std::cout << "\n";
    }

    // JPS (8-directional).
    {
        JPS jps;
        auto t0 = std::chrono::steady_clock::now();
        auto result = jps.find_path(grid, start, goal);
        auto t1 = std::chrono::steady_clock::now();
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

        std::cout << "--- Jump Point Search ---\n";
        if (result.found) {
            std::cout << "Path found! Length: " << result.path.size()
                      << ", Cost: " << result.path_cost
                      << ", Nodes expanded: " << result.nodes_expanded
                      << ", Time: " << us << "us\n";
            grid.print(std::cout, result.path, start, goal);
        } else {
            std::cout << "No path found.\n";
        }
        std::cout << "\n";
    }

    // Larger random map comparison.
    std::cout << "=== Large Map Comparison (50x50, 25% obstacles) ===\n";
    auto large_grid = Grid::generate_random(50, 50, 0.25, 42);
    Vec2i ls = {0, 0}, lg = {49, 49};
    large_grid.set(ls.x, ls.y, Tile::Floor);
    large_grid.set(lg.x, lg.y, Tile::Floor);

    {
        AStar astar(Heuristic::Euclidean, true);
        auto t0 = std::chrono::steady_clock::now();
        auto result = astar.find_path(large_grid, ls, lg);
        auto t1 = std::chrono::steady_clock::now();
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        std::cout << "A* (Euclidean): " << (result.found ? "Found" : "Not found")
                  << ", Nodes: " << result.nodes_expanded << ", Time: " << us << "us\n";
    }
    {
        JPS jps;
        auto t0 = std::chrono::steady_clock::now();
        auto result = jps.find_path(large_grid, ls, lg);
        auto t1 = std::chrono::steady_clock::now();
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        std::cout << "JPS:            " << (result.found ? "Found" : "Not found")
                  << ", Nodes: " << result.nodes_expanded << ", Time: " << us << "us\n";
    }

    return 0;
}
