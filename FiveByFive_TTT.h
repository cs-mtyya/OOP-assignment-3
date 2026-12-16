#pragma once
#include "BoardGame_Framework.h"
class FiveByFiveBoard : public bgf::Board<char> {
private:
    char blank = '.';
public:
    FiveByFiveBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    int count_three(char sym) const;
};
class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
class FiveByFiveSmartAI : public bgf::Player<char> {
private:
    static constexpr int SEARCH_DEPTH = 4;
    static constexpr int WIN_SCORE = 100000;
    std::mt19937 rng{ std::random_device{}() };

    char opponent_symbol() const;
    int evaluate(const FiveByFiveBoard& sim_board) const;
    int minimax(FiveByFiveBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FiveByFiveSmartAI(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override;
};