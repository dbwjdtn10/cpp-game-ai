#pragma once

#include <cstdint>
#include <vector>
#include <array>
#include <string>
#include <iostream>
#include <optional>

namespace gameai::mcts {

constexpr int HEX_SIZE = 7; // 7x7 board (adjustable)

enum class HexCell : int8_t { Empty = 0, Red = 1, Blue = 2 };

// Red connects top-bottom, Blue connects left-right.
enum class HexResult { Ongoing, RedWin, BlueWin };

class HexGame {
public:
    explicit HexGame(int size = HEX_SIZE);

    // Place a stone. Returns false if the cell is occupied.
    bool place_stone(int row, int col, HexCell player);

    // Undo a move.
    void undo_move(int row, int col);

    // Get all empty cells.
    std::vector<std::pair<int, int>> get_empty_cells() const;

    // Check game result using Union-Find.
    HexResult get_result() const;

    // Check if a specific player has won.
    bool check_win(HexCell player) const;

    HexCell get_cell(int row, int col) const;
    int get_size() const { return size_; }
    bool is_valid(int row, int col) const;
    bool is_empty(int row, int col) const;
    int move_count() const { return move_count_; }

    // Current player (Red goes first).
    HexCell current_player() const;

    void print(std::ostream& os = std::cout) const;

private:
    int size_;
    std::vector<std::vector<HexCell>> board_;
    int move_count_;

    // Union-Find for win detection.
    bool bfs_check_win(HexCell player) const;

    static constexpr std::array<std::pair<int, int>, 6> hex_neighbors_ = {{
        {-1, 0}, {-1, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 0}
    }};
};

} // namespace gameai::mcts
