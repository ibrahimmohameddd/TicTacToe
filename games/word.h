#pragma once
#include "BoardGame_Framework.h"
#include <unordered_set>
#include <string>

class WordBoard : public bgf::Board<char> {
    private:
        static constexpr char BLANK = ' ';
        std::unordered_set<std::string> dict;
        bool check_line(char a, char b, char c) const;

    public:
        WordBoard();
        bool update_board(const bgf::Move<char>& move) override;
        bool is_win(const bgf::Player<char>& player) const override;
        bool is_draw(const bgf::Player<char>& player) const override;

        std::unique_ptr<bgf::Board<char>> clone() const override;
        std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordAIPlayer : public bgf::Player<char> {
    private:
        bool can_win_next(bgf::Board<char>& board) const;

    public:
        WordAIPlayer(const std::string& name, char symbol);
        std::optional<bgf::Move<char>> choose_move() override;
};

class WordUI : public bgf::ConsoleUI<char> {
    public:
        WordUI();

        std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};