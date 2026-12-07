#include "Memory_TTT.h"
#include <iostream>
#include <limits>

MemoryBoard::MemoryBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    n_moves++;
    return true;
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display = board;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (display[i][j] != BLANK) {
                display[i][j] = HIDDEN;
            }
        }
    }
    return display;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();

    for (int i = 0; i < 3; i++) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) {
            return true;
        }
    }

    for (int j = 0; j < 3; j++) {
        if (board[0][j] == sym && board[1][j] == sym && board[2][j] == sym) {
            return true;
        }
    }

    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) {
        return true;
    }

    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) {
        return true;
    }

    return false;
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

MemoryConsoleUI::MemoryConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    std::string name1 = prompt_player_name("Player X");
    bgf::PlayerType type1 = prompt_player_type("Player X");
    if (type1 == bgf::PlayerType::AI) {
        display_message("Smart AI not available yet, using Random Computer.");
        players[0] = std::make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    }
    else if (type1 == bgf::PlayerType::RANDOM) {
        players[0] = std::make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    }
    else {
        players[0] = std::make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
    }

    std::string name2 = prompt_player_name("Player O");
    bgf::PlayerType type2 = prompt_player_type("Player O");
    if (type2 == bgf::PlayerType::AI) {
        display_message("Smart AI not available yet, using Random Computer.");
        players[1] = std::make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    }
    else if (type2 == bgf::PlayerType::RANDOM) {
        players[1] = std::make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    }
    else {
        players[1] = std::make_shared<bgf::Player<char>>(name2, 'O', bgf::PlayerType::HUMAN);
    }

    return players;
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-2): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}