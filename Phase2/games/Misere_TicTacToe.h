#pragma once
#include "BoardGame_Framework.h"

// ---------------- Board ----------------
class MisereBoard : public bgf::Board<char> {
public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // true if this symbol has 3 in a row
    bool has_three(char symbol) const;
};

// ---------------- Smart AI (minimax) ----------------
class MisereAIPlayer : public bgf::Player<char> {
public:
    MisereAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;

private:
    int minimax(MisereBoard& b, char turn, char me, char other);
};

// ---------------- UI ----------------
class MisereUI : public bgf::ConsoleUI<char> {
public:
    MisereUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
