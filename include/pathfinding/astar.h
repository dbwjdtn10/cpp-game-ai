#pragma once

#include "grid.h"
#include <vector>
#include <functional>

namespace gameai::pathfinding {

enum class Heuristic { Manhattan, Euclidean, Chebyshev };

struct AStarResult {
    std::vector<Vec2i> path;
    int nodes_expanded = 0;
    double path_cost = 0.0;
    bool found = false;
};

class AStar {
public:
    explicit AStar(Heuristic h = Heuristic::Manhattan, bool allow_diagonal = false);

    // Find the shortest path from start to goal.
    AStarResult find_path(const Grid& grid, Vec2i start, Vec2i goal);

    void set_heuristic(Heuristic h) { heuristic_ = h; }
    void set_allow_diagonal(bool v) { allow_diagonal_ = v; }

private:
    Heuristic heuristic_;
    bool allow_diagonal_;

    double heuristic_cost(Vec2i a, Vec2i b) const;
    double move_cost(Vec2i a, Vec2i b) const;
};

} // namespace gameai::pathfinding
