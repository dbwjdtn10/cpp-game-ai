#include "minimax/connect4.h"
#include <algorithm>

namespace gameai::minimax {

Connect4::Connect4() {
    for (auto& row : board_)
        row.fill(Cell::Empty);
    heights_.fill(0);
}

std::optional<int> Connect4::drop_piece(int col, Cell player) {
    if (!is_valid_column(col)) return std::nullopt;
    int row = heights_[col];
    board_[row][col] = player;
    heights_[col]++;
    return row;
}

void Connect4::undo_move(int col) {
    if (heights_[col] <= 0) return;
    heights_[col]--;
    board_[heights_[col]][col] = Cell::Empty;
}

bool Connect4::is_valid_column(int col) const {
    return col >= 0 && col < COLS && heights_[col] < ROWS;
}

std::vector<int> Connect4::get_valid_columns() const {
    std::vector<int> cols;
    for (int c = 0; c < COLS; ++c) {
        if (is_valid_column(c)) cols.push_back(c);
    }
    return cols;
}

bool Connect4::is_full() const {
    for (int c = 0; c < COLS; ++c)
        if (heights_[c] < ROWS) return false;
    return true;
}

bool Connect4::check_direction(int row, int col, int dr, int dc, Cell player) const {
    for (int i = 0; i < WIN_LENGTH; ++i) {
        int r = row + i * dr;
        int c = col + i * dc;
        if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return false;
        if (board_[r][c] != player) return false;
    }
    return true;
}

bool Connect4::check_win(Cell player) const {
    // Check all directions: horizontal, vertical, two diagonals.
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (board_[r][c] != player) continue;
            if (check_direction(r, c, 0, 1, player)) return true;  // horizontal
            if (check_direction(r, c, 1, 0, player)) return true;  // vertical
            if (check_direction(r, c, 1, 1, player)) return true;  // diagonal /
            if (check_direction(r, c, 1, -1, player)) return true; // diagonal backslash
        }
    }
    return false;
}

GameResult Connect4::get_result() const {
    if (check_win(Cell::Player1)) return GameResult::Player1Win;
    if (check_win(Cell::Player2)) return GameResult::Player2Win;
    if (is_full()) return GameResult::Draw;
    return GameResult::Ongoing;
}

Cell Connect4::get_cell(int row, int col) const {
    return board_[row][col];
}

int Connect4::column_height(int col) const {
    return heights_[col];
}

void Connect4::print(std::ostream& os) const {
    // Print top-down (row 5 at top, row 0 at bottom).
    for (int r = ROWS - 1; r >= 0; --r) {
        os << "| ";
        for (int c = 0; c < COLS; ++c) {
            switch (board_[r][c]) {
                case Cell::Empty:   os << ". "; break;
                case Cell::Player1: os << "X "; break;
                case Cell::Player2: os << "O "; break;
            }
        }
        os << "|\n";
    }
    os << "+-";
    for (int c = 0; c < COLS; ++c) os << "--";
    os << "+\n  ";
    for (int c = 0; c < COLS; ++c) os << c << " ";
    os << "\n";
}

} // namespace gameai::minimax
