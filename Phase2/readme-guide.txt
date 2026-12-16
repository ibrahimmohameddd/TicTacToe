# Tic-Tac-Toe Board Game Collection — Setup and Run Guide

## 1. Project Overview

This is a C++17 Object-Oriented board game suite built on top of the modular `BoardGame_Framework` (`namespace bgf`). It integrates 12 Tic-Tac-Toe variants—8 individual games, 3 group games, and Classic XO—supporting Human, Random Computer, and Smart AI (Minimax / Alpha-Beta Pruning) players across both a unified Console application and a C++ Qt Widgets Desktop GUI.

### Included Games
- **Individual Games:** SUS (3x3), Four-in-a-Row (6x7), 5x5 Tic-Tac-Toe, Word Tic-Tac-Toe (3x3), Misère Tic-Tac-Toe (3x3), Diamond Tic-Tac-Toe (7x7), 4x4 Tic-Tac-Toe, and Pyramid Tic-Tac-Toe.
- **Group Games:** Obstacles Tic-Tac-Toe (6x6), Memory Tic-Tac-Toe (3x3), and Numerical Tic-Tac-Toe (3x3).
- **Reference Game:** Classic X-O (3x3).

## 2. Requirements

Before building the project, ensure that the following tools are installed:

- **C++ Compiler:** A compiler supporting C++17 (e.g., `g++` via MinGW/MSYS2, GCC, or MSVC).
- **CMake & Qt (Optional — for the Desktop GUI):** CMake and a Qt installation with the Qt Widgets module configured so CMake can locate it.

Verify your compiler and CMake installations in a terminal:

```bash
g++ --version
cmake --version
```

## 3. Building and Running the Console Application

1. Extract the submitted project ZIP archive and open a terminal in the source directory containing `main.cpp` and `dic.txt`.
2. Compile all source files using `g++`:

   ```bash
   g++ -std=c++17 -I. main.cpp SUS_Game.cpp FourInRow_Game.cpp 5x5.cpp word.cpp Misere_TicTacToe.cpp Diamond_TicTacToe.cpp FourByFour_Game.cpp Pyramid_Game.cpp memory.cpp Obstacles_Game.cpp Numerical_Game.cpp XO_Game.cpp -o main
   ```

3. Run the unified console menu:

   ```bash
   ./main
   ```
   *(On Windows PowerShell/CMD, run `.\main.exe`.)*

4. Choose a game (`1`–`12`), select the player types (`1. Human`, `2. Random Computer`, or `3. Smart AI`), and enter coordinates when prompted. Ensure `dic.txt` remains in the same working directory when playing **Word Tic-Tac-Toe**.

## 4. Building and Running the Qt GUI Application (Bonus)

1. Open a terminal in the directory containing `CMakeLists.txt`.
2. Configure the project:

   ```bash
   cmake -S . -B build
   ```

3. Build the GUI executable:

   ```bash
   cmake --build build
   ```

4. Locate and launch the generated executable inside the `build` directory (or `build/Debug/` / `build/Release/` depending on your generator).

## 5. Troubleshooting

- **`dic.txt` not found in Word Tic-Tac-Toe:** Ensure you run the executable from the same folder where `dic.txt` is located.
- **CMake cannot find Qt:** Pass your Qt installation path via `-DCMAKE_PREFIX_PATH="<path-to-qt>"` during the `cmake -S . -B build` step.
- **Missing Qt DLLs on Windows:** Run the executable from a Qt-configured terminal or deploy dependencies using Qt's `windeployqt` tool.

## 6. Project Links

- **Demo Video (6–10 Minutes):** https://drive.google.com/file/d/16vyWxXIlT7jSnoD7FtpmVyFYEhh7jWrs/view?usp=sharing
- **Final Report PDF:** https://drive.google.com/file/d/1ZnD89GAufsc6u0_Cn7Lo7hI6LusBdfAg/view?usp=sharing
- **GitHub Repository:** https://github.com/ibrahimmohameddd/TicTacToe