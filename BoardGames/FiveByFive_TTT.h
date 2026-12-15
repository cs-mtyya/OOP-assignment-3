#pragma once
#include "../BoardGame_Framework.h"
class FiveByFiveBoard : public bgf::Board<char> {
private:
    char blank = '.';
    int count_three(char sym) const;
public:
    FiveByFiveBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bgf::Move<char> get_best_move(char sym) const;
};
class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
class FiveByFiveSmartAI : public bgf::Player<char> {
public:
    FiveByFiveSmartAI(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override;
};