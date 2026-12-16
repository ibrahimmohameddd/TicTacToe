#include "Misere_TicTacToe.h"
using namespace std;
using namespace bgf;

// =====================================================
//                     MisereBoard
// =====================================================

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, ' ') {
}

bool MisereBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != ' ') return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool MisereBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;

    board[x][y] = ' ';
    n_moves--;
    return true;
}

bool MisereBoard::has_three(char s) const {
    for (int i = 0; i < 3; i++) {
        // row i
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        // column i
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }
    // two diagonals
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;

    return false;
}

// in Misere nobody "wins" by making a line
bool MisereBoard::is_win(const Player<char>& player) const {
    return false;
}

// making 3 in a row = you lose
bool MisereBoard::is_lose(const Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool MisereBoard::is_draw(const Player<char>& player) const {
    return n_moves == 9 && !has_three(player.get_symbol());
}

vector<Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// =====================================================
//                   MisereAIPlayer
// =====================================================

MisereAIPlayer::MisereAIPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {
}

// returns  1 -> good for me
//          0 -> draw
//         -1 -> bad for me
int MisereAIPlayer::minimax(MisereBoard& b, char turn, char me, char other) {
    if (b.has_three(me)) return -1;     // I made 3, I lost
    if (b.has_three(other)) return 1;   // the other one made 3, I won
    if (b.get_n_moves() == 9) return 0; // draw

    int best;
    if (turn == me) best = -2;
    else best = 2;

    vector<Move<char>> moves = b.get_valid_moves(turn);
    for (int i = 0; i < (int)moves.size(); i++) {
        b.update_board(moves[i]);

        char next = (turn == me) ? other : me;
        int score = minimax(b, next, me, other);

        b.undo_move(moves[i]);

        if (turn == me) {
            if (score > best) best = score;
        }
        else {
            if (score < best) best = score;
        }
    }
    return best;
}

optional<Move<char>> MisereAIPlayer::choose_move() {
    const MisereBoard* real = static_cast<const MisereBoard*>(get_board_ptr());
    if (real == nullptr) return nullopt;

    MisereBoard copy = *real;   // play on a copy so the real board is not touched

    char me = get_symbol();
    char other = (me == 'X') ? 'O' : 'X';

    vector<Move<char>> moves = copy.get_valid_moves(me);
    if (moves.empty()) return nullopt;

    int bestScore = -2;
    Move<char> bestMove = moves[0];

    for (int i = 0; i < (int)moves.size(); i++) {
        copy.update_board(moves[i]);
        int score = minimax(copy, other, me, other);
        copy.undo_move(moves[i]);

        if (score > bestScore) {
            bestScore = score;
            bestMove = moves[i];
        }
    }
    return bestMove;
}

// =====================================================
//                      MisereUI
// =====================================================

MisereUI::MisereUI() : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<Player<char>>, 2> MisereUI::setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; i++) {
        string label = "Player " + to_string(i + 1) + " (" + symbols[i] + ")";

        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        if (type == PlayerType::HUMAN) {
            players[i] = make_shared<Player<char>>(name, symbols[i], type);
        }
        else if (type == PlayerType::RANDOM) {
            players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<MisereAIPlayer>(name, symbols[i]);
        }
    }
    return players;
}

optional<Move<char>> MisereUI::get_human_move(const Player<char>& player) {
    int x, y;
    cout << player.get_name() << " (" << player.get_symbol()
         << ") enter row and column (0-2): ";

    if (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return Move<char>(x, y, player.get_symbol());
}
