#include "FiveByFive_TTT.h"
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
bgf::Move<char> FiveByFiveBoard::get_best_move(char sym) const {
    char opp = (sym == 'X') ? 'O' : 'X';
    int best_score = -100000;
    bgf::Move<char> best_move(0, 0, sym);

    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (board[i][j] == blank) {
                FiveByFiveBoard temp = *this;
                temp.board[i][j] = sym;
                int my_gain = temp.count_three(sym) - count_three(sym);

                temp.board[i][j] = opp;
                int opp_gain = temp.count_three(opp) - count_three(opp);

                int score = my_gain * 2 + opp_gain;
                if (score > best_score) {
                    best_score = score;
                    best_move = bgf::Move<char>(i, j, sym);
                }
            }
        }
    }
    return best_move;
}
std::optional<bgf::Move<char>> FiveByFiveSmartAI::choose_move() {
    auto b = dynamic_cast<const FiveByFiveBoard*>(this->get_board_ptr());
    if (!b) return std::nullopt;
    return b->get_best_move(this->symbol);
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