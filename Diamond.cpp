#include "Diamond.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, BLANK) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (std::abs(i - 3) + std::abs(j - 3) > 3) {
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

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] == OUTSIDE) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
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

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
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

DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char DiamondMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::score_lines(const bgf::Board<char>& sim_board, char player_symbol) const {
    const int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int total = 0;

    for (int i = 0; i < sim_board.get_rows(); ++i) {
        for (int j = 0; j < sim_board.get_columns(); ++j) {
            for (const auto& d : directions) {
                for (int length = 3; length <= 4; ++length) {
                    int count = 0;
                    bool open = true;

                    for (int k = 0; k < length && open; ++k) {
                        int x = i + k * d[0];
                        int y = j + k * d[1];

                        if (!sim_board.in_bounds(x, y)) {
                            open = false;
                        }
                        else if (sim_board.get_cell(x, y) == player_symbol) {
                            ++count;
                        }
                        else if (sim_board.get_cell(x, y) != DiamondBoard::BLANK) {
                            open = false;
                        }
                    }

                    if (open) {
                        total += count * count;
                    }
                }
            }
        }
    }
    return total;
}

int DiamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::AI);

    if (sim_board.is_win(me)) return WIN_SCORE + depth;
    if (sim_board.is_win(opponent)) return -WIN_SCORE - depth;

    char turn = is_maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(turn);

    if (moves.empty()) return 0;
    if (depth == 0) return score_lines(sim_board, symbol) - score_lines(sim_board, opponent_symbol());

    int best = is_maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth - 1, alpha, beta, !is_maximizing);
        sim_board.undo_move(move);

        if (is_maximizing) {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        }
        else {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }

        if (alpha >= beta) break;
    }
    return best;
}

std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
    std::unique_ptr<bgf::Board<char>> sim_board = get_board_ptr()->clone();

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : sim_board->get_valid_moves(symbol)) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, MAX_DEPTH - 1, best_score, std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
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
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondMinimaxPlayer>(name, symbol);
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
        << "), enter x and y (0 to 6): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 6: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    auto inside = [&matrix](int i, int j) {
        return i >= 0 && i < 7 && j >= 0 && j < 7 && matrix[i][j] != ' ';
    };

    std::cout << "\n     0   1   2   3   4   5   6\n";

    for (int i = 0; i <= 7; ++i) {
        std::cout << "   ";
        for (int j = 0; j <= 7; ++j) {
            bool corner = inside(i - 1, j - 1) || inside(i - 1, j) || inside(i, j - 1) || inside(i, j);
            std::cout << (corner ? '+' : ' ');
            if (j < 7) {
                std::cout << (inside(i - 1, j) || inside(i, j) ? "---" : "   ");
            }
        }
        std::cout << "\n";

        if (i < 7) {
            std::cout << ' ' << i << ' ';
            for (int j = 0; j <= 7; ++j) {
                std::cout << (inside(i, j - 1) || inside(i, j) ? '|' : ' ');
                if (j < 7) {
                    std::cout << ' ' << (inside(i, j) ? matrix[i][j] : ' ') << ' ';
                }
            }
            std::cout << "\n";
        }
    }
    std::cout << "\n";
}