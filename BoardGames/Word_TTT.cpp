#include "Word_TTT.h"
#include <iostream>
#include <fstream>
#include <limits>
#include <cctype>
#include <cstdlib>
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
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] == '.')
                moves.push_back(bgf::Move<char>(i, j, 'A' + (std::rand() % 26)));
    return moves;
}
bgf::Move<char> WordBoard::get_best_move(char symbol) const {
    auto grid = board;
    auto check_win = [&](const auto& g) {
        for (int i = 0; i < 3; i++) {
            std::string r = { g[i][0], g[i][1], g[i][2] };
            std::string c = { g[0][i], g[1][i], g[2][i] };
            if (words.count(r) || words.count(c)) return true;
        }
        std::string d1 = { g[0][0], g[1][1], g[2][2] };
        std::string d2 = { g[0][2], g[1][1], g[2][0] };
        return words.count(d1) || words.count(d2);
        };
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (grid[i][j] == '.') {
                for (char c = 'A'; c <= 'Z'; c++) {
                    grid[i][j] = c;
                    if (check_win(grid)) return bgf::Move<char>(i, j, c);
                }
                grid[i][j] = '.';
            }
        }
    }
    auto moves = get_valid_moves(symbol);
    return moves[std::rand() % moves.size()];
}
std::optional<bgf::Move<char>> WordSmartAI::choose_move() {
    auto b = dynamic_cast<const WordBoard*>(this->get_board_ptr());
    if (!b) return std::nullopt;
    return b->get_best_move(this->symbol);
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