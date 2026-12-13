#include <iostream>

#include "5x5.h"
#include "BoardGame_Framework.h"
#include "Diamond_TicTacToe.h"
#include "Misere_TicTacToe.h"
#include "Obstacles_Game.h"
#include "XO_Game.h"
#include "memory.h"
#include "SUS_Game.h"
#include "FourInRow_Game.h"

// Use to update main.exe:
// g++ -std=c++17 -I. main.cpp XO_Game.cpp memory.cpp 5x5.cpp Obstacles_Game.cpp -o main.exe ; if
// ($?) { .\main.exe }

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_memory() {
    auto ui = std::make_shared<MemoryUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_5x5() {
    auto ui = std::make_shared<UI5x5>();
    auto board = std::make_shared<Board5x5>();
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

void play_Misere() {
    auto board = std::make_shared<MisereBoard>();
    auto ui = std::make_shared<MisereUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_Diamond() {
    auto board = std::make_shared<DiamondBoard>();
    auto ui = std::make_shared<DiamondUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_SUS() {
    auto ui = std::make_shared<SUSUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_FourInRow() {
    auto ui = std::make_shared<FourInRowUI>();
    auto board = std::make_shared<FourInRowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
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
                  << "5. Misere X-O (3x3)\n"
                  << "6. Diamond X-O (7x7)\n"
                  << "7. SUS (3x3)\n"
                  << "8. Four-in-a-row (6x7)\n"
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
                play_xo();
                break;
            case 2:
                play_memory();
                break;
            case 3:
                play_5x5();
                break;
            case 4:
                play_obstacles();
                break;
            case 5:
                play_Misere();
                break;
            case 6:
                play_Diamond();
                break;
            case 7:
                play_SUS();
                break;
            case 8:
                play_FourInRow();
                break;
            default:
                std::cout << "Invalid choice. Try again.\n";
                break;
        }
    }
    return 0;
}
