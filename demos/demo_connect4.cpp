#include "minimax/connect4.h"
#include "minimax/minimax_agent.h"
#include <iostream>
#include <string>
#include <chrono>

using namespace gameai::minimax;

int main() {
    std::cout << "=== Connect 4: Human (X) vs AI (O) ===\n";
    std::cout << "Enter column number (0-6) to drop a piece.\n";
    std::cout << "Enter 'q' to quit.\n\n";

    Connect4 game;
    MinimaxAgent agent(8, Cell::Player2);

    bool human_turn = true;

    while (game.get_result() == GameResult::Ongoing) {
        game.print();
        std::cout << "\n";

        if (human_turn) {
            std::cout << "Your turn (X). Column: ";
            std::string input;
            std::getline(std::cin, input);
            if (input == "q" || input == "Q") {
                std::cout << "Game aborted.\n";
                return 0;
            }

            int col;
            try {
                col = std::stoi(input);
            } catch (...) {
                std::cout << "Invalid input. Enter a number 0-6.\n";
                continue;
            }

            if (!game.is_valid_column(col)) {
                std::cout << "Invalid column. Try again.\n";
                continue;
            }

            game.drop_piece(col, Cell::Player1);
            human_turn = false;
        } else {
            std::cout << "AI is thinking...\n";
            auto start = std::chrono::steady_clock::now();
            int col = agent.choose_move(game);
            auto elapsed = std::chrono::steady_clock::now() - start;
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();

            game.drop_piece(col, Cell::Player2);
            std::cout << "AI plays column " << col
                      << " (evaluated " << agent.last_nodes_evaluated()
                      << " nodes in " << ms << "ms)\n\n";
            human_turn = true;
        }
    }

    game.print();
    std::cout << "\n";

    switch (game.get_result()) {
        case GameResult::Player1Win: std::cout << "You win!\n"; break;
        case GameResult::Player2Win: std::cout << "AI wins!\n"; break;
        case GameResult::Draw:       std::cout << "It's a draw!\n"; break;
        default: break;
    }

    return 0;
}
