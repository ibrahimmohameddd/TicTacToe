#include "MainWindow.h"
#include "AssetLoader.h"
#include "CoverPageWidget.h"
#include "GameBoardWidget.h"
#include "GameDrawerOverlay.h"
#include "HomeWidget.h"
#include "SettingsDialog.h"
#include "SoundManager.h"

#include <QIcon>
#include <QResizeEvent>
#include <QStackedWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Tic-Tac-Toe Collection"));
    resize(1280, 720);
    setMinimumSize(960, 540);

    const QPixmap iconPm = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/Icons/X-piece.webp"), true, 128);
    if (!iconPm.isNull()) {
        setWindowIcon(QIcon(iconPm));
    }

    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    m_coverWidget = new CoverPageWidget(m_stack);
    m_homeWidget = new HomeWidget(m_stack);
    m_gameBoardWidget = new GameBoardWidget(m_stack);
    m_stack->addWidget(m_coverWidget);
    m_stack->addWidget(m_homeWidget);
    m_stack->addWidget(m_gameBoardWidget);
    m_stack->setCurrentWidget(m_coverWidget);

    m_drawerOverlay = new GameDrawerOverlay(this);
    m_drawerOverlay->setGeometry(rect());

    connect(m_coverWidget, &CoverPageWidget::startPlayingRequested, this, [this]() {
        showHomeScreen();
        SoundManager::instance().startHomeMusic();
    });

    connect(m_homeWidget, &HomeWidget::gameSelected, this, [this](const GameInfo& info) {
        m_drawerOverlay->openForGame(info);
    });

    connect(m_drawerOverlay, &GameDrawerOverlay::startGameRequested,
            this, [this](const GameInfo& info, GameMode mode, const QString& p1, const QString& p2) {
                SoundManager::instance().pauseHomeMusic();
                showBoardScreen(info, mode, p1, p2);
            });

    connect(m_gameBoardWidget, &GameBoardWidget::backRequested, this, [this]() {
        showHomeScreen();
        SoundManager::instance().resumeHomeMusic();
    });

    connect(m_homeWidget, &HomeWidget::homeRequested, this, [this]() {
        SoundManager::instance().pauseHomeMusic();
        showCoverScreen();
    });
    connect(m_homeWidget, &HomeWidget::settingsRequested, this, &MainWindow::openSettingsDialog);
    connect(m_gameBoardWidget, &GameBoardWidget::settingsRequested, this, &MainWindow::openSettingsDialog);
    connect(m_homeWidget, &HomeWidget::closeRequested, this, &QWidget::close);
}

void MainWindow::showCoverScreen() {
    m_stack->setCurrentWidget(m_coverWidget);
    if (m_coverWidget) {
        m_coverWidget->startDemo();
    }
}

void MainWindow::showHomeScreen() {
    m_stack->setCurrentWidget(m_homeWidget);
}

void MainWindow::showBoardScreen(const GameInfo& game,
                                 GameMode mode,
                                 const QString& player1Name,
                                 const QString& player2Name) {
    m_gameBoardWidget->loadGame(game, mode, player1Name, player2Name);
    m_stack->setCurrentWidget(m_gameBoardWidget);
}

void MainWindow::openSettingsDialog() {
    SettingsDialog dlg(this);
    dlg.move(geometry().center() - QPoint(dlg.width() / 2, dlg.height() / 2));
    dlg.exec();
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    if (m_drawerOverlay) {
        m_drawerOverlay->setGeometry(rect());
    }
}
