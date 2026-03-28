#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <string>
#include <optional>
#include <iostream>

namespace gameai::minimax {

constexpr int ROWS = 6;
constexpr int COLS = 7;
constexpr int WIN_LENGTH = 4;

enum class Cell : int8_t { Empty = 0, Player1 = 1, Player2 = 2 };

enum class GameResult { Ongoing, Player1Win, Player2Win, Draw };

class Connect4 {
public:
    Connect4();

    // Drop a piece into the given column. Returns row index or nullopt if column is full.
    std::optional<int> drop_piece(int col, Cell player);

    // Undo the last move in the given column.
    void undo_move(int col);

    // Check if a column can accept another piece.
    bool is_valid_column(int col) const;

    // Return all columns that can accept a piece.
    std::vector<int> get_valid_columns() const;

    // Evaluate the current game result.
    GameResult get_result() const;

    // Check if the board is full.
    bool is_full() const;

    // Check if the given player has won.
    bool check_win(Cell player) const;

    // Get the cell at (row, col).
    Cell get_cell(int row, int col) const;

    // Print the board to the console.
    void print(std::ostream& os = std::cout) const;

    // Get the number of pieces in a column.
    int column_height(int col) const;

private:
    std::array<std::array<Cell, COLS>, ROWS> board_;
    std::array<int, COLS> heights_; // next empty row per column

    bool check_direction(int row, int col, int dr, int dc, Cell player) const;
};

} // namespace gameai::minimax
