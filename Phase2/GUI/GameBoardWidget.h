#pragma once

#include "GameInfo.h"

#include <QPoint>
#include <QString>
#include <QVector>
#include <QWidget>
#include <memory>

class GameSession;
class WoodenBannerButton;
class WoodenIconButton;

class GameBoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit GameBoardWidget(QWidget* parent = nullptr);
    ~GameBoardWidget() override;

    void loadGame(const GameInfo& game,
                  GameMode mode,
                  const QString& player1Name = QStringLiteral("Player 1"),
                  const QString& player2Name = QStringLiteral("Player 2"));
    void restartCurrentGame();
    void playCellForScreenshot(int row, int col);

    const GameInfo& currentGame() const { return m_game; }
    GameMode currentMode() const { return m_mode; }

signals:
    void backRequested();
    void settingsRequested();
    void cellClicked(int row, int col);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void updateResponsiveGeometry();
    void updateHudText();
    void refreshAuxiliaryControls();
    void handleCellClick(int row, int col);
    void scheduleAiTurnIfNeeded(int delayMs = 320);
    void checkAndHandleGameOver();
    void showEndMatchDialog();
    void submitWordLetter(char ch);
    void undoLastMove();
    void updateActionButtonsState();

    GameInfo m_game = allGames().last();
    GameMode m_mode = GameMode::HumanVsHuman;
    QString m_player1Name = QStringLiteral("Player 1");
    QString m_player2Name = QStringLiteral("Player 2");
    std::unique_ptr<GameSession> m_session;
    quint64 m_sessionGeneration = 0;
    bool m_scoreRecordedForMatch = false;

    // Interactive variant state
    char m_susSelectedChar = 'S';
    int m_selectedNumber = 0;
    QPoint m_selectedOrigin{-1, -1};
    QPoint m_pendingWordCell{-1, -1};

    QWidget* m_hudBar = nullptr;
    QWidget* m_hudTitleWidget = nullptr;
    QWidget* m_leftBalanceSpacer = nullptr;
    WoodenIconButton* m_backBtn = nullptr;
    WoodenIconButton* m_undoBtn = nullptr;
    WoodenIconButton* m_restartBtn = nullptr;
    WoodenIconButton* m_settingsBtn = nullptr;
    QWidget* m_boardCanvas = nullptr;

    // Variant auxiliary bars / pickers
    QWidget* m_auxBar = nullptr;
    QVector<WoodenBannerButton*> m_susButtons;
    QVector<WoodenIconButton*> m_numButtons;
    QWidget* m_wordPicker = nullptr;
};
