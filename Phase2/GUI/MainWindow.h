#pragma once

#include "GameInfo.h"

#include <QMainWindow>

class CoverPageWidget;
class GameBoardWidget;
class GameDrawerOverlay;
class HomeWidget;
class QStackedWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    CoverPageWidget* coverPageWidget() const { return m_coverWidget; }
    HomeWidget* homeWidget() const { return m_homeWidget; }
    GameBoardWidget* gameBoardWidget() const { return m_gameBoardWidget; }
    GameDrawerOverlay* drawerOverlay() const { return m_drawerOverlay; }

    void showCoverScreen();
    void showHomeScreen();
    void showBoardScreen(const GameInfo& game,
                         GameMode mode,
                         const QString& player1Name = QStringLiteral("Player 1"),
                         const QString& player2Name = QStringLiteral("Player 2"));
    void openSettingsDialog();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    QStackedWidget* m_stack = nullptr;
    CoverPageWidget* m_coverWidget = nullptr;
    HomeWidget* m_homeWidget = nullptr;
    GameBoardWidget* m_gameBoardWidget = nullptr;
    GameDrawerOverlay* m_drawerOverlay = nullptr;
};
