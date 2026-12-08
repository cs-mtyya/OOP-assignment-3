#include "Infinity_Game.h"

#include <cctype>
#include <climits>

namespace {
using Matrix = std::vector<std::vector<char>>;

char other(char s) { return s == 'X' ? 'O' : 'X'; }

const int DIRS[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};  


int evaluate(const Matrix& m, char me, char them) {
    const int n = static_cast<int>(m.size());
    int score = 0;
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            for (const auto& d : DIRS) {
                const int er = r + 2 * d[0], ec = c + 2 * d[1];
                if (er < 0 || ec < 0 || er >= n || ec >= n) continue;
                int mine = 0, theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char ch = m[r + k * d[0]][c + k * d[1]];
                    if (ch == me) ++mine;
                    else if (ch == them) ++theirs;
                }
                if (theirs == 0 && mine > 0) score += 1 << (2 * mine);
                if (mine == 0 && theirs > 0) score -= 1 << (2 * theirs);
            }
    return score;
}
}  


InfinityBoard::InfinityBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    const int x = move.get_x(), y = move.get_y();
    const char s = move.get_symbol();
    if (winner != BLANK) return false;                             
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (s != (n_moves % 2 == 0 ? 'X' : 'O')) return false;         

    Undo u{x, y, s, false, 0, 0, BLANK, winner};
    board[x][y] = s;
    order.emplace_back(x, y);
    ++n_moves;

    if (has_three(s)) {
        winner = s;  
    } else if (n_moves >= VANISH_FROM_MOVE) {
        const auto [rx, ry] = order.front();  
        order.pop_front();
        u.removed = true;
        u.rx = rx;
        u.ry = ry;
        u.rsymbol = board[rx][ry];
        board[rx][ry] = BLANK;
    }
    history.push_back(u);
    return true;
}


bool InfinityBoard::undo_move(const bgf::Move<char>& move) {
    if (history.empty()) return false;
    const Undo u = history.back();
    if (u.x != move.get_x() || u.y != move.get_y() || u.symbol != move.get_symbol()) return false;

    if (u.removed) {
        board[u.rx][u.ry] = u.rsymbol;
        order.emplace_front(u.rx, u.ry);
    }
    board[u.x][u.y] = BLANK;
    order.pop_back();
    winner = u.prev_winner;
    --n_moves;
    history.pop_back();
    return true;
}

bool InfinityBoard::has_three(char s) const {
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

bool InfinityBoard::is_win(const bgf::Player<char>& p) const { return winner == p.get_symbol(); }
bool InfinityBoard::is_lose(const bgf::Player<char>& p) const {
    return winner != BLANK && winner != p.get_symbol();
}
bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return winner == BLANK && n_moves >= MAX_MOVES;  
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const { return std::make_unique<InfinityBoard>(*this); }

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (winner != BLANK) return moves;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == BLANK) moves.emplace_back(r, c, symbol);
    return moves;
}


std::vector<std::vector<char>> InfinityBoard::get_display_matrix() const {
    auto m = board;
    if (winner == BLANK && static_cast<int>(order.size()) == VANISH_FROM_MOVE - 1) {
        const auto [x, y] = order.front();
        m[x][y] = static_cast<char>(std::tolower(static_cast<unsigned char>(m[x][y])));
    }
    return m;
}


InfinityConsoleUI::InfinityConsoleUI() : bgf::ConsoleUI<char>(3) {}

void InfinityConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& m) {
    bgf::ConsoleUI<char>::display_board_matrix(m);
    for (const auto& row : m)
        for (char ch : row)
            if (std::islower(static_cast<unsigned char>(ch))) {
                std::cout << "(lowercase = oldest mark, it vanishes after the next move)\n\n";
                return;
            }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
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
                players[i] = std::make_shared<InfinityMinimaxPlayer>(name, symbols[i]);
                break;
        }
    }
    return players;
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const bgf::Board<char>* b = player.get_board_ptr();
    const auto legal = b ? b->get_valid_moves(player.get_symbol()) : std::vector<bgf::Move<char>>{};
    if (b && legal.empty()) return std::nullopt;

    while (true) {
        std::cout << player.get_name() << " [" << player.get_symbol() << "] - enter row and column (1-3): ";
        std::string line;
        if (!std::getline(std::cin, line)) return std::nullopt;
        std::istringstream in(line);
        int r, c;
        if (!(in >> r >> c)) {
            display_message("Please enter two numbers, e.g. \"2 3\".");
            continue;
        }
        for (const auto& m : legal)
            if (m.get_x() == r - 1 && m.get_y() == c - 1) return m;
        display_message("Pick an empty cell inside the board.");
    }
}


InfinityMinimaxPlayer::InfinityMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char InfinityMinimaxPlayer::opponent_symbol() const { return other(symbol); }


int InfinityMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) {
    constexpr int WIN_SCORE = 100000;
    if (sim_board.is_win(*this)) return WIN_SCORE + depth;
    if (sim_board.is_lose(*this)) return -WIN_SCORE - depth;
    if (sim_board.is_draw(*this)) return 0;
    if (depth == 0) return evaluate(sim_board.get_board_matrix(), symbol, opponent_symbol());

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

std::optional<bgf::Move<char>> InfinityMinimaxPlayer::choose_move() {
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
