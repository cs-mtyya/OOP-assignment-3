
#ifndef NUMERICAL_GAME_H
#define NUMERICAL_GAME_H

#include "BoardGame_Framework.h"

class NumericalBoard : public bgf::Board<int> {
    static constexpr int BLANK = 0;

    int last_side() const { return n_moves % 2 == 1 ? 1 : 2; }  

public:
    NumericalBoard();
    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_lose(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int side) const override;  
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();
    void display_board_matrix(const std::vector<std::vector<int>>& matrix)const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;  
};

class NumericalMinimaxPlayer : public bgf::Player<int> {
    static constexpr int SEARCH_DEPTH = 4;
    std::mt19937 rng{std::random_device{}()};

    int opponent_side() const { return 3 - symbol; }
    int minimax(bgf::Board<int>& sim_board, int depth, bool is_maximizing);

public:
    NumericalMinimaxPlayer(std::string name, int side);
    std::optional<bgf::Move<int>> choose_move() override;
};

#endif