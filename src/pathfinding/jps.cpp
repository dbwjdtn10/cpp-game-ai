#include "pathfinding/jps.h"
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

struct JPSNode {
    Vec2i pos;
    double g_cost;
    double f_cost;
    bool operator>(const JPSNode& other) const { return f_cost > other.f_cost; }
};

} // anonymous namespace

JPS::JPS() = default;

double JPS::heuristic_cost(Vec2i a, Vec2i b) const {
    // Octile distance for 8-directional movement.
    double dx = std::abs(a.x - b.x);
    double dy = std::abs(a.y - b.y);
    return dx + dy + (1.41421356 - 2.0) * std::min(dx, dy);
}

std::optional<Vec2i> JPS::jump(const Grid& grid, Vec2i pos, int dx, int dy, Vec2i goal) {
    Vec2i next = {pos.x + dx, pos.y + dy};

    if (!grid.is_walkable(next.x, next.y)) return std::nullopt;

    // For diagonal movement, ensure we don't cut through wall corners.
    // Both axis-aligned neighbors of the source must be walkable.
    if (dx != 0 && dy != 0) {
        if (!grid.is_walkable(pos.x + dx, pos.y) &&
            !grid.is_walkable(pos.x, pos.y + dy))
            return std::nullopt;
    }

    if (next == goal) return next;

    // Diagonal movement.
    if (dx != 0 && dy != 0) {
        // Check for forced neighbors.
        if ((!grid.is_walkable(next.x - dx, next.y) && grid.is_walkable(next.x - dx, next.y + dy)) ||
            (!grid.is_walkable(next.x, next.y - dy) && grid.is_walkable(next.x + dx, next.y - dy))) {
            return next;
        }
        // Recursive horizontal/vertical jumps.
        if (jump(grid, next, dx, 0, goal).has_value()) return next;
        if (jump(grid, next, 0, dy, goal).has_value()) return next;
    } else {
        // Horizontal movement.
        if (dx != 0) {
            if ((!grid.is_walkable(next.x, next.y + 1) && grid.is_walkable(next.x + dx, next.y + 1)) ||
                (!grid.is_walkable(next.x, next.y - 1) && grid.is_walkable(next.x + dx, next.y - 1))) {
                return next;
            }
        }
        // Vertical movement.
        if (dy != 0) {
            if ((!grid.is_walkable(next.x + 1, next.y) && grid.is_walkable(next.x + 1, next.y + dy)) ||
                (!grid.is_walkable(next.x - 1, next.y) && grid.is_walkable(next.x - 1, next.y + dy))) {
                return next;
            }
        }
    }

    // Continue jumping in the same direction.
    return jump(grid, next, dx, dy, goal);
}

std::vector<Vec2i> JPS::pruned_neighbors(const Grid& grid, Vec2i pos,
                                          std::optional<Vec2i> parent) {
    std::vector<Vec2i> neighbors;

    if (!parent) {
        // No parent: return all walkable neighbors (initial node).
        return grid.neighbors8(pos);
    }

    int dx = std::clamp(pos.x - parent->x, -1, 1);
    int dy = std::clamp(pos.y - parent->y, -1, 1);

    if (dx != 0 && dy != 0) {
        // Diagonal: natural neighbors + forced neighbors.
        if (grid.is_walkable(pos.x, pos.y + dy))
            neighbors.push_back({pos.x, pos.y + dy});
        if (grid.is_walkable(pos.x + dx, pos.y))
            neighbors.push_back({pos.x + dx, pos.y});
        if (grid.is_walkable(pos.x + dx, pos.y + dy))
            neighbors.push_back({pos.x + dx, pos.y + dy});
        // Forced neighbors.
        if (!grid.is_walkable(pos.x - dx, pos.y) && grid.is_walkable(pos.x - dx, pos.y + dy))
            neighbors.push_back({pos.x - dx, pos.y + dy});
        if (!grid.is_walkable(pos.x, pos.y - dy) && grid.is_walkable(pos.x + dx, pos.y - dy))
            neighbors.push_back({pos.x + dx, pos.y - dy});
    } else if (dx != 0) {
        // Horizontal.
        if (grid.is_walkable(pos.x + dx, pos.y))
            neighbors.push_back({pos.x + dx, pos.y});
        // Forced.
        if (!grid.is_walkable(pos.x, pos.y + 1) && grid.is_walkable(pos.x + dx, pos.y + 1))
            neighbors.push_back({pos.x + dx, pos.y + 1});
        if (!grid.is_walkable(pos.x, pos.y - 1) && grid.is_walkable(pos.x + dx, pos.y - 1))
            neighbors.push_back({pos.x + dx, pos.y - 1});
    } else {
        // Vertical.
        if (grid.is_walkable(pos.x, pos.y + dy))
            neighbors.push_back({pos.x, pos.y + dy});
        // Forced.
        if (!grid.is_walkable(pos.x + 1, pos.y) && grid.is_walkable(pos.x + 1, pos.y + dy))
            neighbors.push_back({pos.x + 1, pos.y + dy});
        if (!grid.is_walkable(pos.x - 1, pos.y) && grid.is_walkable(pos.x - 1, pos.y + dy))
            neighbors.push_back({pos.x - 1, pos.y + dy});
    }

    return neighbors;
}

std::vector<Vec2i> JPS::identify_successors(const Grid& grid, Vec2i pos,
                                             std::optional<Vec2i> parent, Vec2i goal) {
    std::vector<Vec2i> successors;
    auto neighbors = pruned_neighbors(grid, pos, parent);

    for (auto& n : neighbors) {
        int dx = std::clamp(n.x - pos.x, -1, 1);
        int dy = std::clamp(n.y - pos.y, -1, 1);

        auto jp = jump(grid, pos, dx, dy, goal);
        if (jp) {
            successors.push_back(*jp);
        }
    }
    return successors;
}

AStarResult JPS::find_path(const Grid& grid, Vec2i start, Vec2i goal) {
    AStarResult result;

    if (!grid.is_walkable(start.x, start.y) || !grid.is_walkable(goal.x, goal.y)) {
        return result;
    }

    std::priority_queue<JPSNode, std::vector<JPSNode>, std::greater<JPSNode>> open;
    std::unordered_map<Vec2i, double, Vec2iHash> g_costs;
    std::unordered_map<Vec2i, Vec2i, Vec2iHash> came_from;
    std::unordered_map<Vec2i, bool, Vec2iHash> closed;

    g_costs[start] = 0.0;
    open.push({start, 0.0, heuristic_cost(start, goal)});

    while (!open.empty()) {
        auto current = open.top();
        open.pop();

        if (current.pos == goal) {
            result.found = true;
            result.path_cost = g_costs[goal];

            // Reconstruct path with intermediate steps.
            std::vector<Vec2i> jump_path;
            Vec2i pos = goal;
            while (!(pos == start)) {
                jump_path.push_back(pos);
                pos = came_from[pos];
            }
            jump_path.push_back(start);
            std::reverse(jump_path.begin(), jump_path.end());

            // Fill in intermediate cells between jump points.
            for (size_t i = 0; i + 1 < jump_path.size(); ++i) {
                Vec2i from = jump_path[i];
                Vec2i to = jump_path[i + 1];
                result.path.push_back(from);

                int dx = std::clamp(to.x - from.x, -1, 1);
                int dy = std::clamp(to.y - from.y, -1, 1);
                Vec2i step = from;
                while (!(step == to)) {
                    // Move diagonally first, then straight.
                    int sx = (step.x != to.x) ? dx : 0;
                    int sy = (step.y != to.y) ? dy : 0;
                    step = {step.x + sx, step.y + sy};
                    if (!(step == from)) {
                        result.path.push_back(step);
                    }
                }
            }
            // Remove duplicates from path reconstruction.
            auto last = std::unique(result.path.begin(), result.path.end());
            result.path.erase(last, result.path.end());
            return result;
        }

        if (closed[current.pos]) continue;
        closed[current.pos] = true;
        result.nodes_expanded++;

        std::optional<Vec2i> parent;
        auto cf = came_from.find(current.pos);
        if (cf != came_from.end()) parent = cf->second;

        auto successors = identify_successors(grid, current.pos, parent, goal);

        for (auto& next : successors) {
            if (closed[next]) continue;

            double dx_d = std::abs(next.x - current.pos.x);
            double dy_d = std::abs(next.y - current.pos.y);
            double dist = std::max(dx_d, dy_d) + (1.41421356 - 1.0) * std::min(dx_d, dy_d);
            double tentative_g = g_costs[current.pos] + dist;

            auto it = g_costs.find(next);
            if (it == g_costs.end() || tentative_g < it->second) {
                g_costs[next] = tentative_g;
                came_from[next] = current.pos;
                double f = tentative_g + heuristic_cost(next, goal);
                open.push({next, tentative_g, f});
            }
        }
    }

    return result;
}

} // namespace gameai::pathfinding
