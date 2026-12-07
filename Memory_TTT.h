#pragma once
#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>
class MemoryBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN = '#';
public:
    MemoryBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};
class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};