#include "SUS.h"

#include <algorithm>
#include <iostream>

namespace {

char other_symbol(char symbol) {
    return symbol == 'S' ? 'U' : 'S';
}

} // namespace

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    const char symbol = move.get_symbol();

    if (!in_bounds(row, column) || board[row][column] != BLANK) {
        return false;
    }
    if (symbol != 'S' && symbol != 'U') {
        return false;
    }

    board[row][column] = symbol;
    ++n_moves;

    // Count every SUS line that includes the newly placed letter.
    const int directions[4][2] = {
        {0, 1},  // horizontal
        {1, 0},  // vertical
        {1, 1},  // diagonal down-right
        {1, -1}  // diagonal down-left
    };
    int completed_lines = 0;

    for (const auto& direction : directions) {
        const int row_step = direction[0];
        const int column_step = direction[1];

        // The new move can be the first, middle, or last cell of a line.
        for (int move_position = 0; move_position < 3; ++move_position) {
            const int start_row = row - move_position * row_step;
            const int start_column = column - move_position * column_step;
            const int end_row = start_row + 2 * row_step;
            const int end_column = start_column + 2 * column_step;

            if (!in_bounds(start_row, start_column) ||
                !in_bounds(end_row, end_column)) {
                continue;
            }

            const int middle_row = start_row + row_step;
            const int middle_column = start_column + column_step;
            const bool is_sus = board[start_row][start_column] == 'S' &&
                                board[middle_row][middle_column] == 'U' &&
                                board[end_row][end_column] == 'S';
            if (is_sus) {
                ++completed_lines;
            }
        }
    }

    score_history.push_back(completed_lines);
    scores[player_index(symbol)] += completed_lines;
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();

    if (!in_bounds(row, column) || board[row][column] != move.get_symbol() ||
        score_history.empty()) {
        return false;
    }

    scores[player_index(move.get_symbol())] -= score_history.back();
    score_history.pop_back();
    board[row][column] = BLANK;
    --n_moves;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    const char symbol = player.get_symbol();
    return n_moves == 9 && score(symbol) > score(other_symbol(symbol));
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    const char symbol = player.get_symbol();
    return n_moves == 9 && score(symbol) < score(other_symbol(symbol));
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    const char symbol = player.get_symbol();
    return n_moves == 9 && score(symbol) == score(other_symbol(symbol));
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            if (board[row][column] == BLANK) {
                moves.emplace_back(row, column, symbol);
            }
        }
    }
    return moves;
}

int SUSSmartPlayer::search(SUSBoard& board, char turn, int depth) const {
    const char opponent = other_symbol(this->symbol);
    if (depth == 0) {
        return (board.score(this->symbol) - board.score(opponent)) * 100;
    }

    const auto moves = board.get_valid_moves(turn);
    if (moves.empty()) {
        return board.score(this->symbol) - board.score(opponent);
    }

    const bool maximizing = turn == this->symbol;
    int best_score = maximizing ? -10000 : 10000;

    for (const auto& move : moves) {
        board.update_board(move);
        const int score = search(board, other_symbol(turn), depth - 1);
        board.undo_move(move);

        if (maximizing) {
            best_score = std::max(best_score, score);
        } else {
            best_score = std::min(best_score, score);
        }
    }
    return best_score;
}

std::optional<bgf::Move<char>> SUSSmartPlayer::choose_move() {
    const auto* current_board =
        dynamic_cast<const SUSBoard*>(this->get_board_ptr());
    if (current_board == nullptr) {
        return std::nullopt;
    }

    SUSBoard board_copy = *current_board;
    const auto moves = board_copy.get_valid_moves(this->symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = -10000;
    std::optional<bgf::Move<char>> best_move;
    const char opponent = other_symbol(this->symbol);

    for (const auto& move : moves) {
        board_copy.update_board(move);
        const int score = search(board_copy, opponent, 8);
        board_copy.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    for (int index = 0; index < 2; ++index) {
        const char symbol = index == 0 ? 'S' : 'U';
        const std::string label = index == 0 ? "Player 1 (S)" : "Player 2 (U)";
        const std::string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            players[index] = std::make_shared<SUSSmartPlayer>(name, symbol);
        } else if (type == bgf::PlayerType::RANDOM) {
            players[index] = std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        } else {
            players[index] = std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int row;
    int column;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0-2): ";

    if (!(std::cin >> row >> column)) {
        return std::nullopt;
    }
    return bgf::Move<char>(row, column, player.get_symbol());
}
