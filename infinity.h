
#ifndef INFINITY_GAME_H
#define INFINITY_GAME_H

#include <deque>

#include "BoardGame_Framework.h"

class InfinityBoard : public bgf::Board<char> {
    static constexpr char BLANK = ' ';
    static constexpr int VANISH_FROM_MOVE = 7;
    static constexpr int MAX_MOVES = 100;

    
    struct Undo {
        int x, y;
        char symbol;
        bool removed;
        int rx, ry;
        char rsymbol;
        char prev_winner;
    };

    std::deque<std::pair<int, int>> order;  
    std::vector<Undo> history;              
    char winner = BLANK;                    

    bool has_three(char symbol) const;

public:
    InfinityBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;  

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

class InfinityMinimaxPlayer : public bgf::Player<char> {
    static constexpr int SEARCH_DEPTH = 8;
    std::mt19937 rng{std::random_device{}()};

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing);

public:
    InfinityMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

#endif
