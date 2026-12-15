#pragma once

#include "BoardGame_Framework.h"

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    int scores[2] = {0, 0};
    std::vector<int> score_history;

    int player_index(char symbol) const { return symbol == 'S' ? 0 : 1; }

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int score(char symbol) const { return scores[player_index(symbol)]; }
};

class SUSSmartPlayer : public bgf::Player<char> {
private:
    int search(SUSBoard& board, char turn, int depth) const;

public:
    SUSSmartPlayer(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};
