#include "mcts/hex_game.h"
#include <queue>
#include <vector>
#include <algorithm>

namespace gameai::mcts {

HexGame::HexGame(int size)
    : size_(size)
    , board_(size, std::vector<HexCell>(size, HexCell::Empty))
    , move_count_(0) {}

bool HexGame::place_stone(int row, int col, HexCell player) {
    if (!is_valid(row, col) || !is_empty(row, col)) return false;
    board_[row][col] = player;
    move_count_++;
    return true;
}

void HexGame::undo_move(int row, int col) {
    if (is_valid(row, col) && board_[row][col] != HexCell::Empty) {
        board_[row][col] = HexCell::Empty;
        move_count_--;
    }
}

std::vector<std::pair<int, int>> HexGame::get_empty_cells() const {
    std::vector<std::pair<int, int>> cells;
    cells.reserve(size_ * size_ - move_count_);
    for (int r = 0; r < size_; ++r)
        for (int c = 0; c < size_; ++c)
            if (board_[r][c] == HexCell::Empty)
                cells.emplace_back(r, c);
    return cells;
}

bool HexGame::is_valid(int row, int col) const {
    return row >= 0 && row < size_ && col >= 0 && col < size_;
}

bool HexGame::is_empty(int row, int col) const {
    return is_valid(row, col) && board_[row][col] == HexCell::Empty;
}

HexCell HexGame::get_cell(int row, int col) const {
    return board_[row][col];
}

HexCell HexGame::current_player() const {
    return (move_count_ % 2 == 0) ? HexCell::Red : HexCell::Blue;
}

bool HexGame::bfs_check_win(HexCell player) const {
    // Red connects top (row=0) to bottom (row=size_-1).
    // Blue connects left (col=0) to right (col=size_-1).
    std::vector<std::vector<bool>> visited(size_, std::vector<bool>(size_, false));
    std::queue<std::pair<int, int>> q;

    // Seed BFS from the starting edge.
    for (int i = 0; i < size_; ++i) {
        int r = (player == HexCell::Red) ? 0 : i;
        int c = (player == HexCell::Red) ? i : 0;
        if (board_[r][c] == player) {
            q.push({r, c});
            visited[r][c] = true;
        }
    }

    while (!q.empty()) {
        auto [cr, cc] = q.front();
        q.pop();

        // Check if we reached the opposite edge.
        if (player == HexCell::Red && cr == size_ - 1) return true;
        if (player == HexCell::Blue && cc == size_ - 1) return true;

        for (auto [dr, dc] : hex_neighbors_) {
            int nr = cr + dr, nc = cc + dc;
            if (is_valid(nr, nc) && !visited[nr][nc] && board_[nr][nc] == player) {
                visited[nr][nc] = true;
                q.push({nr, nc});
            }
        }
    }
    return false;
}

bool HexGame::check_win(HexCell player) const {
    return bfs_check_win(player);
}

HexResult HexGame::get_result() const {
    if (bfs_check_win(HexCell::Red)) return HexResult::RedWin;
    if (bfs_check_win(HexCell::Blue)) return HexResult::BlueWin;
    return HexResult::Ongoing;
}

void HexGame::print(std::ostream& os) const {
    // Print column indices.
    os << "  ";
    for (int c = 0; c < size_; ++c) os << c << " ";
    os << "\n";

    for (int r = 0; r < size_; ++r) {
        // Indent for hex layout.
        for (int s = 0; s < r; ++s) os << " ";
        os << r << " ";
        for (int c = 0; c < size_; ++c) {
            switch (board_[r][c]) {
                case HexCell::Empty: os << ". "; break;
                case HexCell::Red:   os << "R "; break;
                case HexCell::Blue:  os << "B "; break;
            }
        }
        os << "\n";
    }
}

} // namespace gameai::mcts
