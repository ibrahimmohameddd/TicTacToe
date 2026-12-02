#pragma once
#include "BoardGame_Framework.h"

// Rename GameBoard and GameConsoleUI to unique names per game (e.g., MemoryBoard, MemoryUI)
class GameBoard : public bgf::Board<char> {
    private:
        static constexpr char BLANK = ' ';
        
    public: 
        GameBoard();
        bool update_board(const bgf::Move<char>& move) override;
        bool is_win(const bgf::Player<char>& player) const override;
        bool is_draw(const bgf::Player<char>& player) const override;

        std::unique_ptr<bgf::Board<char>> clone() const override;
        std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

        // Optional overrides (uncomment if needed for your game):
        // bool is_lose(const bgf::Player<char>& player) const override;            // Misere
        // std::vector<std::vector<char>> get_display_matrix() const override;     // Memory
        // bool undo_move(const bgf::Move<char>& move) override;                   // Smart AI
};

class GameConsoleUI : public bgf::ConsoleUI<char> {
    public:
        GameConsoleUI();

        std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};