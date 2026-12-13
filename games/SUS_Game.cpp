#include "SUS_Game.h"
#include <algorithm>
#include <cstdlib>
using namespace std;

// all 8 lines of the 3x3 board, each cell written as row * 3 + column
static constexpr int LINES[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8},   // rows
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8},   // columns
    {0, 4, 8}, {2, 4, 6}               // diagonals
};

static bool is_sus(const vector<vector<char>>& g, const int (&line)[3]) {
    return g[line[0] / 3][line[0] % 3] == 'S' &&
           g[line[1] / 3][line[1] % 3] == 'U' &&
           g[line[2] / 3][line[2] % 3] == 'S';
}

// ==================== SUSBoard ====================

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}

int SUSBoard::count_sus_through(int x, int y) const {
    int cell = x * 3 + y;
    int count = 0;
    for (const auto& line : LINES) {
        bool contains = line[0] == cell || line[1] == cell || line[2] == cell;
        if (contains && is_sus(board, line)) ++count;
    }
    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || (sym != 'S' && sym != 'U'))
        return false;

    board[x][y] = sym;
    ++n_moves;

    // the points go to the player who completed the line
    (sym == 'S' ? s_score : u_score) += count_sus_through(x, y);
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    // remove the points first, while the letter is still on the board
    (board[x][y] == 'S' ? s_score : u_score) -= count_sus_through(x, y);
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int SUSBoard::get_score(char symbol) const {
    return symbol == 'S' ? s_score : u_score;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    char opp = (s == 'S') ? 'U' : 'S';
    return n_moves == 9 && get_score(s) > get_score(opp);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    char opp = (s == 'S') ? 'U' : 'S';
    return n_moves == 9 && get_score(s) < get_score(opp);
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && s_score == u_score;
}

unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return make_unique<SUSBoard>(*this);
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

// ==================== SUSAIPlayer ====================

SUSAIPlayer::SUSAIPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {}

// returns the final score difference from the AI's point of view
int SUSAIPlayer::minimax(SUSBoard& b, char turn, int alpha, int beta) const {
    char opp = (symbol == 'S') ? 'U' : 'S';
    if (b.get_n_moves() == 9) return b.get_score(symbol) - b.get_score(opp);

    bool is_max = (turn == symbol);
    char next = (turn == 'S') ? 'U' : 'S';
    int best = is_max ? -100 : 100;

    for (const auto& m : b.get_valid_moves(turn)) {
        b.update_board(m);
        int score = minimax(b, next, alpha, beta);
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

optional<bgf::Move<char>> SUSAIPlayer::choose_move() {
    const SUSBoard* real = static_cast<const SUSBoard*>(get_board_ptr());
    if (!real) return nullopt;

    SUSBoard copy = *real;   // search on a copy
    char opp = (symbol == 'S') ? 'U' : 'S';
    int best_score = -100;
    optional<bgf::Move<char>> best_move;

    for (const auto& m : copy.get_valid_moves(symbol)) {
        copy.update_board(m);
        int score = minimax(copy, opp, best_score, 100);
        copy.undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

// ==================== SUSUI ====================

SUSUI::SUSUI() : bgf::ConsoleUI<char>(3) {}

void SUSUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);

    // the board alone doesn't say who completed a line, so this is the total of both players
    int total = 0;
    for (const auto& line : LINES)
        if (is_sus(matrix, line)) ++total;
    cout << "S-U-S lines on the board: " << total << "\n";
}

array<shared_ptr<bgf::Player<char>>, 2> SUSUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return make_shared<SUSAIPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return { create_player("Player 1 (S)", 'S'), create_player("Player 2 (U)", 'U') };
}

optional<bgf::Move<char>> SUSUI::get_human_move(const bgf::Player<char>& player) {
    const SUSBoard* b = static_cast<const SUSBoard*>(player.get_board_ptr());
    if (b) cout << "Score  S: " << b->get_score('S') << "  U: " << b->get_score('U') << "\n";

    cout << player.get_name() << " (" << player.get_symbol()
         << "), enter row and column (0-2): ";

    int x, y;
    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
