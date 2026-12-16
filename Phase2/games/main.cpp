#include <iostream>

#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "FourInRow_Game.h"
#include "5x5.h"
#include "word.h"
#include "Misere_TicTacToe.h"
#include "Diamond_TicTacToe.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "memory.h"
#include "Obstacles_Game.h"
#include "Numerical_Game.h"
#include "XO_Game.h"

// Use to update main.exe:
/*
g++ -std=c++17 -I. main.cpp SUS_Game.cpp FourInRow_Game.cpp 5x5.cpp word.cpp Misere_TicTacToe.cpp Diamond_TicTacToe.cpp FourByFour_Game.cpp Pyramid_Game.cpp memory.cpp Obstacles_Game.cpp Numerical_Game.cpp XO_Game.cpp -o main.exe ; if ($?) { .\main.exe }
*/

template <typename T, typename BoardT, typename UIT>
void play_game() {
    auto ui = std::make_shared<UIT>();
    auto board = std::make_shared<BoardT>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "==============================\n"
                  << "0. Exit\n"
                  << "1. SUS (3x3)\n"
                  << "2. Four-in-a-row (6x7)\n"
                  << "3. Most wins X-O (5x5)\n"
                  << "4. Word (3x3)\n"
                  << "5. Misere X-O (3x3)\n"
                  << "6. Diamond X-O (7x7)\n"
                  << "7. 4x4 Tic-Tac-Toe (4x4)\n"
                  << "8. Pyramid Tic-Tac-Toe\n"
                  << "9. Memory X-O (3x3)\n"
                  << "10. Obstacles X-O (6x6)\n"
                  << "11. Numerical X-O (3x3)\n"
                  << "12. Classic X-O (3x3)\n"
                  << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
            case 1:
                play_game<char, SUSBoard, SUSUI>();
                break;
            case 2:
                play_game<char, FourInRowBoard, FourInRowUI>();
                break;
            case 3:
                play_game<char, Board5x5, UI5x5>();
                break;
            case 4:
                play_game<char, WordBoard, WordUI>();
                break;
            case 5:
                play_game<char, MisereBoard, MisereUI>();
                break;
            case 6:
                play_game<char, DiamondBoard, DiamondUI>();
                break;
            case 7:
                play_game<char, FourByFourBoard, FourByFourConsoleUI>();
                break;
            case 8:
                play_game<char, PyramidBoard, PyramidConsoleUI>();
                break;
            case 9:
                play_game<char, MemoryBoard, MemoryUI>();
                break;
            case 10:
                play_game<char, ObstaclesBoard, ObstaclesConsoleUI>();
                break;
            case 11:
                play_game<int, NumericalBoard, NumericalConsoleUI>();
                break;
            case 12:
                play_game<char, XOBoard, XOConsoleUI>();
                break;
            default:
                std::cout << "Invalid choice. Try again.\n";
                break;
        }
    }
    return 0;
}
