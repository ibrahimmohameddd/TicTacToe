#pragma once
#include "BoardGame_Framework.h"

class Board5x5 : public bgf::Board<char> {
    private:
        static constexpr char BLANK = ' ';

    public:
        Board5x5();
        bool update_board(const bgf::Move<char>& move) override;
        bool is_win(const bgf::Player<char>& player) const override;
        bool is_draw(const bgf::Player<char>& player) const override;

        int count3_inRow(char s) const;

        std::unique_ptr<bgf::Board<char>> clone() const override;
        std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

        bool is_lose(const bgf::Player<char>& player) const override;
};

class AI5x5 : public bgf::Player<char> {
    private:
        int minimax(Board5x5& board, int depth, int alpha, int beta, bool is_maximizing, char ai_sym, char opp_sym) const;

    public:
        AI5x5(const std::string& name, char symbol);
        std::optional<bgf::Move<char>> choose_move() override;
};

class UI5x5 : public bgf::ConsoleUI<char> {
    public:
        UI5x5();

        std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};