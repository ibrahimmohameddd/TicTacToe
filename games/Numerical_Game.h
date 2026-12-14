#pragma once

#include "BoardGame_Framework.h"

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;

    bool has_line_15() const;

public:
    NumericalBoard();

    static std::vector<int> available_numbers(
        const std::vector<std::vector<int>>& matrix, bool odd);

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI() : bgf::ConsoleUI<int>(3) {}

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
