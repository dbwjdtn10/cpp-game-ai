#include "pathfinding/grid.h"
#include <sstream>
#include <random>
#include <algorithm>
#include <set>

namespace gameai::pathfinding {

Grid::Grid(int width, int height)
    : width_(width), height_(height), data_(width * height, Tile::Floor) {}

Grid Grid::from_string(const std::string& map_str) {
    std::istringstream iss(map_str);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty()) lines.push_back(line);
    }

    if (lines.empty()) return Grid(0, 0);

    int height = static_cast<int>(lines.size());
    int width = static_cast<int>(lines[0].size());

    Grid grid(width, height);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width && x < static_cast<int>(lines[y].size()); ++x) {
            grid.set(x, y, (lines[y][x] == '#') ? Tile::Wall : Tile::Floor);
        }
    }
    return grid;
}

Grid Grid::generate_random(int width, int height, double obstacle_ratio, unsigned seed) {
    Grid grid(width, height);
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (dist(rng) < obstacle_ratio) {
                grid.set(x, y, Tile::Wall);
            }
        }
    }
    return grid;
}

Tile Grid::get(int x, int y) const {
    if (!in_bounds(x, y)) return Tile::Wall;
    return data_[index(x, y)];
}

void Grid::set(int x, int y, Tile t) {
    if (in_bounds(x, y)) data_[index(x, y)] = t;
}

bool Grid::is_walkable(int x, int y) const {
    return in_bounds(x, y) && data_[index(x, y)] == Tile::Floor;
}

bool Grid::in_bounds(int x, int y) const {
    return x >= 0 && x < width_ && y >= 0 && y < height_;
}

std::vector<Vec2i> Grid::neighbors4(const Vec2i& pos) const {
    static constexpr int dx[] = {0, 1, 0, -1};
    static constexpr int dy[] = {-1, 0, 1, 0};
    std::vector<Vec2i> result;
    for (int i = 0; i < 4; ++i) {
        int nx = pos.x + dx[i], ny = pos.y + dy[i];
        if (is_walkable(nx, ny)) result.push_back({nx, ny});
    }
    return result;
}

std::vector<Vec2i> Grid::neighbors8(const Vec2i& pos) const {
    static constexpr int dx[] = {0, 1, 1, 1, 0, -1, -1, -1};
    static constexpr int dy[] = {-1, -1, 0, 1, 1, 1, 0, -1};
    std::vector<Vec2i> result;
    for (int i = 0; i < 8; ++i) {
        int nx = pos.x + dx[i], ny = pos.y + dy[i];
        if (is_walkable(nx, ny)) {
            // For diagonal moves, ensure we don't squeeze through wall corners.
            // Block only when both axis-aligned neighbors are walls.
            if (dx[i] != 0 && dy[i] != 0) {
                if (!is_walkable(pos.x + dx[i], pos.y) &&
                    !is_walkable(pos.x, pos.y + dy[i]))
                    continue;
            }
            result.push_back({nx, ny});
        }
    }
    return result;
}

void Grid::print(std::ostream& os, const std::vector<Vec2i>& path,
                 std::optional<Vec2i> start, std::optional<Vec2i> goal) const {
    // Build a set of path positions for O(1) lookup.
    std::set<std::pair<int, int>> path_set;
    for (auto& p : path) path_set.insert({p.x, p.y});

    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            if (start && x == start->x && y == start->y) {
                os << 'S';
            } else if (goal && x == goal->x && y == goal->y) {
                os << 'G';
            } else if (path_set.count({x, y})) {
                os << '*';
            } else if (data_[index(x, y)] == Tile::Wall) {
                os << '#';
            } else {
                os << '.';
            }
        }
        os << '\n';
    }
}

} // namespace gameai::pathfinding
