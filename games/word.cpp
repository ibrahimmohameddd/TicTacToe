#include <fstream>
#include <cstdlib>
#include <cctype>
#include "word.h"
using namespace std;

// ==================== GameBoard ====================

WordBoard::WordBoard(): bgf::Board<char>(3, 3, BLANK) {
    ifstream fin("words.txt");
    if (!fin.is_open()) fin.open("Games/words.txt");
    if (!fin.is_open()) fin.open("dic.txt");
    if (!fin.is_open()) fin.open("Games/dic.txt");
    string word;

    while(fin >> word) {
        dict.insert(word);
    }
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if(!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    sym = static_cast<char>(toupper(static_cast<unsigned char>(sym)));
    if(sym < 'A' || sym > 'Z') return false;
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool WordBoard::check_line(char a, char b, char c) const {
    if(a == BLANK || b == BLANK || c == BLANK) return false;
    string s = {a, b, c};
    return dict.count(s) > 0;
}

bool WordBoard::is_win(const bgf::Player<char>&) const {
    for (int i = 0; i < 3; i++) {
        if (check_line(board[i][0], board[i][1], board[i][2]) ||
            check_line(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }
    return check_line(board[0][0], board[1][1], board[2][2]) ||
           check_line(board[2][0], board[1][1], board[0][2]);
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return make_unique<WordBoard>(*this);
}

vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    (void)symbol;
    vector<bgf::Move<char>> moves;
    moves.reserve(rows * columns - n_moves);
    
    for(int i = 0; i < rows; ++i) {
        for(int j = 0; j < columns; ++j) {
            if(board[i][j] == BLANK) {
                char random_letter = 'A' + (rand()%26);
                moves.emplace_back(i, j, random_letter);
            }
        }
    }
    return moves;
}

// ==================== WordAIPlayer ====================

WordAIPlayer::WordAIPlayer(const string& name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

bool WordAIPlayer::can_win_next(bgf::Board<char>& board) const {
    auto empty_cells = board.get_valid_moves(get_symbol());
    for (const auto& cell : empty_cells) {
        for (char c = 'A'; c <= 'Z'; ++c) {
            auto sim = board.clone();
            bgf::Move<char> test_move(cell.get_x(), cell.get_y(), c);
            sim->update_board(test_move);
            if (sim->is_win(*this)) return true;
        }
    }
    return false;
}

optional<bgf::Move<char>> WordAIPlayer::choose_move() {
    if (!boardPtr) return nullopt;

    auto empty_cells = boardPtr->get_valid_moves(get_symbol());
    if (empty_cells.empty()) return nullopt;

    vector<bgf::Move<char>> safe_moves;

    for (const auto& cell : empty_cells) {
        for (char c = 'A'; c <= 'Z'; ++c) {
            auto sim = boardPtr->clone();
            bgf::Move<char> candidate(cell.get_x(), cell.get_y(), c);
            sim->update_board(candidate);

            // 1. Immediate winning word
            if (sim->is_win(*this)) {
                return candidate;
            }

            // 2. Keep moves that don't give the opponent an immediate win
            if (!can_win_next(*sim)) {
                safe_moves.push_back(candidate);
            }
        }
    }

    if (!safe_moves.empty()) {
        return safe_moves[rand() % safe_moves.size()];
    }

    return empty_cells[0];
}

// ==================== GameConsoleUI ====================

WordUI::WordUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> WordUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch(type) {
            case bgf::PlayerType::RANDOM:
                return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return make_shared<WordAIPlayer>(name, symbol);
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

optional<bgf::Move<char>> WordUI::get_human_move(const bgf::Player<char>& player) {
    const auto* b = player.get_board_ptr();
    int max_r = b ? b->get_rows() : 3;
    int max_c = b ? b->get_columns() : 3;

    int x, y;
    char letter;
   
    cout << "\n" << player.get_name() << " (" << player.get_symbol() 
         << "), enter x (0-" << max_r - 1 << ") and y (0-" << max_c - 1 << ") " 
         << ", enter letter (a - z): ";

    while(!(cin >> x >> y >> letter) || x < 0 || y < 0 || x >= max_r || y >= max_c || !isalpha(static_cast<unsigned char>(letter))) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter valid x and y: ";
    }

    letter = static_cast<char>(toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}