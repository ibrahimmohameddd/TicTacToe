#include "Diamond_TicTacToe.h"
#include <cstdlib>
using namespace std;
using namespace bgf;

// 4 directions: right, down, down-right, down-left
static const int DIR_R[4] = { 0, 1, 1, 1 };
static const int DIR_C[4] = { 1, 0, 1, -1 };

// =====================================================
//                     DiamondBoard
// =====================================================

DiamondBoard::DiamondBoard() : bgf::Board<char>(7, 7, ' ') {
    // open only the cells inside the diamond
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            if (abs(i - 3) + abs(j - 3) <= 3) {
                board[i][j] = '.';
            }
        }
    }
}

bool DiamondBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != '.') return false;   // outside the diamond or already used

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool DiamondBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;

    board[x][y] = '.';
    n_moves--;
    return true;
}

bool DiamondBoard::has_line(char s, int r, int c, int d, int len) const {
    for (int k = 0; k < len; k++) {
        int rr = r + DIR_R[d] * k;
        int cc = c + DIR_C[d] * k;
        if (!in_bounds(rr, cc)) return false;
        if (board[rr][cc] != s) return false;
    }
    return true;
}

bool DiamondBoard::is_winner(char s) const {
    // look for every line of 3
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            for (int d3 = 0; d3 < 4; d3++) {

                if (!has_line(s, r, c, d3, 3)) continue;

                // for this line of 3, look for a line of 4
                for (int r2 = 0; r2 < 7; r2++) {
                    for (int c2 = 0; c2 < 7; c2++) {
                        for (int d4 = 0; d4 < 4; d4++) {

                            if (d4 == d3) continue;                 // must be different directions
                            if (!has_line(s, r2, c2, d4, 4)) continue;

                            // count common cells
                            int shared = 0;
                            for (int i = 0; i < 3; i++) {
                                int r3 = r + DIR_R[d3] * i;
                                int c3 = c + DIR_C[d3] * i;
                                for (int j = 0; j < 4; j++) {
                                    int r4 = r2 + DIR_R[d4] * j;
                                    int c4 = c2 + DIR_C[d4] * j;
                                    if (r3 == r4 && c3 == c4) shared++;
                                }
                            }

                            if (shared <= 1) return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

bool DiamondBoard::is_win(const Player<char>& player) const {
    return is_winner(player.get_symbol());
}

bool DiamondBoard::is_draw(const Player<char>& player) const {
    // 25 playable cells
    return n_moves == 25 && !is_winner(player.get_symbol());
}

vector<Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int i = 0; i < 7; i++) {
        for (int j = 0; j < 7; j++) {
            if (board[i][j] == '.') {
                moves.push_back(Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// =====================================================
//                   DiamondAIPlayer
// =====================================================

DiamondAIPlayer::DiamondAIPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {
}

optional<Move<char>> DiamondAIPlayer::choose_move() {
    const DiamondBoard* real = static_cast<const DiamondBoard*>(get_board_ptr());
    if (real == nullptr) return nullopt;

    DiamondBoard copy = *real;   // work on a copy

    char me = get_symbol();
    char other = (me == 'X') ? 'O' : 'X';

    vector<Move<char>> moves = copy.get_valid_moves(me);
    if (moves.empty()) return nullopt;

    // 1) can I win now?
    for (int i = 0; i < (int)moves.size(); i++) {
        copy.update_board(moves[i]);
        bool win = copy.is_winner(me);
        copy.undo_move(moves[i]);
        if (win) return moves[i];
    }

    // 2) can the opponent win next move? then block that cell
    for (int i = 0; i < (int)moves.size(); i++) {
        Move<char> his(moves[i].get_x(), moves[i].get_y(), other);
        copy.update_board(his);
        bool win = copy.is_winner(other);
        copy.undo_move(his);
        if (win) return moves[i];
    }

    // 3) random
    static mt19937 rng(random_device{}());
    return moves[rng() % moves.size()];
}

// =====================================================
//                      DiamondUI
// =====================================================

DiamondUI::DiamondUI() : bgf::ConsoleUI<char>(2) {
}


void DiamondUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    int rows = (int)matrix.size();
    int cols = (int)matrix[0].size();

    // line of numbers above the table
    cout << "\n    ";
    for (int j = 0; j < cols; j++) {
        cout << string(cell_width - 1, ' ') << j << "  ";
    }

    // separator line
    string line = "   " + string((cell_width + 2) * cols + 1, '-');
    cout << "\n" << line << "\n";

    // rows
    for (int i = 0; i < rows; i++) {
        cout << setw(2) << i << " |";
        for (int j = 0; j < cols; j++) {
            cout << setw(cell_width) << matrix[i][j] << " |";
        }
        cout << "\n" << line << "\n";
    }
    cout << endl;
}



array<shared_ptr<Player<char>>, 2> DiamondUI::setup_players() {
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
            players[i] = make_shared<DiamondAIPlayer>(name, symbols[i]);
        }
    }
    return players;
}

optional<Move<char>> DiamondUI::get_human_move(const Player<char>& player) {
    int x, y;
    cout << player.get_name() << " (" << player.get_symbol()
         << ") enter row and column (0-6, choose a '.' cell): ";

    if (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return Move<char>(x, y, player.get_symbol());
}
