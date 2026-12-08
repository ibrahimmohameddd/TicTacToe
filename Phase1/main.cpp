#include "Games/BoardGame_Framework.h"
#include "Games/memory.h"
#include "Games/Obstacles_Game.h"
#include <iostream>

//Use to update main.exe:
//g++ -std=c++17 -I. main.cpp XO_Game.cpp memory.cpp 5x5.cpp Obstacles_Game.cpp -o main.exe ; if ($?) { .\main.exe }

void play_memory() {
    auto ui = std::make_shared<MemoryUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_obstacles() {
    auto ui = std::make_shared<ObstaclesConsoleUI>();
    auto board = std::make_shared<ObstaclesBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Memory X-O (3x3)\n"
            << "2. Obstacles X-O (6x6)\n"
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
            play_memory();
            break;
        case 2:
            play_obstacles();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}