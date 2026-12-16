#pragma once
#include "BoardGame_Framework.h"

// ---------------- Board ----------------
// 3x3 grid. Player 1 always places 'S', player 2 always places 'U'.
// Whoever completes an "S-U-S" line gets a point; most points when the board is full wins.
class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int s_score = 0;   // points of the 'S' player
    int u_score = 0;   // points of the 'U' player

    // number of "S-U-S" lines passing through (x, y)
    int count_sus_through(int x, int y) const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
};

// ---------------- Smart AI (minimax + alpha-beta) ----------------
class SUSAIPlayer : public bgf::Player<char> {
private:
    int minimax(SUSBoard& b, char turn, int alpha, int beta) const;

public:
    SUSAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// ---------------- UI ----------------
class SUSUI : public bgf::ConsoleUI<char> {
public:
    SUSUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
