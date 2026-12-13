#include "Pyramid_Game.h"

#include <climits>

namespace {
char other(char s) { return s == 'X' ? 'O' : 'X'; }


const int CELLS[9][2] = {{0, 2}, {1, 1}, {1, 2}, {1, 3}, {2, 0}, {2, 1}, {2, 2}, {2, 3}, {2, 4}};


const int DIRS[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
}  // namespace


PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, BLANK) {
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (c < 2 - r || c > 2 + r) board[r][c] = OFF_BOARD;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    const int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;  
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    const int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}


bool PyramidBoard::has_three(char s) const {
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            for (const auto& d : DIRS) {
                if (!in_bounds(r + 2 * d[0], c + 2 * d[1])) continue;
                if (board[r][c] == s && board[r + d[0]][c + d[1]] == s &&
                    board[r + 2 * d[0]][c + 2 * d[1]] == s)
                    return true;
            }
    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& p) const { return has_three(p.get_symbol()); }
bool PyramidBoard::is_lose(const bgf::Player<char>& p) const { return has_three(other(p.get_symbol())); }
bool PyramidBoard::is_draw(const bgf::Player<char>& p) const {
    return n_moves == CELL_COUNT && !is_win(p) && !is_lose(p);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const { return std::make_unique<PyramidBoard>(*this); }

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (const auto& cell : CELLS)
        if (board[cell[0]][cell[1]] == BLANK) moves.emplace_back(cell[0], cell[1], symbol);
    return moves;
}


PyramidConsoleUI::PyramidConsoleUI() : bgf::ConsoleUI<char>(3) {}

// Draws the pyramid; empty cells show their number 1..9 so the human can pick one.
void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& m) {
    int id = 1;
    std::cout << '\n';
    for (int r = 0; r < 3; ++r) {
        const int lo = 2 - r, hi = 2 + r;
        const std::string indent(2 + 4 * lo, ' ');
        std::cout << indent;
        for (int c = lo; c <= hi; ++c) std::cout << "+---";
        std::cout << "+\n" << indent;
        for (int c = lo; c <= hi; ++c, ++id) {
            const char ch = m[r][c];
            std::cout << "| " << (ch == ' ' ? std::to_string(id) : std::string(1, ch)) << " ";
        }
        std::cout << "|\n";
    }
    std::cout << "  ";
    for (int c = 0; c < 5; ++c) std::cout << "+---";
    std::cout << "+\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    const char symbols[2] = {'X', 'O'};
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    for (int i = 0; i < 2; ++i) {
        const std::string label = "Player " + std::to_string(i + 1) + " [" + symbols[i] + "]";
        const std::string name = prompt_player_name(label);
        switch (prompt_player_type(label)) {
            case bgf::PlayerType::HUMAN:
                players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
                break;
            case bgf::PlayerType::RANDOM:
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
                break;
            case bgf::PlayerType::AI:
                players[i] = std::make_shared<PyramidMinimaxPlayer>(name, symbols[i]);
                break;
        }
    }
    return players;
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const bgf::Board<char>* b = player.get_board_ptr();
    const auto legal = b ? b->get_valid_moves(player.get_symbol()) : std::vector<bgf::Move<char>>{};
    if (b && legal.empty()) return std::nullopt;

    while (true) {
        std::cout << player.get_name() << " [" << player.get_symbol() << "] - choose a cell (1-9): ";
        std::string line;
        if (!std::getline(std::cin, line)) return std::nullopt;
        std::istringstream in(line);
        int n;
        if (!(in >> n) || n < 1 || n > 9) {
            display_message("Please enter a number from 1 to 9.");
            continue;
        }
        const int x = CELLS[n - 1][0], y = CELLS[n - 1][1];
        for (const auto& m : legal)
            if (m.get_x() == x && m.get_y() == y) return m;
        display_message("That cell is taken.");
    }
}


PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char PyramidMinimaxPlayer::opponent_symbol() const { return other(symbol); }

int PyramidMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) {
    constexpr int WIN_SCORE = 100;
    if (sim_board.is_win(*this)) return WIN_SCORE + depth;   
    if (sim_board.is_lose(*this)) return -WIN_SCORE - depth;  
    if (sim_board.is_draw(*this) || depth == 0) return 0;

    const char turn = is_maximizing ? symbol : opponent_symbol();
    int best = is_maximizing ? INT_MIN : INT_MAX;
    for (const auto& m : sim_board.get_valid_moves(turn)) {
        sim_board.update_board(m);                                  
        int score = minimax(sim_board, depth - 1, !is_maximizing);  
        sim_board.undo_move(m);                                     
        best = is_maximizing ? std::max(best, score) : std::min(best, score);
    }
    return best;
}

std::optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;
    auto sim = boardPtr->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> best_moves;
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