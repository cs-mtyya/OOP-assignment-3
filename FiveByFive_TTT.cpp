#include "FiveByFive_TTT.h"
#include <algorithm>
#include <iostream>
#include <limits>
FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5, 5, '.') {}
bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != blank) return false;
    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}
bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == blank) return false;
    board[x][y] = blank;
    n_moves--;
    return true;
}
std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}
int FiveByFiveBoard::count_three(char sym) const {
    int count = 0;
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (j <= 2 && board[i][j] == sym && board[i][j + 1] == sym && board[i][j + 2] == sym) count++;
            if (i <= 2 && board[i][j] == sym && board[i + 1][j] == sym && board[i + 2][j] == sym) count++;
            if (i <= 2 && j <= 2 && board[i][j] == sym && board[i + 1][j + 1] == sym && board[i + 2][j + 2] == sym) count++;
            if (i <= 2 && j >= 2 && board[i][j] == sym && board[i + 1][j - 1] == sym && board[i + 2][j - 2] == sym) count++;
        }
    }
    return count;
}
bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char my_sym = player.get_symbol();
    char other_sym = (my_sym == 'X') ? 'O' : 'X';
    return count_three(my_sym) > count_three(other_sym);
}
bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char my_sym = player.get_symbol();
    char other_sym = (my_sym == 'X') ? 'O' : 'X';
    return count_three(my_sym) < count_three(other_sym);
}
bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char my_sym = player.get_symbol();
    char other_sym = (my_sym == 'X') ? 'O' : 'X';
    return count_three(my_sym) == count_three(other_sym);
}
std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            if (board[i][j] == blank)
                moves.push_back(bgf::Move<char>(i, j, symbol));
    return moves;
}
char FiveByFiveSmartAI::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}
int FiveByFiveSmartAI::evaluate(const FiveByFiveBoard& sim_board) const {
    char opp = opponent_symbol();
    int score = (sim_board.count_three(symbol) - sim_board.count_three(opp)) * 10;
    const int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            for (const auto& d : directions) {
                if (!sim_board.in_bounds(i + 2 * d[0], j + 2 * d[1])) continue;
                int mine = 0, theirs = 0;
                for (int k = 0; k < 3; k++) {
                    char c = sim_board.get_cell(i + k * d[0], j + k * d[1]);
                    if (c == symbol) mine++;
                    else if (c == opp) theirs++;
                }
                if (theirs == 0 && mine == 2) score++;
                if (mine == 0 && theirs == 2) score--;
            }
        }
    }
    return score;
}
int FiveByFiveSmartAI::minimax(FiveByFiveBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (sim_board.get_n_moves() >= 24) {
        int diff = sim_board.count_three(symbol) - sim_board.count_three(opponent_symbol());
        if (diff > 0) return WIN_SCORE + depth;
        if (diff < 0) return -WIN_SCORE - depth;
        return 0;
    }
    if (depth == 0) return evaluate(sim_board);

    char turn = is_maximizing ? symbol : opponent_symbol();
    int best = is_maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (const auto& move : sim_board.get_valid_moves(turn)) {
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
std::optional<bgf::Move<char>> FiveByFiveSmartAI::choose_move() {
    const bgf::Board<char>* current = this->get_board_ptr();
    if (!current) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = current->clone();
    FiveByFiveBoard* sim_board = dynamic_cast<FiveByFiveBoard*>(copy.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;
    std::shuffle(moves.begin(), moves.end(), rng);

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, SEARCH_DEPTH - 1, best_score, std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };
    std::string labels[2] = { "Player X", "Player O" };
    for (int i = 0; i < 2; i++) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);
        if (type == bgf::PlayerType::HUMAN)
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        else if (type == bgf::PlayerType::AI)
            players[i] = std::make_shared<FiveByFiveSmartAI>(name, symbols[i]);
        else
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
    }
    return players;
}
std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-4): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}