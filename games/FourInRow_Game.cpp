#include "FourInRow_Game.h"
#include <algorithm>
#include <cstdlib>
using namespace std;

// right, down, down-right, down-left
static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
// try the middle columns first (better moves, faster pruning)
static constexpr int ORDER[7] = { 3, 2, 4, 1, 5, 0, 6 };

// ==================== FourInRowBoard ====================

FourInRowBoard::FourInRowBoard() : bgf::Board<char>(6, 7, BLANK) {}

int FourInRowBoard::lowest_row(int column) const {
    if (column < 0 || column >= columns) return -1;
    for (int r = rows - 1; r >= 0; --r)
        if (board[r][column] == BLANK) return r;
    return -1;
}

bool FourInRowBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();

    // only the lowest empty cell of a column is allowed
    if (!in_bounds(x, y) || x != lowest_row(y)) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FourInRowBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FourInRowBoard::has_four(char s) const {
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            for (const auto& [dr, dc] : DIRS) {
                if (!in_bounds(r + 3 * dr, c + 3 * dc)) continue;
                int k = 0;
                while (k < 4 && board[r + k * dr][c + k * dc] == s) ++k;
                if (k == 4) return true;
            }
    return false;
}

bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

unique_ptr<bgf::Board<char>> FourInRowBoard::clone() const {
    return make_unique<FourInRowBoard>(*this);
}

vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int c : ORDER) {
        int r = lowest_row(c);
        if (r != -1) moves.emplace_back(r, c, symbol);
    }
    return moves;
}

// ==================== FourInRowAIPlayer ====================

FourInRowAIPlayer::FourInRowAIPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {}

// score every group of 4 cells that only one player is using
int FourInRowAIPlayer::evaluate(const FourInRowBoard& b) const {
    static constexpr int weights[5] = { 0, 1, 10, 50, 0 };
    const auto& g = b.get_board_matrix();
    char opp = (symbol == 'X') ? 'O' : 'X';
    int total = 0;

    for (int r = 0; r < 6; ++r)
        for (int c = 0; c < 7; ++c)
            for (const auto& [dr, dc] : DIRS) {
                if (!b.in_bounds(r + 3 * dr, c + 3 * dc)) continue;
                int mine = 0, his = 0;
                for (int k = 0; k < 4; ++k) {
                    char cell = g[r + k * dr][c + k * dc];
                    if (cell == symbol) ++mine;
                    else if (cell == opp) ++his;
                }
                if (his == 0) total += weights[mine];
                else if (mine == 0) total -= weights[his];
            }
    return total;
}

int FourInRowAIPlayer::minimax(FourInRowBoard& b, int depth, bool is_max, int alpha, int beta) const {
    char opp = (symbol == 'X') ? 'O' : 'X';

    // did the previous move end the game? (+depth prefers faster wins and slower losses)
    if (b.has_four(is_max ? opp : symbol))
        return is_max ? -100000 - depth : 100000 + depth;
    if (b.get_n_moves() == 42) return 0;
    if (depth == 0) return evaluate(b);

    int best = is_max ? numeric_limits<int>::min() : numeric_limits<int>::max();

    for (const auto& m : b.get_valid_moves(is_max ? symbol : opp)) {
        b.update_board(m);
        int score = minimax(b, depth - 1, !is_max, alpha, beta);
        b.undo_move(m);

        if (is_max) {
            best = max(best, score);
            alpha = max(alpha, best);
        } else {
            best = min(best, score);
            beta = min(beta, best);
        }
        if (beta <= alpha) break;
    }
    return best;
}

optional<bgf::Move<char>> FourInRowAIPlayer::choose_move() {
    const FourInRowBoard* real = static_cast<const FourInRowBoard*>(get_board_ptr());
    if (!real) return nullopt;

    FourInRowBoard copy = *real;   // search on a copy
    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move;

    for (const auto& m : copy.get_valid_moves(symbol)) {
        copy.update_board(m);
        int score = minimax(copy, 6, false, best_score, numeric_limits<int>::max());
        copy.undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

// ==================== FourInRowUI ====================

FourInRowUI::FourInRowUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> FourInRowUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return make_shared<FourInRowAIPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

optional<bgf::Move<char>> FourInRowUI::get_human_move(const bgf::Player<char>& player) {
    const FourInRowBoard* b = static_cast<const FourInRowBoard*>(player.get_board_ptr());
    if (!b) return nullopt;

    cout << player.get_name() << " (" << player.get_symbol() << "), enter a column (0-6): ";

    int column;
    while (!(cin >> column) || b->lowest_row(column) == -1) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid or full column. Enter a column (0-6): ";
    }
    return bgf::Move<char>(b->lowest_row(column), column, player.get_symbol());
}
