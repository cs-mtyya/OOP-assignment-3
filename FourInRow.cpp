#include "FourInRow.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {

constexpr int BOARD_ROWS = 6;
constexpr int BOARD_COLUMNS = 7;
constexpr int SEARCH_DEPTH = 5;
constexpr int WIN_SCORE = 100000;

char other_symbol(char symbol) {
    return symbol == 'X' ? 'O' : 'X';
}

int evaluate_board(const FourBoard& board, char ai_symbol) {
    const auto& cells = board.get_board_matrix();
    const char opponent = other_symbol(ai_symbol);
    int score = 0;

    // Pieces in the middle columns can form more possible winning lines.
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (cells[row][column] == ai_symbol) {
                score += 3 - std::abs(3 - column);
            } else if (cells[row][column] == opponent) {
                score -= 3 - std::abs(3 - column);
            }
        }
    }

    // Reward two or three in a row when the remaining cells are empty.
    const int directions[4][2] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            for (const auto& direction : directions) {
                const int end_row = row + 3 * direction[0];
                const int end_column = column + 3 * direction[1];
                if (end_row < 0 || end_row >= BOARD_ROWS ||
                    end_column < 0 || end_column >= BOARD_COLUMNS) {
                    continue;
                }

                int ai_count = 0;
                int opponent_count = 0;
                int empty_count = 0;
                for (int offset = 0; offset < 4; ++offset) {
                    const int r = row + offset * direction[0];
                    const int c = column + offset * direction[1];
                    if (cells[r][c] == ai_symbol) {
                        ++ai_count;
                    } else if (cells[r][c] == opponent) {
                        ++opponent_count;
                    } else {
                        ++empty_count;
                    }
                }

                if (opponent_count == 0) {
                    if (ai_count == 3 && empty_count == 1) score += 50;
                    if (ai_count == 2 && empty_count == 2) score += 10;
                }
                if (ai_count == 0) {
                    if (opponent_count == 3 && empty_count == 1) score -= 55;
                    if (opponent_count == 2 && empty_count == 2) score -= 10;
                }
            }
        }
    }
    return score;
}

} // namespace

FourBoard::FourBoard() : bgf::Board<char>(BOARD_ROWS, BOARD_COLUMNS, ' ') {}

bool FourBoard::update_board(const bgf::Move<char>& move) {
    const int column = move.get_y();
    if (column < 0 || column >= BOARD_COLUMNS) {
        return false;
    }

    // Pieces fall to the lowest unoccupied cell in the selected column.
    for (int row = BOARD_ROWS - 1; row >= 0; --row) {
        if (board[row][column] == ' ') {
            board[row][column] = move.get_symbol();
            ++n_moves;
            return true;
        }
    }
    return false;
}

bool FourBoard::win_at(int row, int column, char symbol) const {
    const int directions[4][2] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };

    for (const auto& direction : directions) {
        int connected = 1;
        for (const int sign : {-1, 1}) {
            for (int step = 1; step < 4; ++step) {
                const int r = row + sign * step * direction[0];
                const int c = column + sign * step * direction[1];
                if (!in_bounds(r, c) || board[r][c] != symbol) {
                    break;
                }
                ++connected;
            }
        }
        if (connected >= 4) {
            return true;
        }
    }
    return false;
}

bool FourBoard::is_win(const bgf::Player<char>& player) const {
    const char symbol = player.get_symbol();
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (board[row][column] == symbol && win_at(row, column, symbol)) {
                return true;
            }
        }
    }
    return false;
}

bool FourBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == BOARD_ROWS * BOARD_COLUMNS;
}

bool FourBoard::undo_move(const bgf::Move<char>& move) {
    const int column = move.get_y();
    if (column < 0 || column >= BOARD_COLUMNS) {
        return false;
    }

    // Undo the topmost piece, which is the last piece placed in this column.
    for (int row = 0; row < BOARD_ROWS; ++row) {
        if (board[row][column] != ' ') {
            board[row][column] = ' ';
            --n_moves;
            return true;
        }
    }
    return false;
}

std::unique_ptr<bgf::Board<char>> FourBoard::clone() const {
    return std::make_unique<FourBoard>(*this);
}

std::vector<bgf::Move<char>> FourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        if (board[0][column] == ' ') {
            moves.emplace_back(0, column, symbol);
        }
    }
    return moves;
}

int FourSmartPlayer::search(FourBoard& board, char turn, int depth,
                            int alpha, int beta) const {
    const char opponent = other_symbol(this->symbol);
    const auto moves = board.get_valid_moves(turn);

    if (depth == 0 || moves.empty()) {
        return evaluate_board(board, this->symbol);
    }

    const bool maximizing = turn == this->symbol;
    int best_score = maximizing ? -WIN_SCORE : WIN_SCORE;

    for (const auto& move : moves) {
        board.update_board(move);

        // Check whether the player who just moved has completed a line of four.
        bgf::Player<char> moved_player("search", turn, bgf::PlayerType::HUMAN);
        int score;
        if (board.is_win(moved_player)) {
            score = maximizing ? WIN_SCORE + depth : -WIN_SCORE - depth;
        } else {
            score = search(board, other_symbol(turn), depth - 1, alpha, beta);
        }
        board.undo_move(move);

        if (maximizing) {
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
        } else {
            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
        }

        if (alpha >= beta) {
            break; // Alpha-beta pruning: remaining moves cannot improve this line.
        }
    }
    return best_score;
}

std::optional<bgf::Move<char>> FourSmartPlayer::choose_move() {
    const auto* current_board =
        dynamic_cast<const FourBoard*>(this->get_board_ptr());
    if (current_board == nullptr) {
        return std::nullopt;
    }

    FourBoard board_copy = *current_board;
    const auto moves = board_copy.get_valid_moves(this->symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = -WIN_SCORE;
    std::optional<bgf::Move<char>> best_move;
    const char opponent = other_symbol(this->symbol);

    for (const auto& move : moves) {
        board_copy.update_board(move);
        int score;

        if (board_copy.is_win(*this)) {
            score = WIN_SCORE;
        } else {
            score = search(board_copy, opponent, SEARCH_DEPTH - 1,
                           -WIN_SCORE, WIN_SCORE);
        }
        board_copy.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    for (int index = 0; index < 2; ++index) {
        std::string name;
        std::cout << "Enter player " << index + 1 << " name: ";
        std::getline(std::cin >> std::ws, name);

        int choice;
        std::cout << "1. Human  2. Random  3. Smart AI\n> ";
        if (!(std::cin >> choice) || choice < 1 || choice > 3) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            choice = 1;
        }

        const char symbol = index == 0 ? 'X' : 'O';
        if (choice == 3) {
            players[index] = std::make_shared<FourSmartPlayer>(name, symbol);
        } else if (choice == 2) {
            players[index] =
                std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        } else {
            players[index] = std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> FourConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int column;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), choose a column (0-6): ";
    if (!(std::cin >> column)) {
        return std::nullopt;
    }
    return bgf::Move<char>(0, column, player.get_symbol());
}
