#pragma once

#include "grid.h"
#include "astar.h"
#include <vector>
#include <optional>

namespace gameai::pathfinding {

// Jump Point Search — an optimization over A* for uniform-cost grids.
class JPS {
public:
    JPS();

    AStarResult find_path(const Grid& grid, Vec2i start, Vec2i goal);

private:
    double heuristic_cost(Vec2i a, Vec2i b) const;

    // Jump in direction (dx, dy) from pos. Returns jump point or nullopt.
    std::optional<Vec2i> jump(const Grid& grid, Vec2i pos, int dx, int dy, Vec2i goal);

    // Identify successors of the current node.
    std::vector<Vec2i> identify_successors(const Grid& grid, Vec2i pos,
                                            std::optional<Vec2i> parent, Vec2i goal);

    // Get pruned neighbors based on parent direction.
    std::vector<Vec2i> pruned_neighbors(const Grid& grid, Vec2i pos,
                                         std::optional<Vec2i> parent);
};

} // namespace gameai::pathfinding
