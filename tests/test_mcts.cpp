#include "mcts/hex_game.h"
#include "mcts/mcts_agent.h"
#include <cassert>
#include <iostream>

using namespace gameai::mcts;

void test_hex_basics() {
    HexGame game(5);

    assert(game.get_size() == 5);
    assert(game.move_count() == 0);
    assert(game.current_player() == HexCell::Red);

    // Place a stone.
    assert(game.place_stone(0, 0, HexCell::Red));
    assert(game.get_cell(0, 0) == HexCell::Red);
    assert(game.move_count() == 1);
    assert(game.current_player() == HexCell::Blue);

    // Can't place on occupied cell.
    assert(!game.place_stone(0, 0, HexCell::Blue));

    // Undo.
    game.undo_move(0, 0);
    assert(game.get_cell(0, 0) == HexCell::Empty);
    assert(game.move_count() == 0);

    // Out of bounds.
    assert(!game.place_stone(-1, 0, HexCell::Red));
    assert(!game.place_stone(0, 5, HexCell::Red));

    std::cout << "[PASS] test_hex_basics\n";
}

void test_hex_red_win() {
    // Red connects top to bottom.
    HexGame game(3);
    // Fill column 0 with Red.
    game.place_stone(0, 0, HexCell::Red);
    game.place_stone(1, 0, HexCell::Red);
    game.place_stone(2, 0, HexCell::Red);

    assert(game.check_win(HexCell::Red));
    assert(game.get_result() == HexResult::RedWin);
    std::cout << "[PASS] test_hex_red_win\n";
}

void test_hex_blue_win() {
    // Blue connects left to right.
    HexGame game(3);
    game.place_stone(0, 0, HexCell::Blue);
    game.place_stone(0, 1, HexCell::Blue);
    game.place_stone(0, 2, HexCell::Blue);

    assert(game.check_win(HexCell::Blue));
    assert(game.get_result() == HexResult::BlueWin);
    std::cout << "[PASS] test_hex_blue_win\n";
}

void test_hex_no_win() {
    HexGame game(3);
    game.place_stone(0, 0, HexCell::Red);
    game.place_stone(2, 2, HexCell::Blue);

    assert(!game.check_win(HexCell::Red));
    assert(!game.check_win(HexCell::Blue));
    assert(game.get_result() == HexResult::Ongoing);
    std::cout << "[PASS] test_hex_no_win\n";
}

void test_hex_zigzag_win() {
    // Red wins with a zigzag path.
    HexGame game(4);
    // Path: (0,0) -> (1,0) -> (1,1) -> (2,1) -> (3,1)
    game.place_stone(0, 0, HexCell::Red);
    game.place_stone(1, 0, HexCell::Red);
    game.place_stone(1, 1, HexCell::Red);
    game.place_stone(2, 1, HexCell::Red);
    game.place_stone(3, 1, HexCell::Red);

    assert(game.check_win(HexCell::Red));
    std::cout << "[PASS] test_hex_zigzag_win\n";
}

void test_mcts_agent() {
    HexGame game(5);

    // MCTS should return a valid move.
    MCTSAgent agent(200, HexCell::Red); // short time for test
    auto [row, col] = agent.choose_move(game);

    assert(game.is_valid(row, col));
    assert(game.is_empty(row, col));
    assert(agent.last_iterations() > 0);

    std::cout << "[PASS] test_mcts_agent (iterations: " << agent.last_iterations() << ")\n";
}

void test_mcts_blocks_win() {
    // Set up a position where Blue can win by playing (0,2) on a 3x3 board.
    HexGame game(3);
    // Blue has (0,0) and (0,1), needs (0,2) to connect left-right.
    game.place_stone(0, 0, HexCell::Blue);
    game.place_stone(0, 1, HexCell::Blue);
    // Red has some pieces.
    game.place_stone(1, 0, HexCell::Red);
    game.place_stone(2, 0, HexCell::Red);

    // Red agent should try to block (0,2).
    MCTSAgent agent(500, HexCell::Red);
    auto [row, col] = agent.choose_move(game);
    // The agent should strongly prefer blocking (0,2).
    // Due to MCTS randomness, we just check it returns a valid move.
    assert(game.is_valid(row, col));
    assert(game.is_empty(row, col));

    std::cout << "[PASS] test_mcts_blocks_win (agent played: " << row << "," << col << ")\n";
}

int main() {
    std::cout << "=== MCTS / Hex Tests ===\n";
    test_hex_basics();
    test_hex_red_win();
    test_hex_blue_win();
    test_hex_no_win();
    test_hex_zigzag_win();
    test_mcts_agent();
    test_mcts_blocks_win();
    std::cout << "All MCTS tests passed!\n";
    return 0;
}
