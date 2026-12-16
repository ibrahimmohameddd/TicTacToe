#pragma once

#include "BoardGame_Framework.h"
#include "GameInfo.h"
#include "UndoHistory.h"

#include <QPoint>
#include <QString>
#include <QVector>
#include <array>
#include <memory>
#include <vector>

class GameSession {
public:
    GameSession() = default;

    void startNewGame(const GameInfo& info,
                      GameMode mode,
                      const QString& player1Name,
                      const QString& player2Name);

    bool isPlayable() const { return m_playable; }
    bool isHumanTurn() const;
    bool isGameOver() const;
    bgf::GameStatus status() const;

    bool submitHumanMove(int row,
                         int col,
                         char customChar = 0,
                         int customInt = 0,
                         QPoint origin = QPoint(-1, -1));
    bool stepAiMove();
    bool canUndo() const;
    bool undoLastTurn();

    int winnerPlayerIndex() const;
    QVector<QPoint> winningCells() const;

    std::vector<std::vector<QString>> displayTokens() const;
    std::vector<std::vector<QString>> underlyingTokens() const;

    QString hudStatusText() const;
    QString resultTitle() const;
    QString resultSubtitle() const;
    bool shouldPlayVictorySound() const;
    bool shouldPlayLoseSound() const;
    bool shouldPlayDrawSound() const;

    char currentPlayerSymbolChar() const;
    int fourInRowLowestEmpty(int col) const;
    QVector<QPoint> validDestinationsFrom(int fromR, int fromC) const;
    QVector<int> availableNumericalChoices() const;
    std::pair<int, int> susScores() const;

    const GameInfo& gameInfo() const { return m_game; }
    GameMode mode() const { return m_mode; }

private:
    struct CharSnapshot {
        std::shared_ptr<bgf::Board<char>> board;
        int currentTurn = 0;
    };

    struct IntSnapshot {
        std::shared_ptr<bgf::Board<int>> board;
        int currentTurn = 0;
    };

    std::shared_ptr<bgf::Board<char>> cloneCharBoard(
        GameId id, const std::shared_ptr<bgf::Board<char>>& src) const;
    std::shared_ptr<bgf::Board<int>> cloneIntBoard(
        const std::shared_ptr<bgf::Board<int>>& src) const;

    std::array<std::shared_ptr<bgf::Player<char>>, 2> createCharPlayers(
        GameId id,
        GameMode mode,
        const QString& p1Name,
        const QString& p2Name) const;

    std::array<std::shared_ptr<bgf::Player<int>>, 2> createIntPlayers(
        GameMode mode,
        const QString& p1Name,
        const QString& p2Name) const;

    GameInfo m_game = allGames().last();
    GameMode m_mode = GameMode::HumanVsHuman;
    QString m_p1Name = QStringLiteral("Player 1");
    QString m_p2Name = QStringLiteral("Player 2");
    bool m_playable = false;
    bool m_isIntGame = false;
    int m_currentTurn = 0;

    // Char-board engine (11 games)
    std::shared_ptr<bgf::Board<char>> m_charBoard;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> m_charPlayers;
    std::unique_ptr<bgf::GameEngine<char>> m_charEngine;
    bgf::UndoHistory<CharSnapshot> m_charUndo;

    // Int-board engine (Numerical Tic-Tac-Toe)
    std::shared_ptr<bgf::Board<int>> m_intBoard;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> m_intPlayers;
    std::unique_ptr<bgf::GameEngine<int>> m_intEngine;
    bgf::UndoHistory<IntSnapshot> m_intUndo;
};
