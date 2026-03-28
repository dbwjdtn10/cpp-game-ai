#pragma once

#include "connect4.h"
#include <limits>

namespace gameai::minimax {

class MinimaxAgent {
public:
    // max_depth controls difficulty: higher = stronger.
    explicit MinimaxAgent(int max_depth = 8, Cell player = Cell::Player2);

    // Choose the best column to play.
    int choose_move(Connect4& game);

    // Get the number of nodes evaluated in the last search.
    int64_t last_nodes_evaluated() const { return nodes_evaluated_; }

    void set_depth(int depth) { max_depth_ = depth; }

private:
    int max_depth_;
    Cell player_;
    Cell opponent_;
    int64_t nodes_evaluated_;

    // Minimax with alpha-beta pruning. Returns evaluation score.
    int alphabeta(Connect4& game, int depth, int alpha, int beta, bool maximizing);

    // Static evaluation of the board from the perspective of player_.
    int evaluate(const Connect4& game) const;

    // Evaluate a window of cells.
    int evaluate_window(const std::array<Cell, WIN_LENGTH>& window) const;

    // Score the board position.
    int score_position(const Connect4& game) const;

    // Preferred column ordering for better pruning (center first).
    static constexpr std::array<int, COLS> col_order_ = {3, 2, 4, 1, 5, 0, 6};
};

} // namespace gameai::minimax
