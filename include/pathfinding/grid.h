#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <iostream>
#include <optional>

namespace gameai::pathfinding {

struct Vec2i {
    int x, y;
    bool operator==(const Vec2i& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Vec2i& o) const { return !(*this == o); }
};

enum class Tile : uint8_t { Floor = 0, Wall = 1 };

class Grid {
public:
    Grid(int width, int height);

    // Load from a string representation ('.' = floor, '#' = wall).
    static Grid from_string(const std::string& map_str);

    // Generate a random grid with given obstacle density (0.0 - 1.0).
    static Grid generate_random(int width, int height, double obstacle_ratio, unsigned seed = 42);

    int width() const { return width_; }
    int height() const { return height_; }

    Tile get(int x, int y) const;
    void set(int x, int y, Tile t);

    bool is_walkable(int x, int y) const;
    bool in_bounds(int x, int y) const;

    // Get walkable neighbors (4-directional).
    std::vector<Vec2i> neighbors4(const Vec2i& pos) const;

    // Get walkable neighbors (8-directional).
    std::vector<Vec2i> neighbors8(const Vec2i& pos) const;

    // Print the grid with an optional path overlay.
    void print(std::ostream& os = std::cout,
               const std::vector<Vec2i>& path = {},
               std::optional<Vec2i> start = std::nullopt,
               std::optional<Vec2i> goal = std::nullopt) const;

private:
    int width_, height_;
    std::vector<Tile> data_;

    int index(int x, int y) const { return y * width_ + x; }
};

} // namespace gameai::pathfinding
