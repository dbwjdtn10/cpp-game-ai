#include "pathfinding/grid.h"
#include "pathfinding/astar.h"
#include "pathfinding/jps.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <numeric>
#include <random>

using namespace gameai::pathfinding;

struct BenchResult {
    std::string name;
    double avg_time_us;
    double min_time_us;
    double max_time_us;
    int avg_nodes;
    double avg_cost;
    int found_count;
    int total_runs;
};

void print_result(const BenchResult& r) {
    std::cout << std::left << std::setw(25) << r.name
              << " | Avg: " << std::right << std::setw(8) << std::fixed << std::setprecision(1) << r.avg_time_us << "us"
              << " | Min: " << std::setw(8) << r.min_time_us << "us"
              << " | Max: " << std::setw(8) << r.max_time_us << "us"
              << " | Nodes: " << std::setw(6) << r.avg_nodes
              << " | Found: " << r.found_count << "/" << r.total_runs
              << "\n";
}

BenchResult benchmark_astar(const Grid& grid, const std::vector<std::pair<Vec2i, Vec2i>>& pairs,
                             Heuristic h, bool diag, const std::string& name) {
    BenchResult result;
    result.name = name;
    result.total_runs = static_cast<int>(pairs.size());
    result.found_count = 0;
    result.min_time_us = 1e9;
    result.max_time_us = 0;

    double total_time = 0;
    int total_nodes = 0;
    double total_cost = 0;

    AStar astar(h, diag);

    for (auto& [start, goal] : pairs) {
        auto t0 = std::chrono::steady_clock::now();
        auto res = astar.find_path(grid, start, goal);
        auto t1 = std::chrono::steady_clock::now();
        double us = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count() / 1000.0;

        total_time += us;
        total_nodes += res.nodes_expanded;
        total_cost += res.path_cost;
        if (res.found) result.found_count++;
        result.min_time_us = std::min(result.min_time_us, us);
        result.max_time_us = std::max(result.max_time_us, us);
    }

    result.avg_time_us = total_time / pairs.size();
    result.avg_nodes = total_nodes / static_cast<int>(pairs.size());
    result.avg_cost = total_cost / pairs.size();
    return result;
}

BenchResult benchmark_jps(const Grid& grid, const std::vector<std::pair<Vec2i, Vec2i>>& pairs,
                           const std::string& name) {
    BenchResult result;
    result.name = name;
    result.total_runs = static_cast<int>(pairs.size());
    result.found_count = 0;
    result.min_time_us = 1e9;
    result.max_time_us = 0;

    double total_time = 0;
    int total_nodes = 0;
    double total_cost = 0;

    JPS jps;

    for (auto& [start, goal] : pairs) {
        auto t0 = std::chrono::steady_clock::now();
        auto res = jps.find_path(grid, start, goal);
        auto t1 = std::chrono::steady_clock::now();
        double us = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count() / 1000.0;

        total_time += us;
        total_nodes += res.nodes_expanded;
        total_cost += res.path_cost;
        if (res.found) result.found_count++;
        result.min_time_us = std::min(result.min_time_us, us);
        result.max_time_us = std::max(result.max_time_us, us);
    }

    result.avg_time_us = total_time / pairs.size();
    result.avg_nodes = total_nodes / static_cast<int>(pairs.size());
    result.avg_cost = total_cost / pairs.size();
    return result;
}

int main() {
    std::cout << "=== A* vs JPS Pathfinding Benchmark ===\n\n";

    // Generate test pairs.
    auto generate_pairs = [](const Grid& grid, int count, unsigned seed) {
        std::mt19937 rng(seed);
        std::vector<std::pair<Vec2i, Vec2i>> pairs;
        int w = grid.width(), h = grid.height();

        while (static_cast<int>(pairs.size()) < count) {
            int sx = rng() % w, sy = rng() % h;
            int gx = rng() % w, gy = rng() % h;
            if (grid.is_walkable(sx, sy) && grid.is_walkable(gx, gy) &&
                (sx != gx || sy != gy)) {
                pairs.push_back({{sx, sy}, {gx, gy}});
            }
        }
        return pairs;
    };

    // Benchmark across different map sizes and obstacle densities.
    struct MapConfig {
        int size;
        double obstacle_ratio;
        std::string label;
    };

    std::vector<MapConfig> configs = {
        {30,  0.10, "30x30,  10% walls"},
        {30,  0.25, "30x30,  25% walls"},
        {50,  0.10, "50x50,  10% walls"},
        {50,  0.25, "50x50,  25% walls"},
        {100, 0.10, "100x100, 10% walls"},
        {100, 0.25, "100x100, 25% walls"},
        {200, 0.15, "200x200, 15% walls"},
    };

    constexpr int NUM_QUERIES = 50;

    for (auto& cfg : configs) {
        std::cout << "--- Map: " << cfg.label << " ---\n";

        auto grid = Grid::generate_random(cfg.size, cfg.size, cfg.obstacle_ratio, 42);
        auto pairs = generate_pairs(grid, NUM_QUERIES, 123);

        auto r1 = benchmark_astar(grid, pairs, Heuristic::Manhattan, false, "A* Manhattan 4-dir");
        auto r2 = benchmark_astar(grid, pairs, Heuristic::Euclidean, true, "A* Euclidean 8-dir");
        auto r3 = benchmark_jps(grid, pairs, "JPS 8-dir");

        print_result(r1);
        print_result(r2);
        print_result(r3);

        if (r2.avg_time_us > 0 && r3.avg_time_us > 0) {
            double speedup = r2.avg_time_us / r3.avg_time_us;
            double node_reduction = 1.0 - (static_cast<double>(r3.avg_nodes) / r2.avg_nodes);
            std::cout << "JPS speedup over A* (8-dir): " << std::fixed << std::setprecision(2)
                      << speedup << "x, node reduction: "
                      << std::setprecision(1) << (node_reduction * 100) << "%\n";
        }
        std::cout << "\n";
    }

    return 0;
}
