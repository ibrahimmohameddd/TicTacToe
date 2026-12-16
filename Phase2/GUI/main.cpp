#include "AssetLoader.h"
#include "CoverPageWidget.h"
#include "GameBoardWidget.h"
#include "GameDrawerOverlay.h"
#include "GameInfo.h"
#include "MainWindow.h"
#include "ScoreTracker.h"
#include "SettingsDialog.h"
#include "SoundManager.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFontDatabase>
#include <QPainter>
#include <QPixmap>
#include <QResource>
#include <QStringList>
#include <iostream>

namespace {

bool loadBundledFonts(QStringList* loadedFamilies = nullptr) {
    const QStringList fontResources = {
        QStringLiteral(":/assets/fonts/Baloo2-ExtraBold.ttf"),
        QStringLiteral(":/assets/fonts/Fredoka-SemiBold.ttf"),
        QStringLiteral(":/assets/fonts/Fredoka-Bold.ttf"),
        QStringLiteral(":/assets/fonts/Nunito-Bold.ttf"),
        QStringLiteral(":/assets/fonts/Nunito-ExtraBold.ttf")
    };
    bool allOk = true;
    for (const QString& res : fontResources) {
        const int id = QFontDatabase::addApplicationFont(res);
        if (id < 0) {
            allOk = false;
        } else if (loadedFamilies) {
            for (const QString& fam : QFontDatabase::applicationFontFamilies(id)) {
                if (!loadedFamilies->contains(fam)) {
                    loadedFamilies->append(fam);
                }
            }
        }
    }
    return allOk;
}

bool registerResourceBundle() {
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        appDir + QStringLiteral("/resources.rcc"),
        QDir::currentPath() + QStringLiteral("/resources.rcc"),
        QDir::currentPath() + QStringLiteral("/build/resources.rcc"),
        appDir + QStringLiteral("/../build/resources.rcc")
    };

    for (const QString& path : candidates) {
        if (QResource::registerResource(path)) {
            return true;
        }
    }
    return false;
}

QStringList allImageResourcePaths() {
    return {
        QStringLiteral(":/assets/images/background.jpeg"),
        QStringLiteral(":/assets/images/cover-background.webp"),
        QStringLiteral(":/assets/images/Boards/4x4.webp"),
        QStringLiteral(":/assets/images/Boards/5x5.webp"),
        QStringLiteral(":/assets/images/Boards/6x6.webp"),
        QStringLiteral(":/assets/images/Boards/classic.webp"),
        QStringLiteral(":/assets/images/Boards/connect4.webp"),
        QStringLiteral(":/assets/images/Boards/diamond.webp"),
        QStringLiteral(":/assets/images/Boards/pyramid.webp"),
        QStringLiteral(":/assets/images/Games-photos/4x4.webp"),
        QStringLiteral(":/assets/images/Games-photos/5x5.webp"),
        QStringLiteral(":/assets/images/Games-photos/SUS.webp"),
        QStringLiteral(":/assets/images/Games-photos/classic.webp"),
        QStringLiteral(":/assets/images/Games-photos/connect4.webp"),
        QStringLiteral(":/assets/images/Games-photos/diamond.webp"),
        QStringLiteral(":/assets/images/Games-photos/memory.webp"),
        QStringLiteral(":/assets/images/Games-photos/misere.webp"),
        QStringLiteral(":/assets/images/Games-photos/numerical.webp"),
        QStringLiteral(":/assets/images/Games-photos/obstacles.webp"),
        QStringLiteral(":/assets/images/Games-photos/pyramid.webp"),
        QStringLiteral(":/assets/images/Games-photos/word.webp"),
        QStringLiteral(":/assets/images/Icons/O-piece.webp"),
        QStringLiteral(":/assets/images/Icons/X-piece.webp"),
        QStringLiteral(":/assets/images/Icons/back.webp"),
        QStringLiteral(":/assets/images/Icons/board.webp"),
        QStringLiteral(":/assets/images/Icons/brown-tile.webp"),
        QStringLiteral(":/assets/images/Icons/button.webp"),
        QStringLiteral(":/assets/images/Icons/card_frame_empty.webp"),
        QStringLiteral(":/assets/images/Icons/close.webp"),
        QStringLiteral(":/assets/images/Icons/cover-button.webp"),
        QStringLiteral(":/assets/images/Icons/cover-title.webp"),
        QStringLiteral(":/assets/images/Icons/empty-button.webp"),
        QStringLiteral(":/assets/images/Icons/flare.webp"),
        QStringLiteral(":/assets/images/Icons/footer-banner.webp"),
        QStringLiteral(":/assets/images/Icons/game-banner.webp"),
        QStringLiteral(":/assets/images/Icons/game-title-banner.webp"),
        QStringLiteral(":/assets/images/Icons/glowing-tile.webp"),
        QStringLiteral(":/assets/images/Icons/left-decorativeXO.webp"),
        QStringLiteral(":/assets/images/Icons/logos.png"),
        QStringLiteral(":/assets/images/Icons/main-title-banner.webp"),
        QStringLiteral(":/assets/images/Icons/main-titles.webp"),
        QStringLiteral(":/assets/images/Icons/memory.webp"),
        QStringLiteral(":/assets/images/Icons/reverse-arrow.webp"),
        QStringLiteral(":/assets/images/Icons/right-decorativeXO.webp"),
        QStringLiteral(":/assets/images/Icons/rock.webp"),
        QStringLiteral(":/assets/images/Icons/scores.webp"),
        QStringLiteral(":/assets/images/Icons/settings.webp"),
        QStringLiteral(":/assets/images/Icons/slogan-banner.webp"),
        QStringLiteral(":/assets/images/Icons/trophy.webp"),
        QStringLiteral(":/assets/images/Icons/white-tile.webp")
    };
}

int runAssetVerification() {
    QStringList fontFamilies;
    const bool fontOk = loadBundledFonts(&fontFamilies);

    QStringList imgErrors;
    const QStringList imgs = allImageResourcePaths();
    const bool imgOk = AssetLoader::instance().verifyAllImages(imgs, &imgErrors);

    QStringList sndErrors;
    const bool sndOk = SoundManager::instance().verifyAllSoundsDecodable(&sndErrors);

    std::cout << "Verified fonts (" << fontFamilies.join(", ").toStdString() << "): "
              << (fontOk ? "PASS" : "FAIL") << "\n";
    std::cout << "Verified images (" << imgs.size() << "): " << (imgOk ? "PASS" : "FAIL") << "\n";
    for (const QString& e : imgErrors) {
        std::cerr << "  [IMG ERROR] " << e.toStdString() << "\n";
    }
    std::cout << "Verified sounds (11): " << (sndOk ? "PASS" : "FAIL") << "\n";
    for (const QString& e : sndErrors) {
        std::cerr << "  [SND ERROR] " << e.toStdString() << "\n";
    }
    return (fontOk && imgOk && sndOk) ? 0 : 1;
}

int runScreenshotCapture(const QString& outDirPath) {
    QDir dir(outDirPath);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        std::cerr << "Failed to create screenshot directory: " << outDirPath.toStdString() << "\n";
        return 1;
    }

    MainWindow win;
    win.resize(1280, 720);
    win.show();
    QApplication::processEvents();

    auto saveWindow = [&](const QString& filename) {
        QApplication::processEvents();
        const QPixmap pm = win.grab();
        const QString fullPath = dir.filePath(filename);
        pm.save(fullPath, "PNG");
        std::cout << "Saved " << fullPath.toStdString() << "\n";
    };

    // 1. Cover Page (seeded showcase moves matching cover reference)
    win.showCoverScreen();
    win.coverPageWidget()->seedShowcaseMovesForScreenshot();
    saveWindow(QStringLiteral("cover.png"));

    // 2. Home screen (Default Score Tracking ON with "Player 1" & "Player 2" hanging plaques)
    win.showHomeScreen();
    saveWindow(QStringLiteral("home.png"));

    // 3. Home screen with custom names & updated scores on dual hanging plaques
    ScoreTracker::instance().setNames(QStringLiteral("Youssef"), QStringLiteral("Smart AI"));
    ScoreTracker::instance().recordWin(0);
    ScoreTracker::instance().recordWin(0);
    ScoreTracker::instance().recordWin(1);
    saveWindow(QStringLiteral("home_scores.png"));

    // 4. Slide-up drawer open
    win.drawerOverlay()->openImmediatelyForGame(allGames()[5]); // Diamond Tic-Tac-Toe
    saveWindow(QStringLiteral("drawer.png"));
    win.drawerOverlay()->hide();

    // 5. Settings dialog composited over Home
    {
        SettingsDialog dlg(&win);
        dlg.move(win.rect().center() - QPoint(dlg.width() / 2, dlg.height() / 2));
        dlg.show();
        QApplication::processEvents();
        QPixmap base = win.grab();
        QPixmap dlgPm = dlg.grab();
        {
            QPainter comp(&base);
            comp.fillRect(base.rect(), QColor(0x1E, 0x0E, 0x04, 150));
            comp.drawPixmap((base.width() - dlgPm.width()) / 2,
                            (base.height() - dlgPm.height()) / 2,
                            dlgPm);
        }
        const QString fullPath = dir.filePath(QStringLiteral("settings.png"));
        base.save(fullPath, "PNG");
        std::cout << "Saved " << fullPath.toStdString() << "\n";
    }

    // 6. Classic match win screenshot showing radiant glowing winning tiles
    win.showBoardScreen(allGames()[11], GameMode::HumanVsHuman);
    win.gameBoardWidget()->playCellForScreenshot(0, 0);
    win.gameBoardWidget()->playCellForScreenshot(0, 2);
    win.gameBoardWidget()->playCellForScreenshot(1, 1);
    win.gameBoardWidget()->playCellForScreenshot(1, 0);
    win.gameBoardWidget()->playCellForScreenshot(2, 2);
    saveWindow(QStringLiteral("board_win.png"));
    ScoreTracker::instance().resetScores();

    // 4. In-Game Board Screens
    win.showBoardScreen(allGames()[11], GameMode::HumanVsHuman); // Classic 3x3
    saveWindow(QStringLiteral("board_classic.png"));

    win.showBoardScreen(allGames()[5], GameMode::HumanVsAI); // Diamond 7x7
    saveWindow(QStringLiteral("board_diamond.png"));

    win.showBoardScreen(allGames()[7], GameMode::HumanVsComputer); // Pyramid 3x5
    saveWindow(QStringLiteral("board_pyramid.png"));

    win.showBoardScreen(allGames()[1], GameMode::HumanVsHuman); // Four-in-a-row 6x7
    saveWindow(QStringLiteral("board_connect4.png"));

    win.showBoardScreen(allGames()[6], GameMode::HumanVsHuman); // 4x4 Tic-Tac-Toe
    saveWindow(QStringLiteral("board_4x4.png"));

    win.showBoardScreen(allGames()[8], GameMode::HumanVsHuman); // Numerical Tic-Tac-Toe
    saveWindow(QStringLiteral("board_numerical.png"));

    win.showBoardScreen(allGames()[0], GameMode::HumanVsHuman); // SUS
    saveWindow(QStringLiteral("board_sus.png"));

    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Tic-Tac-Toe Collection"));

    if (!registerResourceBundle()) {
        std::cerr << "Warning: resources.rcc not registered; using filesystem fallback.\n";
    }
    loadBundledFonts();

    const QStringList args = app.arguments();
    if (args.contains(QStringLiteral("--verify-assets"))) {
        return runAssetVerification();
    }

    const int ssIdx = args.indexOf(QStringLiteral("--screenshot-dir"));
    if (ssIdx >= 0 && ssIdx + 1 < args.size()) {
        return runScreenshotCapture(args[ssIdx + 1]);
    }

    SoundManager::instance().initialize();

    MainWindow mainWindow;
    mainWindow.show();

    const int ret = app.exec();
    SoundManager::instance().shutdown();
    return ret;
}
