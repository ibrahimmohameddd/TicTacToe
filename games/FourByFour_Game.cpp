#include "FourByFour_Game.h"
#include <cmath>

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::has_three(char s) const {
    if (s == BLANK) return false;
    static constexpr int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (const auto& [dr, dc] : dirs) {
                if (in_bounds(r + 2 * dr, c + 2 * dc) &&
                    board[r][c] == s &&
                    board[r + dr][c + dc] == s &&
                    board[r + 2 * dr][c + 2 * dc] == s) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int fx = *move.get_from_x(), fy = *move.get_from_y();
    int tx = move.get_x(), ty = move.get_y();
    char sym = move.get_symbol();

    if (sym == BLANK || !in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[fx][fy] != sym || board[tx][ty] != BLANK) return false;
    if (std::abs(tx - fx) + std::abs(ty - fy) != 1) return false;

    board[fx][fy] = BLANK;
    board[tx][ty] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    char opp = (s == 'X') ? 'O' : 'X';
    return !has_three(s) && !has_three(opp) &&
        (n_moves >= MAX_MOVES_DRAW || get_valid_moves(opp).empty());
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    static constexpr int dirs[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;
            for (const auto& [dr, dc] : dirs) {
                if (in_bounds(r + dr, c + dc) && board[r + dr][c + dc] == BLANK) {
                    moves.emplace_back(r + dr, c + dc, symbol, r, c);
                }
            }
        }
    }
    return moves;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from_x from_y and to_x to_y (0 to 3): ";

    while (!(std::cin >> fx >> fy >> tx >> ty) ||
        fx < 0 || fx > 3 || fy < 0 || fy > 3 || tx < 0 || tx > 3 || ty < 0 || ty > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter 4 numbers between 0 and 3: ";
    }
    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
