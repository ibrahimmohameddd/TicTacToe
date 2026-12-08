#include "memory.h"
using namespace std;

// ==================== GameBoard ====================

// Change (3, 3, BLANK) for different grid sizes
MemoryBoard::MemoryBoard(): bgf::Board<char>(3, 3, BLANK) {
    // Initialize custom board shapes (Diamond, Pyramid) or starting pieces (4x4) here
}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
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

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Replace with your game's win condition
    for(int i = 0; i < 3; ++i) {
        if((board[i][0] == s && board[i][1] == s && board[i][2] == s) || 
           (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true; 
        }
    }
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[2][0] == s && board[1][1] == s && board[0][2] == s);
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    // Adjust if draw condition differs (e.g., Infinity never draws, 5x5 stops at 24 moves)
    return n_moves == rows * columns && !is_win(player);
}

unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return make_unique<MemoryBoard>(*this);
}

vector<vector<char>> MemoryBoard::get_display_matrix() const {
    vector<vector<char>> display = board;

    for(int i = 0; i < rows; i++) {
        for(int j = 0; j < columns; j++) {
            if(display[i][j] != BLANK) display[i][j] = '?';
        }
    }
    return display;
}

vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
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
MemoryUI::MemoryUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> MemoryUI::setup_players() {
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

optional<bgf::Move<char>> MemoryUI::get_human_move(const bgf::Player<char>& player) {
    const auto* b = player.get_board_ptr();
    int max_r = b ? b->get_rows() : 3;
    int max_c = b ? b->get_columns() : 3;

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