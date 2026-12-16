#include "Pyramid_Game.h"

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, OUT) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_valid_cell(r, c)) board[r][c] = BLANK;
        }
    }
}

bool PyramidBoard::is_valid_cell(int x, int y) {
    return x >= 0 && x < 3 && y >= 2 - x && y <= 2 + x;
}

bool PyramidBoard::has_three(char s) const {
    if (s == BLANK || s == OUT) return false;
    static constexpr int LINES[7][3][2] = {
        { {1, 1}, {1, 2}, {1, 3} },
        { {2, 0}, {2, 1}, {2, 2} }, { {2, 1}, {2, 2}, {2, 3} }, { {2, 2}, {2, 3}, {2, 4} },
        { {0, 2}, {1, 2}, {2, 2} },
        { {0, 2}, {1, 1}, {2, 0} }, { {0, 2}, {1, 3}, {2, 4} }
    };

    for (const auto& l : LINES) {
        if (board[l[0][0]][l[0][1]] == s &&
            board[l[1][0]][l[1][1]] == s &&
            board[l[2][0]][l[2][1]] == s) {
            return true;
        }
    }
    return false;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char sym = move.get_symbol();

    if (sym == BLANK || sym == OUT || !is_valid_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && !has_three('X') && !has_three('O');
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_valid_cell(r, c) && board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto make_player = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        switch (prompt_player_type(label)) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            std::cout << "Smart AI is not available for this game; using Random Computer.\n";
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        }
    };
    return { make_player("Player X", 'X'), make_player("Player O", 'O') };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x (0-2) and y (0-4) inside pyramid: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x (0-2) and y (0-4): ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
