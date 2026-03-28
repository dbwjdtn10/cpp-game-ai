#pragma once

#include "hex_game.h"
#include <memory>
#include <cmath>
#include <random>
#include <chrono>

namespace gameai::mcts {

struct MCTSNode {
    std::pair<int, int> move;          // (row, col) that led to this node
    HexCell player;                     // player who made the move
    int visits = 0;
    double wins = 0.0;
    std::vector<std::unique_ptr<MCTSNode>> children;
    MCTSNode* parent = nullptr;
    std::vector<std::pair<int, int>> untried_moves;

    MCTSNode(std::pair<int, int> m, HexCell p, MCTSNode* par = nullptr)
        : move(m), player(p), parent(par) {}

    // UCB1 score.
    double ucb1(double exploration = 1.414) const {
        if (visits == 0) return std::numeric_limits<double>::max();
        return (wins / visits) + exploration * std::sqrt(std::log(parent->visits) / visits);
    }

    bool is_fully_expanded() const { return untried_moves.empty(); }
    bool is_leaf() const { return children.empty(); }
};

class MCTSAgent {
public:
    // time_limit_ms: max search time per move in milliseconds.
    explicit MCTSAgent(int time_limit_ms = 1000, HexCell player = HexCell::Red);

    // Choose the best move.
    std::pair<int, int> choose_move(HexGame& game);

    // Get iterations performed in the last search.
    int last_iterations() const { return iterations_; }

    void set_time_limit(int ms) { time_limit_ms_ = ms; }

private:
    int time_limit_ms_;
    HexCell player_;
    int iterations_;
    std::mt19937 rng_;

    // MCTS phases.
    MCTSNode* select(MCTSNode* node);
    MCTSNode* expand(MCTSNode* node, HexGame& game);
    double simulate(HexGame& game, HexCell current_player);
    void backpropagate(MCTSNode* node, double result);

    // Get the opponent.
    static HexCell opponent(HexCell p) {
        return (p == HexCell::Red) ? HexCell::Blue : HexCell::Red;
    }

    // Apply moves from root to the given node on the game board.
    void apply_moves_to_node(MCTSNode* node, HexGame& game,
                              std::vector<std::pair<int, int>>& applied);
    void undo_moves(HexGame& game, const std::vector<std::pair<int, int>>& moves);
};

} // namespace gameai::mcts
