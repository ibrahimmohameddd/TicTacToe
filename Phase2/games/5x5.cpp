#include "5x5.h"
#include <algorithm>
using namespace std;

// ==================== GameBoard ====================

Board5x5::Board5x5(): bgf::Board<char>(5, 5, BLANK) {}

bool Board5x5::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if(!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

int Board5x5::count3_inRow(char s) const {
    int count = 0;
    for(int i = 0; i < 5; i++) {
        for(int j = 0; j <= 2; j++) {
            if(board[i][j] == s && board[i][j+1] == s && board[i][j+2] == s) count++;
            if(board[j][i] == s && board[j+1][i] == s && board[j+2][i] == s) count++;
        }
    }
    for(int i = 0; i <= 2; i++) {
        for(int j = 0; j <= 2; j++) {
            if(board[i][j] == s && board[i+1][j+1] == s && board[i+2][j+2] == s) count++;
            if(board[i+2][j] == s && board[i+1][j+1] == s && board[i][j+2] == s) count++;
        }
    }
    return count;
}

bool Board5x5::is_win(const bgf::Player<char>& player) const {
    if(n_moves < 24) return false;

    char s = player.get_symbol();
    char opp = s == 'X' ? 'O' : 'X';

    return count3_inRow(s) > count3_inRow(opp);
}

bool Board5x5::is_draw(const bgf::Player<char>& player) const {
    if(n_moves < 24) return false;

    char s = player.get_symbol();
    char opp = s == 'X' ? 'O' : 'X';

    return count3_inRow(s) == count3_inRow(opp);
}

bool Board5x5::is_lose(const bgf::Player<char>& player) const {
    if(n_moves < 24) return false;

    char s = player.get_symbol();
    char opp = s == 'X' ? 'O' : 'X';

    return count3_inRow(s) < count3_inRow(opp);
}

unique_ptr<bgf::Board<char>> Board5x5::clone() const {
    return make_unique<Board5x5>(*this);
}

vector<bgf::Move<char>> Board5x5::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(rows * columns - n_moves);

    for(int i = 0; i < rows; ++i) {
        for(int j = 0; j < columns; ++j) {
            if(board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== AI5x5 ====================

AI5x5::AI5x5(const string& name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int AI5x5::minimax(Board5x5& board, int depth, int alpha, int beta, bool is_maximizing, char ai_sym, char opp_sym) const {
    if (depth == 0 || board.get_n_moves() >= 24) {
        int diff = board.count3_inRow(ai_sym) - board.count3_inRow(opp_sym);
        if (board.get_n_moves() >= 24) {
            if (diff > 0) return 1000 + diff;
            if (diff < 0) return -1000 + diff;
        }
        return diff;
    }

    if (is_maximizing) {
        int best = -10000;
        for (const auto& move : board.get_valid_moves(ai_sym)) {
            auto next = board.clone();
            auto* b5 = static_cast<Board5x5*>(next.get());
            b5->update_board(move);
            best = max(best, minimax(*b5, depth - 1, alpha, beta, false, ai_sym, opp_sym));
            alpha = max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = 10000;
        for (const auto& move : board.get_valid_moves(opp_sym)) {
            auto next = board.clone();
            auto* b5 = static_cast<Board5x5*>(next.get());
            b5->update_board(move);
            best = min(best, minimax(*b5, depth - 1, alpha, beta, true, ai_sym, opp_sym));
            beta = min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

optional<bgf::Move<char>> AI5x5::choose_move() {
    if (!boardPtr) return nullopt;

    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    auto valid_moves = boardPtr->get_valid_moves(ai_sym);
    if (valid_moves.empty()) return nullopt;

    int best_score = -10000;
    bgf::Move<char> best_move = valid_moves[0];

    for (const auto& move : valid_moves) {
        auto sim = boardPtr->clone();
        auto* b5 = static_cast<Board5x5*>(sim.get());
        b5->update_board(move);
        int score = minimax(*b5, 3, -10000, 10000, false, ai_sym, opp_sym);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== GameConsoleUI ====================

UI5x5::UI5x5() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> UI5x5::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch(type) {
            case bgf::PlayerType::RANDOM:
                return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return make_shared<AI5x5>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<bgf::Move<char>> UI5x5::get_human_move(const bgf::Player<char>& player) {
    const auto* b = player.get_board_ptr();
    int max_r = b ? b->get_rows() : 5;
    int max_c = b ? b->get_columns() : 5;

    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() 
         << "), enter x (0-" << max_r - 1 << ") and y (0-" << max_c - 1 << "): ";

    while(!(cin >> x >> y) || x < 0 || y < 0 || x >= max_r || y >= max_c) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter valid x and y: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}