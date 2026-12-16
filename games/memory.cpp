#include "memory.h"
#include <algorithm>
using namespace std;

// ==================== MemoryBoard ====================

MemoryBoard::MemoryBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[2][0] == s && board[1][1] == s && board[0][2] == s);
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return make_unique<MemoryBoard>(*this);
}

vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(rows * columns - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

vector<vector<char>> MemoryBoard::get_display_matrix() const {
    vector<vector<char>> display = board;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (display[i][j] != BLANK) {
                display[i][j] = '?';
            }
        }
    }
    return display;
}

// ==================== MemoryAIPlayer ====================

MemoryAIPlayer::MemoryAIPlayer(const string& name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int MemoryAIPlayer::minimax(bgf::Board<char>& board, int depth, bool is_maximizing, char ai_sym, char opp_sym) const {
    bgf::Player<char> ai_dummy("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_dummy("Opp", opp_sym, bgf::PlayerType::HUMAN);

    if (board.is_win(ai_dummy))  return 10 - depth;
    if (board.is_win(opp_dummy)) return depth - 10;
    if (board.is_draw(ai_dummy)) return 0;

    if (is_maximizing) {
        int best_score = -1000;
        for (const auto& move : board.get_valid_moves(ai_sym)) {
            auto next_board = board.clone();
            next_board->update_board(move);
            int score = minimax(*next_board, depth + 1, false, ai_sym, opp_sym);
            best_score = max(best_score, score);
        }
        return best_score;
    } else {
        int best_score = 1000;
        for (const auto& move : board.get_valid_moves(opp_sym)) {
            auto next_board = board.clone();
            next_board->update_board(move);
            int score = minimax(*next_board, depth + 1, true, ai_sym, opp_sym);
            best_score = min(best_score, score);
        }
        return best_score;
    }
}

optional<bgf::Move<char>> MemoryAIPlayer::choose_move() {
    if (!boardPtr) return nullopt;

    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    auto valid_moves = boardPtr->get_valid_moves(ai_sym);
    if (valid_moves.empty()) return nullopt;

    int best_score = -1000;
    bgf::Move<char> best_move = valid_moves[0];

    for (const auto& move : valid_moves) {
        auto sim_board = boardPtr->clone();
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, ai_sym, opp_sym);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== MemoryUI ====================

MemoryUI::MemoryUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> MemoryUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return make_shared<MemoryAIPlayer>(name, symbol);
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

optional<bgf::Move<char>> MemoryUI::get_human_move(const bgf::Player<char>& player) {
    const auto* b = player.get_board_ptr();
    int max_r = b ? b->get_rows() : 3;
    int max_c = b ? b->get_columns() : 3;

    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
         << "), enter row (0-" << max_r - 1 << ") and column (0-" << max_c - 1 << "): ";

    while (!(cin >> x >> y) || x < 0 || y < 0 || x >= max_r || y >= max_c) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter valid row and column: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}