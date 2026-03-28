#include "mcts/hex_game.h"
#include "mcts/mcts_agent.h"
#include <iostream>
#include <string>
#include <sstream>

using namespace gameai::mcts;

int main() {
    constexpr int board_size = 7;
    std::cout << "=== Hex Game: Human (Red) vs AI (Blue) ===\n";
    std::cout << "Board size: " << board_size << "x" << board_size << "\n";
    std::cout << "Red connects top-bottom, Blue connects left-right.\n";
    std::cout << "Enter moves as 'row col' (e.g., '3 4'). Enter 'q' to quit.\n\n";

    HexGame game(board_size);
    MCTSAgent agent(1000, HexCell::Blue);

    while (game.get_result() == HexResult::Ongoing) {
        game.print();
        std::cout << "\n";

        HexCell current = game.current_player();

        if (current == HexCell::Red) {
            // Human turn.
            std::cout << "Your turn (Red). Enter row col: ";
            std::string input;
            std::getline(std::cin, input);
            if (input == "q" || input == "Q") {
                std::cout << "Game aborted.\n";
                return 0;
            }

            std::istringstream iss(input);
            int row, col;
            if (!(iss >> row >> col)) {
                std::cout << "Invalid input. Enter two numbers.\n";
                continue;
            }

            if (!game.is_valid(row, col)) {
                std::cout << "Out of bounds. Try again.\n";
                continue;
            }
            if (!game.is_empty(row, col)) {
                std::cout << "Cell occupied. Try again.\n";
                continue;
            }

            game.place_stone(row, col, HexCell::Red);
        } else {
            // AI turn.
            std::cout << "AI (Blue) is thinking...\n";
            auto [row, col] = agent.choose_move(game);
            game.place_stone(row, col, HexCell::Blue);
            std::cout << "AI plays: " << row << " " << col
                      << " (" << agent.last_iterations() << " MCTS iterations)\n\n";
        }
    }

    game.print();
    std::cout << "\n";

    auto result = game.get_result();
    if (result == HexResult::RedWin)
        std::cout << "Red (You) wins!\n";
    else
        std::cout << "Blue (AI) wins!\n";

    return 0;
}
