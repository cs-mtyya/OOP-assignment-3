#include "XO4x4_Game.h"

#include <climits>
#include <cstdlib>

namespace {
using Matrix = std::vector<std::vector<char>>;

char other(char s) { return s == 'X' ? 'O' : 'X'; }


const int DIRS[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
// The four slide directions: up, down, left, right.
const int STEPS[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

bool inside(int n, int r, int c) { return r >= 0 && c >= 0 && r < n && c < n; }


int evaluate(const Matrix& m, char me, char them) {
    const int n = static_cast<int>(m.size());
    int score = 0;
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            for (const auto& d : DIRS) {
                if (!inside(n, r + 2 * d[0], c + 2 * d[1])) continue;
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
}  // namespace

XO4x4Board::XO4x4Board() : bgf::Board<char>(XO4_SIZE, XO4_SIZE, BLANK) {
    board[0] = {'O', 'X', 'O', 'X'};
    board[3] = {'X', 'O', 'X', 'O'};
}

bool XO4x4Board::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;  
    const int tx = move.get_x(), ty = move.get_y();
    const int fx = *move.get_from_x(), fy = *move.get_from_y();
    if (!in_bounds(tx, ty) || !in_bounds(fx, fy)) return false;
    if (board[fx][fy] != move.get_symbol()) return false;  
    if (board[tx][ty] != BLANK) return false;              
    if (std::abs(fx - tx) + std::abs(fy - ty) != 1) return false;  
    board[tx][ty] = move.get_symbol();
    board[fx][fy] = BLANK;
    ++n_moves;
    return true;
}

bool XO4x4Board::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    const int tx = move.get_x(), ty = move.get_y();
    const int fx = *move.get_from_x(), fy = *move.get_from_y();
    if (!in_bounds(tx, ty) || !in_bounds(fx, fy)) return false;
    if (board[tx][ty] != move.get_symbol() || board[fx][fy] != BLANK) return false;
    board[fx][fy] = move.get_symbol();
    board[tx][ty] = BLANK;
    --n_moves;
    return true;
}

bool XO4x4Board::has_three(char s) const {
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

bool XO4x4Board::is_win(const bgf::Player<char>& p) const { return has_three(p.get_symbol()); }
bool XO4x4Board::is_lose(const bgf::Player<char>& p) const { return has_three(other(p.get_symbol())); }


bool XO4x4Board::is_draw(const bgf::Player<char>& p) const {
    if (is_win(p) || is_lose(p)) return false;
    return n_moves >= MAX_MOVES || get_valid_moves('X').empty() || get_valid_moves('O').empty();
}

std::unique_ptr<bgf::Board<char>> XO4x4Board::clone() const {
    return std::make_unique<XO4x4Board>(*this);
}


std::vector<bgf::Move<char>> XO4x4Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;
            for (const auto& s : STEPS) {
                int nr = r + s[0], nc = c + s[1];
                if (in_bounds(nr, nc) && board[nr][nc] == BLANK)
                    moves.emplace_back(nr, nc, symbol, r, c);  // target, symbol, origin
            }
        }
    return moves;
}


XO4x4ConsoleUI::XO4x4ConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO4x4ConsoleUI::setup_players() {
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
                players[i] = std::make_shared<XO4x4MinimaxPlayer>(name, symbols[i]);
                break;
        }
    }
    return players;
}

std::optional<bgf::Move<char>> XO4x4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const bgf::Board<char>* b = player.get_board_ptr();
    const auto legal = b ? b->get_valid_moves(player.get_symbol()) : std::vector<bgf::Move<char>>{};
    if (b && legal.empty()) return std::nullopt;

    while (true) {
        std::cout << player.get_name() << " [" << player.get_symbol()
                  << "] - slide a token: from_row from_col to_row to_col : ";
        std::string line;
        if (!std::getline(std::cin, line)) return std::nullopt;
        std::istringstream in(line);
        int fr, fc, tr, tc;
        if (!(in >> fr >> fc >> tr >> tc)) {
            display_message("Please enter 4 numbers, e.g. \"4 1 3 1\".");
            continue;
        }
        --fr; --fc; --tr; --tc;
        for (const auto& m : legal)
            if (m.get_x() == tr && m.get_y() == tc && *m.get_from_x() == fr && *m.get_from_y() == fc)
                return m;
        display_message("Illegal: move one of YOUR tokens one step up/down/left/right into an empty square.");
    }
}


XO4x4MinimaxPlayer::XO4x4MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char XO4x4MinimaxPlayer::opponent_symbol() const { return other(symbol); }

int XO4x4MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) {
    constexpr int WIN_SCORE = 100000;
    // Base cases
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

std::optional<bgf::Move<char>> XO4x4MinimaxPlayer::choose_move() {
    if (!boardPtr) return std::nullopt;
    auto sim = boardPtr->clone();  // search on a private copy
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