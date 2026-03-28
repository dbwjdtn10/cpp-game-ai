#include "minimax/minimax_agent.h"
#include <algorithm>

namespace gameai::minimax {

MinimaxAgent::MinimaxAgent(int max_depth, Cell player)
    : max_depth_(max_depth)
    , player_(player)
    , opponent_(player == Cell::Player1 ? Cell::Player2 : Cell::Player1)
    , nodes_evaluated_(0) {}

int MinimaxAgent::choose_move(Connect4& game) {
    nodes_evaluated_ = 0;
    int best_col = -1;
    int best_score = std::numeric_limits<int>::min();

    auto valid = game.get_valid_columns();

    // Sort columns by center preference for better pruning.
    std::sort(valid.begin(), valid.end(), [](int a, int b) {
        return std::abs(a - 3) < std::abs(b - 3);
    });

    for (int col : valid) {
        game.drop_piece(col, player_);
        int score = alphabeta(game, max_depth_ - 1,
                              std::numeric_limits<int>::min(),
                              std::numeric_limits<int>::max(), false);
        game.undo_move(col);

        if (score > best_score) {
            best_score = score;
            best_col = col;
        }
    }
    return best_col;
}

int MinimaxAgent::alphabeta(Connect4& game, int depth, int alpha, int beta, bool maximizing) {
    nodes_evaluated_++;

    auto result = game.get_result();
    if (result == GameResult::Player1Win)
        return (player_ == Cell::Player1) ? 100000 + depth : -100000 - depth;
    if (result == GameResult::Player2Win)
        return (player_ == Cell::Player2) ? 100000 + depth : -100000 - depth;
    if (result == GameResult::Draw)
        return 0;
    if (depth == 0)
        return evaluate(game);

    auto valid = game.get_valid_columns();
    std::sort(valid.begin(), valid.end(), [](int a, int b) {
        return std::abs(a - 3) < std::abs(b - 3);
    });

    if (maximizing) {
        int value = std::numeric_limits<int>::min();
        for (int col : valid) {
            game.drop_piece(col, player_);
            value = std::max(value, alphabeta(game, depth - 1, alpha, beta, false));
            game.undo_move(col);
            alpha = std::max(alpha, value);
            if (alpha >= beta) break; // beta cutoff
        }
        return value;
    } else {
        int value = std::numeric_limits<int>::max();
        for (int col : valid) {
            game.drop_piece(col, opponent_);
            value = std::min(value, alphabeta(game, depth - 1, alpha, beta, true));
            game.undo_move(col);
            beta = std::min(beta, value);
            if (alpha >= beta) break; // alpha cutoff
        }
        return value;
    }
}

int MinimaxAgent::evaluate_window(const std::array<Cell, WIN_LENGTH>& window) const {
    int mine = 0, theirs = 0, empty = 0;
    for (auto c : window) {
        if (c == player_) mine++;
        else if (c == opponent_) theirs++;
        else empty++;
    }

    if (mine == 4) return 1000;
    if (mine == 3 && empty == 1) return 50;
    if (mine == 2 && empty == 2) return 10;
    if (theirs == 3 && empty == 1) return -80; // block opponent
    if (theirs == 2 && empty == 2) return -5;
    return 0;
}

int MinimaxAgent::score_position(const Connect4& game) const {
    int score = 0;

    // Center column preference.
    for (int r = 0; r < ROWS; ++r) {
        if (game.get_cell(r, COLS / 2) == player_) score += 6;
    }

    // Horizontal windows.
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c <= COLS - WIN_LENGTH; ++c) {
            std::array<Cell, WIN_LENGTH> window;
            for (int i = 0; i < WIN_LENGTH; ++i) window[i] = game.get_cell(r, c + i);
            score += evaluate_window(window);
        }
    }

    // Vertical windows.
    for (int c = 0; c < COLS; ++c) {
        for (int r = 0; r <= ROWS - WIN_LENGTH; ++r) {
            std::array<Cell, WIN_LENGTH> window;
            for (int i = 0; i < WIN_LENGTH; ++i) window[i] = game.get_cell(r + i, c);
            score += evaluate_window(window);
        }
    }

    // Positive diagonal windows.
    for (int r = 0; r <= ROWS - WIN_LENGTH; ++r) {
        for (int c = 0; c <= COLS - WIN_LENGTH; ++c) {
            std::array<Cell, WIN_LENGTH> window;
            for (int i = 0; i < WIN_LENGTH; ++i) window[i] = game.get_cell(r + i, c + i);
            score += evaluate_window(window);
        }
    }

    // Negative diagonal windows.
    for (int r = WIN_LENGTH - 1; r < ROWS; ++r) {
        for (int c = 0; c <= COLS - WIN_LENGTH; ++c) {
            std::array<Cell, WIN_LENGTH> window;
            for (int i = 0; i < WIN_LENGTH; ++i) window[i] = game.get_cell(r - i, c + i);
            score += evaluate_window(window);
        }
    }

    return score;
}

int MinimaxAgent::evaluate(const Connect4& game) const {
    return score_position(game);
}

} // namespace gameai::minimax
