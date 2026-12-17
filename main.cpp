#include "BoardGame_Framework.h"
#include "Memory_TTT.h"
#include "infinity.h"
#include "Word_TTT.h"
#include "FiveByFive_TTT.h"
#include "44tictac.h"
#include "Diamond.h"
#include "Misere_TTT.h"
#include "numerical.h"
#include "pyramid.h"
#include "SUS.h"
#include "FourInRow.h"
#include <iostream>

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

void play_word() {
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>();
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

void play_4x4() {
    auto ui = std::make_shared<XO4x4ConsoleUI>();
    auto board = std::make_shared<XO4x4Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    if (game.get_status() == bgf::GameStatus::LOSE) {
    std::cout << game.get_current_player().get_symbol() << " loses!\n";
}
}

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_sus() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_row() {
    auto ui = std::make_shared<FourConsoleUI>();
    auto board = std::make_shared<FourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "    FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS Tic-Tac-Toe\n"
            << "2. Four-in-a-Row\n"
            << "3. 5×5 Tic-Tac-Toe\n"
            << "4. Word Tic-Tac-Toe\n"
            << "5. Misère Tic-Tac-Toe\n"
            << "6. Diamond Tic-Tac-Toe\n"
            << "7. 4×4 Tic-Tac-Toe\n"
            << "8. Pyramid Tic-Tac-Toe\n"
            << "9. Numerical Tic-Tac-Toe\n"
            << "10. Infinity Tic-Tac-Toe\n"
            << "11. Memory Tic-Tac-Toe\n"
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
        play_sus();
        break;

        case 2:
        play_four_in_row();
        break;

        case 3:
        play_five_by_five();
        break;

        case 4:
        play_word();
        break;

        case 5:
        play_misere();
        break;

        case 6:
        play_diamond();
        break;

        case 7:
        play_4x4();
        break;

        case 8:
        play_pyramid();
        break;

        case 9:
        play_numerical();
        break;

        case 10:
        play_infinity();
        break;

        case 11:
        play_memory();
        break;

        default:
        std::cout << "Invalid choice. Try again.\n";
        break;
        }
    }
}