#include "Word_TTT.h"
#include <iostream>
#include <fstream>
#include <limits>
#include <cctype>
#include <cstdlib>
#include <algorithm>
WordBoard::WordBoard() : bgf::Board<char>(3, 3, '.') {
    std::ifstream file("dic.txt");
    if (!file.is_open()) file.open("../dic.txt");
    std::string w;
    while (file >> w) {
        for (char& c : w) c = std::toupper(c);
        words.insert(w);
    }
}
bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char sym = std::toupper(move.get_symbol());
    if (!in_bounds(x, y) || board[x][y] != '.' || !std::isalpha(sym)) return false;
    board[x][y] = sym;
    n_moves++;
    return true;
}
bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == '.') return false;
    board[x][y] = '.';
    n_moves--;
    return true;
}
bool WordBoard::is_win(const bgf::Player<char>& player) const {
    for (int i = 0; i < 3; i++) {
        std::string row = { board[i][0], board[i][1], board[i][2] };
        std::string col = { board[0][i], board[1][i], board[2][i] };
        if (words.count(row) || words.count(col)) return true;
    }
    std::string d1 = { board[0][0], board[1][1], board[2][2] };
    std::string d2 = { board[0][2], board[1][1], board[2][0] };
    return words.count(d1) || words.count(d2);
}
bool WordBoard::is_lose(const bgf::Player<char>& player) const { return false; }

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}
std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] == '.')
                moves.push_back(bgf::Move<char>(i, j, 'A' + (std::rand() % 26)));
    return moves;
}
int WordSmartAI::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    std::vector<bgf::Move<char>> cells = sim_board.get_valid_moves(symbol);
    int best = is_maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (const auto& cell : cells) {
        for (char letter = 'A'; letter <= 'Z'; letter++) {
            bgf::Move<char> move(cell.get_x(), cell.get_y(), letter);
            sim_board.update_board(move);

            int score;
            if (sim_board.is_win(*this)) score = is_maximizing ? WIN_SCORE + depth : -WIN_SCORE - depth;
            else if (sim_board.get_n_moves() == 9 || depth == 1) score = 0;
            else score = minimax(sim_board, depth - 1, alpha, beta, !is_maximizing);

            sim_board.undo_move(move);

            if (is_maximizing) {
                best = std::max(best, score);
                alpha = std::max(alpha, best);
            }
            else {
                best = std::min(best, score);
                beta = std::min(beta, best);
            }
            if (alpha >= beta) return best;
        }
    }
    return best;
}
std::optional<bgf::Move<char>> WordSmartAI::choose_move() {
    const bgf::Board<char>* current = this->get_board_ptr();
    if (!current) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = current->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> moves;
    for (const auto& cell : sim_board->get_valid_moves(symbol))
        for (char letter = 'A'; letter <= 'Z'; letter++)
            moves.emplace_back(cell.get_x(), cell.get_y(), letter);
    if (moves.empty()) return std::nullopt;
    std::shuffle(moves.begin(), moves.end(), rng);

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        sim_board->update_board(move);

        int score;
        if (sim_board->is_win(*this)) score = WIN_SCORE + SEARCH_DEPTH;
        else if (sim_board->get_n_moves() == 9) score = 0;
        else score = minimax(*sim_board, SEARCH_DEPTH - 1, best_score, std::numeric_limits<int>::max(), false);

        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    std::string labels[2] = { "Player 1", "Player 2" };
    for (int i = 0; i < 2; i++) {
        std::string name = prompt_player_name(labels[i]);
        auto type = prompt_player_type(labels[i]);
        if (type == bgf::PlayerType::HUMAN)
            players[i] = std::make_shared<bgf::Player<char>>(name, '1' + i, bgf::PlayerType::HUMAN);
        else if (type == bgf::PlayerType::AI)
            players[i] = std::make_shared<WordSmartAI>(name, '1' + i);
        else
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, '1' + i);
    }
    return players;
}
std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << player.get_name() << ", enter row (0-2), col (0-2), letter (A-Z): ";
    if (!(std::cin >> x >> y >> letter)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, std::toupper(letter));
}