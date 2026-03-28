#include "mcts/mcts_agent.h"
#include <algorithm>
#include <numeric>

namespace gameai::mcts {

MCTSAgent::MCTSAgent(int time_limit_ms, HexCell player)
    : time_limit_ms_(time_limit_ms)
    , player_(player)
    , iterations_(0)
    , rng_(std::random_device{}()) {}

std::pair<int, int> MCTSAgent::choose_move(HexGame& game) {
    iterations_ = 0;

    // Create root node for current game state.
    auto root = std::make_unique<MCTSNode>(
        std::pair<int, int>{-1, -1},
        opponent(game.current_player()), // parent made the "previous" move
        nullptr
    );
    root->untried_moves = game.get_empty_cells();

    auto start_time = std::chrono::steady_clock::now();
    auto time_limit = std::chrono::milliseconds(time_limit_ms_);

    while (true) {
        auto elapsed = std::chrono::steady_clock::now() - start_time;
        if (elapsed >= time_limit) break;

        // Work on a copy so we don't mutate the original game.
        HexGame sim_game = game;

        // 1. Selection
        MCTSNode* node = root.get();
        std::vector<std::pair<int, int>> moves_applied;

        while (!node->is_leaf() && node->is_fully_expanded()) {
            // Select child with highest UCB1.
            MCTSNode* best = nullptr;
            double best_ucb = -1.0;
            for (auto& child : node->children) {
                double ucb = child->ucb1();
                if (ucb > best_ucb) {
                    best_ucb = ucb;
                    best = child.get();
                }
            }
            node = best;
            sim_game.place_stone(node->move.first, node->move.second, node->player);
            moves_applied.push_back(node->move);
        }

        // 2. Expansion
        if (!node->untried_moves.empty()) {
            // Pick a random untried move.
            std::uniform_int_distribution<size_t> dist(0, node->untried_moves.size() - 1);
            size_t idx = dist(rng_);
            auto move = node->untried_moves[idx];
            node->untried_moves.erase(node->untried_moves.begin() + static_cast<long>(idx));

            HexCell next_player = opponent(node->player);
            sim_game.place_stone(move.first, move.second, next_player);
            moves_applied.push_back(move);

            auto child = std::make_unique<MCTSNode>(move, next_player, node);
            // Set untried moves for the new child.
            child->untried_moves = sim_game.get_empty_cells();

            MCTSNode* child_ptr = child.get();
            node->children.push_back(std::move(child));
            node = child_ptr;
        }

        // 3. Simulation (random playout).
        double result = simulate(sim_game, opponent(node->player));

        // 4. Backpropagation.
        backpropagate(node, result);

        iterations_++;
    }

    // Choose the child with the most visits.
    MCTSNode* best_child = nullptr;
    int most_visits = -1;
    for (auto& child : root->children) {
        if (child->visits > most_visits) {
            most_visits = child->visits;
            best_child = child.get();
        }
    }

    return best_child ? best_child->move : game.get_empty_cells().front();
}

double MCTSAgent::simulate(HexGame& game, HexCell current_player) {
    auto result = game.get_result();
    if (result != HexResult::Ongoing) {
        if (result == HexResult::RedWin)
            return (player_ == HexCell::Red) ? 1.0 : 0.0;
        else
            return (player_ == HexCell::Blue) ? 1.0 : 0.0;
    }

    // Random playout.
    auto empty = game.get_empty_cells();
    // Shuffle for random play.
    std::shuffle(empty.begin(), empty.end(), rng_);

    HexCell turn = current_player;
    std::vector<std::pair<int, int>> played;

    for (auto& cell : empty) {
        game.place_stone(cell.first, cell.second, turn);
        played.push_back(cell);

        auto r = game.get_result();
        if (r != HexResult::Ongoing) {
            double score;
            if (r == HexResult::RedWin)
                score = (player_ == HexCell::Red) ? 1.0 : 0.0;
            else
                score = (player_ == HexCell::Blue) ? 1.0 : 0.0;

            // Undo all played moves.
            for (auto it = played.rbegin(); it != played.rend(); ++it)
                game.undo_move(it->first, it->second);
            return score;
        }
        turn = opponent(turn);
    }

    // Board full with no winner (shouldn't happen in Hex, but just in case).
    for (auto it = played.rbegin(); it != played.rend(); ++it)
        game.undo_move(it->first, it->second);
    return 0.5;
}

void MCTSAgent::backpropagate(MCTSNode* node, double result) {
    while (node != nullptr) {
        node->visits++;
        // The node's player is the one who MADE the move.
        // If the result favors our player, nodes where our player moved get credit.
        if (node->player == player_)
            node->wins += result;
        else
            node->wins += (1.0 - result);
        node = node->parent;
    }
}

// Unused helper methods (kept for potential future use with more complex tree policies).
MCTSNode* MCTSAgent::select(MCTSNode* node) {
    while (!node->is_leaf()) {
        if (!node->is_fully_expanded()) return node;
        MCTSNode* best = nullptr;
        double best_ucb = -1.0;
        for (auto& child : node->children) {
            double ucb = child->ucb1();
            if (ucb > best_ucb) {
                best_ucb = ucb;
                best = child.get();
            }
        }
        node = best;
    }
    return node;
}

MCTSNode* MCTSAgent::expand(MCTSNode* node, HexGame& /*game*/) {
    if (node->untried_moves.empty()) return node;
    std::uniform_int_distribution<size_t> dist(0, node->untried_moves.size() - 1);
    size_t idx = dist(rng_);
    auto move = node->untried_moves[idx];
    node->untried_moves.erase(node->untried_moves.begin() + static_cast<long>(idx));

    HexCell next = opponent(node->player);
    auto child = std::make_unique<MCTSNode>(move, next, node);
    MCTSNode* ptr = child.get();
    node->children.push_back(std::move(child));
    return ptr;
}

void MCTSAgent::apply_moves_to_node(MCTSNode* node, HexGame& game,
                                     std::vector<std::pair<int, int>>& applied) {
    // Build path from root to node.
    std::vector<MCTSNode*> path;
    MCTSNode* n = node;
    while (n->parent != nullptr) {
        path.push_back(n);
        n = n->parent;
    }
    // Apply in order (root to node).
    for (auto it = path.rbegin(); it != path.rend(); ++it) {
        game.place_stone((*it)->move.first, (*it)->move.second, (*it)->player);
        applied.push_back((*it)->move);
    }
}

void MCTSAgent::undo_moves(HexGame& game, const std::vector<std::pair<int, int>>& moves) {
    for (auto it = moves.rbegin(); it != moves.rend(); ++it) {
        game.undo_move(it->first, it->second);
    }
}

} // namespace gameai::mcts
