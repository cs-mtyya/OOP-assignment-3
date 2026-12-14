#include "Diamond.h"
#include <cstdlib>
#include <iostream>
#include <limits>

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(5, 5, BLANK) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (std::abs(i - 2) + std::abs(j - 2) > 2) {
                board[i][j] = OUTSIDE;
            }
        }
    }
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::has_line(char symbol, int length, int dx, int dy) const {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            int count = 0;
            while (count < length && in_bounds(i + count * dx, j + count * dy)
                && board[i + count * dx][j + count * dy] == symbol) {
                ++count;
            }
            if (count == length) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    const int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int a = 0; a < 4; ++a) {
        for (int b = 0; b < 4; ++b) {
            if (a != b
                && has_line(s, 4, directions[a][0], directions[a][1])
                && has_line(s, 3, directions[b][0], directions[b][1])) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return get_valid_moves(player.get_symbol()).empty() && !is_win(player);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    auto inside = [&matrix](int i, int j) {
        return i >= 0 && i < 5 && j >= 0 && j < 5 && matrix[i][j] != ' ';
    };

    std::cout << "\n     0   1   2   3   4\n";

    for (int i = 0; i <= 5; ++i) {
        std::cout << "   ";
        for (int j = 0; j <= 5; ++j) {
            bool corner = inside(i - 1, j - 1) || inside(i - 1, j) || inside(i, j - 1) || inside(i, j);
            std::cout << (corner ? '+' : ' ');
            if (j < 5) {
                std::cout << (inside(i - 1, j) || inside(i, j) ? "---" : "   ");
            }
        }
        std::cout << "\n";

        if (i < 5) {
            std::cout << ' ' << i << ' ';
            for (int j = 0; j <= 5; ++j) {
                std::cout << (inside(i, j - 1) || inside(i, j) ? '|' : ' ');
                if (j < 5) {
                    std::cout << ' ' << (inside(i, j) ? matrix[i][j] : ' ') << ' ';
                }
            }
            std::cout << "\n";
        }
    }
    std::cout << "\n";
}