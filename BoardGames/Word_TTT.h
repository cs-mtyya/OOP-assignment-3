#pragma once
#include "../BoardGame_Framework.h"
#include <set>
#include <string>
class WordBoard : public bgf::Board<char> {
private:
    std::set<std::string> words;

public:
    WordBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bgf::Move<char> get_best_move(char symbol) const;
};
class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
class WordSmartAI : public bgf::Player<char> {
public:
    WordSmartAI(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override;
};