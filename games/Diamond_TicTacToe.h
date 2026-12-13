#pragma once
#include "BoardGame_Framework.h"

// ---------------- Board ----------------
// 7x7 matrix, but only the cells inside the diamond are playable (25 cells)
//   '.' = empty playable cell
//   ' ' = outside the diamond (not playable)
class DiamondBoard : public bgf::Board<char> {
public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // true if this symbol has a line of 3 AND a line of 4 (different directions, share at most 1 cell)
    bool is_winner(char symbol) const;

private:
    // checks "len" same symbols starting from (r,c) in direction d
    bool has_line(char symbol, int r, int c, int d, int len) const;
};

// ---------------- Simple AI ----------------
// 1) take a winning move if there is one
// 2) block the opponent if he can win next move
// 3) otherwise play randomly
class DiamondAIPlayer : public bgf::Player<char> {
public:
    DiamondAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// ---------------- UI ----------------
class DiamondUI : public bgf::ConsoleUI<char> {
public:
    DiamondUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
};
