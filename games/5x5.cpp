#include "5x5.h"
using namespace std;

// ==================== GameBoard ====================

// Change (3, 3, BLANK) for different grid sizes
Board5x5::Board5x5(): bgf::Board<char>(5, 5, BLANK) {
    // Initialize custom board shapes (Diamond, Pyramid) or starting pieces (4x4) here
}

bool Board5x5::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Add game-specific move validation/rules here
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

    // Adjust if valid moves have extra restrictions (e.g., blocked cells, sliding pieces)
    for(int i = 0; i < rows; ++i) {
        for(int j = 0; j < columns; ++j) {
            if(board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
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
            // case bgf::PlayerType::AI:
            //     return make_shared<YourSmartAI>(name, symbol); // Uncomment for Task 6 Smart AI
            case bgf::PlayerType::HUMAN:
            default:
                return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    // Change symbols if your game doesn't use 'X' and 'O'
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
    // Update prompt/input if your game needs extra values (e.g., a letter, number, or origin x, y)
    cout << "\n" << player.get_name() << " (" << player.get_symbol() 
         << "), enter x (0-" << max_r - 1 << ") and y (0-" << max_c - 1 << "): ";

    while(!(cin >> x >> y) || x < 0 || y < 0 || x >= max_r || y >= max_c) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter valid x and y: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}