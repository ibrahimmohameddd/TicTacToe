#include "Numerical_Game.h"
#include <algorithm>

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::has_line_15() const {
    auto ok = [this](int r0, int c0, int r1, int c1, int r2, int c2) {
        int a = board[r0][c0], b = board[r1][c1], c = board[r2][c2];
        return a != BLANK && b != BLANK && c != BLANK && (a + b + c == 15);
    };

    for (int i = 0; i < 3; ++i) {
        if (ok(i, 0, i, 1, i, 2) || ok(0, i, 1, i, 2, i)) return true;
    }
    return ok(0, 0, 1, 1, 2, 2) || ok(0, 2, 1, 1, 2, 0);
}

std::vector<int> NumericalBoard::available_numbers(
    const std::vector<std::vector<int>>& matrix, bool odd) {
    std::array<bool, 10> used{};
    for (const auto& row : matrix) {
        for (int v : row) {
            if (v >= 1 && v <= 9) used[v] = true;
        }
    }

    std::vector<int> nums;
    for (int v = (odd ? 1 : 2); v <= 9; v += 2) {
        if (!used[v]) nums.push_back(v);
    }
    return nums;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x(), y = move.get_y(), val = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || val < 1 || val > 9) return false;
    bool expect_odd = (n_moves % 2 == 0);
    if ((val % 2 != 0) != expect_odd) return false;

    auto avail = available_numbers(board, expect_odd);
    if (std::find(avail.begin(), avail.end(), val) == avail.end()) return false;

    board[x][y] = val;
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    return n_moves >= 3 && has_line_15() &&
        ((player.get_symbol() % 2 != 0) == (n_moves % 2 == 1));
}

bool NumericalBoard::is_draw(const bgf::Player<int>&) const {
    return n_moves == 9 && !has_line_15();
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    auto nums = available_numbers(board, symbol % 2 != 0);
    std::vector<bgf::Move<int>> moves;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != BLANK) continue;
            for (int v : nums) moves.emplace_back(r, c, v);
        }
    }
    return moves;
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto make_player = [this](const std::string& label, int sym) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        switch (prompt_player_type(label)) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
        case bgf::PlayerType::AI:
            std::cout << "Smart AI is not available for this game; using Random Computer.\n";
            return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
        }
    };
    return {
        make_player("Player 1 (Odd: 1,3,5,7,9)", 1),
        make_player("Player 2 (Even: 2,4,6,8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    bool odd = (player.get_symbol() % 2 != 0);
    const auto* b = player.get_board_ptr();
    auto avail = b ? NumericalBoard::available_numbers(b->get_board_matrix(), odd) : std::vector<int>{};

    std::cout << "\n" << player.get_name() << " (" << (odd ? "Odd" : "Even") << ")";
    if (!avail.empty()) {
        std::cout << " - Available:";
        for (int v : avail) std::cout << " " << v;
    }
    std::cout << "\nEnter x (0-2), y (0-2), and number: ";

    int x, y, num;
    while (!(std::cin >> x >> y >> num) ||
        x < 0 || x > 2 || y < 0 || y > 2 ||
        num < 1 || num > 9 || ((num % 2 != 0) != odd)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x (0-2), y (0-2), and an "
            << (odd ? "odd" : "even") << " number (1-9): ";
    }
    return bgf::Move<int>(x, y, num);
}
