#include "pathfinding/astar.h"
#include <queue>
#include <unordered_map>
#include <cmath>
#include <algorithm>

namespace gameai::pathfinding {

namespace {

struct Vec2iHash {
    size_t operator()(const Vec2i& v) const {
        return std::hash<int>()(v.x) ^ (std::hash<int>()(v.y) << 16);
    }
};

struct AStarNode {
    Vec2i pos;
    double g_cost; // cost from start
    double f_cost; // g + heuristic
    bool operator>(const AStarNode& other) const { return f_cost > other.f_cost; }
};

} // anonymous namespace

AStar::AStar(Heuristic h, bool allow_diagonal)
    : heuristic_(h), allow_diagonal_(allow_diagonal) {}

double AStar::heuristic_cost(Vec2i a, Vec2i b) const {
    double dx = std::abs(a.x - b.x);
    double dy = std::abs(a.y - b.y);
    switch (heuristic_) {
        case Heuristic::Manhattan:
            return dx + dy;
        case Heuristic::Euclidean:
            return std::sqrt(dx * dx + dy * dy);
        case Heuristic::Chebyshev:
            return std::max(dx, dy);
    }
    return dx + dy;
}

double AStar::move_cost(Vec2i a, Vec2i b) const {
    if (a.x != b.x && a.y != b.y) return 1.41421356; // diagonal
    return 1.0;
}

AStarResult AStar::find_path(const Grid& grid, Vec2i start, Vec2i goal) {
    AStarResult result;

    if (!grid.is_walkable(start.x, start.y) || !grid.is_walkable(goal.x, goal.y)) {
        return result;
    }

    // Priority queue (min-heap by f_cost).
    std::priority_queue<AStarNode, std::vector<AStarNode>, std::greater<AStarNode>> open;
    std::unordered_map<Vec2i, double, Vec2iHash> g_costs;
    std::unordered_map<Vec2i, Vec2i, Vec2iHash> came_from;
    std::unordered_map<Vec2i, bool, Vec2iHash> closed;

    g_costs[start] = 0.0;
    open.push({start, 0.0, heuristic_cost(start, goal)});

    while (!open.empty()) {
        auto current = open.top();
        open.pop();

        if (current.pos == goal) {
            // Reconstruct path.
            result.found = true;
            result.path_cost = g_costs[goal];
            Vec2i pos = goal;
            while (!(pos == start)) {
                result.path.push_back(pos);
                pos = came_from[pos];
            }
            result.path.push_back(start);
            std::reverse(result.path.begin(), result.path.end());
            return result;
        }

        if (closed[current.pos]) continue;
        closed[current.pos] = true;
        result.nodes_expanded++;

        auto neighbors = allow_diagonal_ ? grid.neighbors8(current.pos)
                                          : grid.neighbors4(current.pos);

        for (auto& next : neighbors) {
            if (closed[next]) continue;

            double tentative_g = g_costs[current.pos] + move_cost(current.pos, next);

            auto it = g_costs.find(next);
            if (it == g_costs.end() || tentative_g < it->second) {
                g_costs[next] = tentative_g;
                came_from[next] = current.pos;
                double f = tentative_g + heuristic_cost(next, goal);
                open.push({next, tentative_g, f});
            }
        }
    }

    return result; // No path found.
}

} // namespace gameai::pathfinding
