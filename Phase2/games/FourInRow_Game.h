#pragma once
#include "BoardGame_Framework.h"

// ---------------- Board ----------------
// 6 rows x 7 columns. A mark always goes to the lowest empty cell of a column.
class FourInRowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourInRowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool has_four(char symbol) const;
    int lowest_row(int column) const;   // -1 if the column is full
};

// ---------------- Smart AI (minimax + alpha-beta) ----------------
class FourInRowAIPlayer : public bgf::Player<char> {
private:
    int evaluate(const FourInRowBoard& b) const;
    int minimax(FourInRowBoard& b, int depth, bool is_max, int alpha, int beta) const;

public:
    FourInRowAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// ---------------- UI ----------------
class FourInRowUI : public bgf::ConsoleUI<char> {
public:
    FourInRowUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
