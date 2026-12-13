#include "Numerical_Game.h"

#include <climits>

namespace {
using Matrix = std::vector<std::vector<int>>;
constexpr int TARGET = 15;

// The 8 lines of a 3x3 board as (row, col) triples.
const int LINES[8][3][2] = {{{0, 0}, {0, 1}, {0, 2}}, {{1, 0}, {1, 1}, {1, 2}}, {{2, 0}, {2, 1}, {2, 2}},
                            {{0, 0}, {1, 0}, {2, 0}}, {{0, 1}, {1, 1}, {2, 1}}, {{0, 2}, {1, 2}, {2, 2}},
                            {{0, 0}, {1, 1}, {2, 2}}, {{0, 2}, {1, 1}, {2, 0}}};

bool line_sums_to_target(const Matrix& m) {
    for (const auto& L : LINES) {
        const int a = m[L[0][0]][L[0][1]], b = m[L[1][0]][L[1][1]], c = m[L[2][0]][L[2][1]];
        if (a && b && c && a + b + c == TARGET) return true;
    }
    return false;
}

std::array<bool, 10> used_numbers(const Matrix& m) {
    std::array<bool, 10> used{};
    for (const auto& row : m)
        for (int v : row)
            if (v > 0) used[v] = true;
    return used;
}


int evaluate(const Matrix& m, int my_side) {
    const auto used = used_numbers(m);
    int score = 0;
    for (const auto& L : LINES) {
        int sum = 0, filled = 0;
        for (const auto& cell : L) {
            int v = m[cell[0]][cell[1]];
            if (v) { sum += v; ++filled; }
        }
        if (filled != 2) continue;
        const int need = TARGET - sum;
        if (need < 1 || need > 9 || used[need]) continue;
        const int completer = (need % 2 == 1) ? 1 : 2;
        score += (completer == my_side) ? 10 : -10;
    }
    return score;
}
}  


NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, BLANK) {}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    const int x = move.get_x(), y = move.get_y(), num = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (num < 1 || num > 9 || used_numbers(board)[num]) return false;  
    const bool player1_turn = (n_moves % 2 == 0);
    if ((num % 2 == 1) != player1_turn) return false;  
    board[x][y] = num;
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    const int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}


bool NumericalBoard::is_win(const bgf::Player<int>& p) const {
    return line_sums_to_target(board) && last_side() == p.get_symbol();
}
bool NumericalBoard::is_lose(const bgf::Player<int>& p) const {
    return line_sums_to_target(board) && last_side() != p.get_symbol();
}
bool NumericalBoard::is_draw(const bgf::Player<int>& /*p*/) const {
    return n_moves == rows * columns && !line_sums_to_target(board);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const { return std::make_unique<NumericalBoard>(*this); }

// Every (empty cell, unused number of the right parity) pair.
std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int side) const {
    const auto used = used_numbers(board);
    std::vector<bgf::Move<int>> moves;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != BLANK) continue;
            for (int num = (side == 1 ? 1 : 2); num <= 9; num += 2)
                if (!used[num]) moves.emplace_back(r, c, num);
        }
    return moves;
}


NumericalConsoleUI::NumericalConsoleUI() : bgf::ConsoleUI<int>(3) {}

void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& m) {
    std::cout << "\n   ";
    for (std::size_t c = 0; c < m[0].size(); ++c) std::cout << std::setw(cell_width) << c + 1 << ' ';
    std::cout << '\n';
    for (std::size_t r = 0; r < m.size(); ++r) {
        std::cout << std::setw(2) << r + 1 << ' ';
        for (std::size_t c = 0; c < m[r].size(); ++c) {
            std::cout << std::setw(cell_width) << (m[r][c] == 0 ? std::string(" ") : std::to_string(m[r][c]));
            if (c + 1 < m[r].size()) std::cout << '|';
        }
        std::cout << '\n';
        if (r + 1 < m.size()) {
            std::cout << "   ";
            for (std::size_t c = 0; c < m[r].size(); ++c)
                std::cout << std::string(cell_width, '-') << (c + 1 < m[r].size() ? "+" : "");
            std::cout << '\n';
        }
    }
   
    const auto used = used_numbers(m);
    std::cout << "\nLeft  P1 (odd):";
    for (int n = 1; n <= 9; n += 2) if (!used[n]) std::cout << ' ' << n;
    std::cout << "   P2 (even):";
    for (int n = 2; n <= 8; n += 2) if (!used[n]) std::cout << ' ' << n;
    std::cout << "\n\n";
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;
    for (int i = 0; i < 2; ++i) {
        const int side = i + 1;
        const std::string label = std::string("Player ") + std::to_string(side) + (side == 1 ? " [odd]" : " [even]");
        const std::string name = prompt_player_name(label);
        switch (prompt_player_type(label)) {
            case bgf::PlayerType::HUMAN:
                players[i] = std::make_shared<bgf::Player<int>>(name, side, bgf::PlayerType::HUMAN);
                break;
            case bgf::PlayerType::RANDOM:
                players[i] = std::make_shared<bgf::RandomPlayer<int>>(name, side);
                break;
            case bgf::PlayerType::AI:
                players[i] = std::make_shared<NumericalMinimaxPlayer>(name, side);
                break;
        }
    }
    return players;
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    const bgf::Board<int>* b = player.get_board_ptr();
    const auto legal = b ? b->get_valid_moves(player.get_symbol()) : std::vector<bgf::Move<int>>{};
    if (b && legal.empty()) return std::nullopt;

    while (true) {
        std::cout << player.get_name() << " - enter row column number: ";
        std::string line;
        if (!std::getline(std::cin, line)) return std::nullopt;
        std::istringstream in(line);
        int r, c, n;
        if (!(in >> r >> c >> n)) {
            display_message("Please enter 3 numbers, e.g. \"2 2 5\".");
            continue;
        }
        for (const auto& m : legal)
            if (m.get_x() == r - 1 && m.get_y() == c - 1 && m.get_symbol() == n) return m;
        display_message(std::string("Illegal: pick an empty cell and one of your unused ") +
                        (player.get_symbol() == 1 ? "ODD" : "EVEN") + " numbers.");
    }
}


NumericalMinimaxPlayer::NumericalMinimaxPlayer(std::string name, int side)
    : bgf::Player<int>(std::move(name), side, bgf::PlayerType::AI) {}

int NumericalMinimaxPlayer::minimax(bgf::Board<int>& sim_board, int depth, bool is_maximizing) {
    constexpr int WIN_SCORE = 100000;
    if (sim_board.is_win(*this)) return WIN_SCORE + depth;
    if (sim_board.is_lose(*this)) return -WIN_SCORE - depth;
    if (sim_board.is_draw(*this)) return 0;
    if (depth == 0) return evaluate(sim_board.get_board_matrix(), symbol);

    const int turn = is_maximizing ? symbol : opponent_side();
    const auto moves = sim_board.get_valid_moves(turn);
    if (moves.empty()) return 0;
    int best = is_maximizing ? INT_MIN : INT_MAX;
    for (const auto& m : moves) {
        sim_board.update_board(m);                                  
        int score = minimax(sim_board, depth - 1, !is_maximizing);  
        sim_board.undo_move(m);                                     
        best = is_maximizing ? std::max(best, score) : std::min(best, score);
    }
    return best;
}

std::optional<bgf::Move<int>> NumericalMinimaxPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;
    auto sim = boardPtr->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<int>> best_moves;
    int best_score = INT_MIN;
    for (const auto& m : sim->get_valid_moves(symbol)) {
        sim->update_board(m);
        int score = minimax(*sim, SEARCH_DEPTH - 1, false);
        sim->undo_move(m);
        if (score > best_score) { best_score = score; best_moves.clear(); }
        if (score == best_score) best_moves.push_back(m);
    }
    if (best_moves.empty()) return std::nullopt;
    std::uniform_int_distribution<std::size_t> pick(0, best_moves.size() - 1);
    return best_moves[pick(rng)];
}