#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "memory.h"
#include "5x5.h"
#include "Obstacles_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_Game.h"
#include <iostream>

//Use to update main.exe:
//g++ -std=c++17 -I. main.cpp XO_Game.cpp memory.cpp 5x5.cpp Obstacles_Game.cpp FourByFour_Game.cpp Pyramid_Game.cpp Numerical_Game.cpp -o main.exe ; if ($?) { .\main.exe }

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
            << "1. Classic X-O (3x3)\n"
            << "2. Memory X-O (3x3)\n"
            << "3. Most wins X-O (5x5)\n"
            << "4. Obstacles X-O (6x6)\n"
            << "5. 4x4 Tic-Tac-Toe\n"
            << "6. Pyramid Tic-Tac-Toe\n"
            << "7. Numerical Tic-Tac-Toe (3x3)\n"
            << "0. Exit\n"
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
            play_game<char, XOBoard, XOConsoleUI>();
            break;
        case 2:
            play_game<char, MemoryBoard, MemoryUI>();
            break;
        case 3:
            play_game<char, Board5x5, UI5x5>();
            break;
        case 4:
            play_game<char, ObstaclesBoard, ObstaclesConsoleUI>();
            break;
        case 5:
            play_game<char, FourByFourBoard, FourByFourConsoleUI>();
            break;
        case 6:
            play_game<char, PyramidBoard, PyramidConsoleUI>();
            break;
        case 7:
            play_game<int, NumericalBoard, NumericalConsoleUI>();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}