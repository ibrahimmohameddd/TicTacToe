#pragma once
#include "BoardGame_Framework.h"

class MemoryBoard : public bgf::Board<char> {
    private:
        static constexpr char BLANK = ' ';

    public:
        MemoryBoard();
        bool update_board(const bgf::Move<char>& move) override;
        bool is_win(const bgf::Player<char>& player) const override;
        bool is_draw(const bgf::Player<char>& player) const override;

        std::unique_ptr<bgf::Board<char>> clone() const override;
        std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
        std::vector<std::vector<char>> get_display_matrix() const override;
};

class MemoryAIPlayer : public bgf::Player<char> {
    private:
        int minimax(bgf::Board<char>& board, int depth, bool is_maximizing, char ai_sym, char opp_sym) const;

    public:
        MemoryAIPlayer(const std::string& name, char symbol);
        std::optional<bgf::Move<char>> choose_move() override;
};

class MemoryUI : public bgf::ConsoleUI<char> {
    public:
        MemoryUI();

        std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};