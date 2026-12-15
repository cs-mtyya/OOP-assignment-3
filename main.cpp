#include "BoardGame_Framework.h"
#include "Memory_TTT.h"
#include "infinity.h"
#include "BoardGames/FiveByFive_TTT.h"
#include <iostream>

void play_infinity() {
    auto ui = std::make_shared<InfinityConsoleUI>();
#include "BoardGame_Framework.h"
#include "Memory_TTT.h"
#include "infinity.h"
#include "BoardGames/FiveByFive_TTT.h"
#include "BoardGames/Word_TTT.h"
#include <iostream>
#include <limits>

    void play_infinity() {
        auto ui = std::make_shared<InfinityConsoleUI>();
        auto board = std::make_shared<InfinityBoard>();
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_memory() {
        auto ui = std::make_shared<MemoryConsoleUI>();
        auto board = std::make_shared<MemoryBoard>();
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_five_by_five() {
        auto ui = std::make_shared<FiveByFiveConsoleUI>();
        auto board = std::make_shared<FiveByFiveBoard>();
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_word() {
        auto ui = std::make_shared<WordConsoleUI>();
        auto board = std::make_shared<WordBoard>();
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    int main() {
        while (true) {
            std::cout << "\n==============================\n"
                << "    FCAI Board Games Menu\n"
                << "==============================\n"
                << "1. Infinity Tic-Tac-Toe\n"
                << "2. Memory Tic-Tac-Toe (3x3)\n"
                << "3. 5x5 Tic-Tac-Toe\n"
                << "4. Word Tic-Tac-Toe\n"
                << "0. Exit\n"
                << "Choose a game: ";

            int choice;
            if (!(std::cin >> choice)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                continue;
            }

            if (choice == 0) break;

            switch (choice) {
            case 1:
                play_infinity();
                break;
            case 2:
                play_memory();
                break;
            case 3:
                play_five_by_five();
                break;
            case 4:
                play_word();
                break;
            default:
                std::cout << "Invalid choice. Try again.\n";
                break;
            }
        }
    }