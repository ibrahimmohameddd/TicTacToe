#pragma once

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QtGlobal>
#include <algorithm>

enum class GameId {
    SUS,
    FourInARow,
    FiveByFive,
    Word,
    Misere,
    Diamond,
    FourByFour,
    Pyramid,
    Numerical,
    Obstacles,
    Memory,
    Classic
};

enum class GameMode {
    HumanVsHuman,
    HumanVsComputer,
    HumanVsAI
};

enum class BoardShape {
    Grid,
    Diamond7x7,
    Pyramid3x5
};

struct BoardGridSpec {
    qreal marginLeft = 0.1265;
    qreal marginTop = 0.1266;
    qreal marginRight = 0.1381;
    qreal marginBottom = 0.1400;
    qreal gapX = 0.0403;
    qreal gapY = 0.0427;
};

inline QString gameModeLabel(GameMode mode) {
    switch (mode) {
    case GameMode::HumanVsHuman:
        return QStringLiteral("Human vs Human");
    case GameMode::HumanVsComputer:
        return QStringLiteral("Human vs Computer");
    case GameMode::HumanVsAI:
        return QStringLiteral("Human vs AI");
    }
    return QStringLiteral("Human vs Human");
}

struct GameInfo {
    GameId id;
    QString title;
    QString description;
    QString previewResource;
    QString boardResource;
    BoardShape shape = BoardShape::Grid;
    int rows = 3;
    int cols = 3;
    BoardGridSpec gridSpec;

    bool isPlayablePhase2() const {
        return true;
    }

    bool isValidCell(int r, int c) const {
        if (r < 0 || r >= rows || c < 0 || c >= cols)
            return false;
        switch (shape) {
        case BoardShape::Grid:
            return true;
        case BoardShape::Diamond7x7:
            return qAbs(r - 3) + qAbs(c - 3) <= 3;
        case BoardShape::Pyramid3x5:
            return qAbs(c - 2) <= r;
        }
        return false;
    }

    QRectF cellRect(const QRectF& boardRect, int row, int col) const {
        const qreal bw = boardRect.width();
        const qreal bh = boardRect.height();
        const qreal innerW = bw * (1.0 - gridSpec.marginLeft - gridSpec.marginRight);
        const qreal innerH = bh * (1.0 - gridSpec.marginTop - gridSpec.marginBottom);
        const qreal gapPxX = gridSpec.gapX * bw;
        const qreal gapPxY = gridSpec.gapY * bh;
        const qreal tileW = (innerW - std::max(0, cols - 1) * gapPxX) / std::max(1, cols);
        const qreal tileH = (innerH - std::max(0, rows - 1) * gapPxY) / std::max(1, rows);
        const qreal x = boardRect.left() + gridSpec.marginLeft * bw + col * (tileW + gapPxX);
        const qreal y = boardRect.top() + gridSpec.marginTop * bh + row * (tileH + gapPxY);
        return QRectF(x, y, tileW, tileH);
    }
};

inline const QVector<GameInfo>& allGames() {
    static constexpr BoardGridSpec kGrid3x3{0.1265, 0.1266, 0.1381, 0.1400, 0.0403, 0.0427};
    static constexpr BoardGridSpec kGrid4x4{0.1260, 0.1267, 0.1353, 0.1366, 0.0301, 0.0318};
    static constexpr BoardGridSpec kGrid5x5{0.1261, 0.1270, 0.1339, 0.1343, 0.0235, 0.0243};
    static constexpr BoardGridSpec kGrid6x6{0.1260, 0.1265, 0.1327, 0.1333, 0.0257, 0.0268};
    static constexpr BoardGridSpec kConnect4{0.1361, 0.0930, 0.1413, 0.1033, 0.0223, 0.0278};
    static constexpr BoardGridSpec kDiamond{0.0849, 0.0823, 0.0874, 0.0889, 0.0194, 0.0209};
    static constexpr BoardGridSpec kPyramid{0.0735, 0.1475, 0.0821, 0.1492, 0.0262, 0.0392};

    static const QVector<GameInfo> kGames = {
        {
            GameId::SUS,
            QStringLiteral("SUS"),
            QStringLiteral("Take turns placing either 'S' or 'U' on the 3x3 board. Score a point each time your move completes an 'S-U-S' sequence horizontally, vertically, or diagonally—highest score when the board fills wins!"),
            QStringLiteral(":/assets/images/Games-photos/SUS.webp"),
            QStringLiteral(":/assets/images/Boards/classic.webp"),
            BoardShape::Grid, 3, 3, kGrid3x3
        },
        {
            GameId::FourInARow,
            QStringLiteral("Four-in-a-row"),
            QStringLiteral("Drop your tokens into any column of the 6x7 wooden rack so they fall to the lowest open slot. Connect four of your pieces in a row horizontally, vertically, or diagonally to claim victory."),
            QStringLiteral(":/assets/images/Games-photos/connect4.webp"),
            QStringLiteral(":/assets/images/Boards/connect4.webp"),
            BoardShape::Grid, 6, 7, kConnect4
        },
        {
            GameId::FiveByFive,
            QStringLiteral("5 x 5 Tic Tac Toe"),
            QStringLiteral("Battle across an expanded 5x5 grid until all 24 moves are played. Every line of three matching marks scores a point, and the player with the most 3-in-a-row sequences wins!"),
            QStringLiteral(":/assets/images/Games-photos/5x5.webp"),
            QStringLiteral(":/assets/images/Boards/5x5.webp"),
            BoardShape::Grid, 5, 5, kGrid5x5
        },
        {
            GameId::Word,
            QStringLiteral("Word Tic-tac-toe"),
            QStringLiteral("Place letters on the 3x3 board to build valid three-letter English words. The first player whose placement forms a recognized word across any row, column, or diagonal wins immediately."),
            QStringLiteral(":/assets/images/Games-photos/word.webp"),
            QStringLiteral(":/assets/images/Boards/classic.webp"),
            BoardShape::Grid, 3, 3, kGrid3x3
        },
        {
            GameId::Misere,
            QStringLiteral("Misère Tic Tac Toe"),
            QStringLiteral("Classic 3x3 with a reversed twist: try NOT to align three of your own marks! Forcing your opponent to complete three in a row—or surviving to a draw—secures your victory."),
            QStringLiteral(":/assets/images/Games-photos/misere.webp"),
            QStringLiteral(":/assets/images/Boards/classic.webp"),
            BoardShape::Grid, 3, 3, kGrid3x3
        },
        {
            GameId::Diamond,
            QStringLiteral("Diamond Tic-Tac-Toe"),
            QStringLiteral("Play across a 25-cell diamond-shaped board with staggered diagonals. Win by simultaneously completing both a line of three and a line of four in different directions."),
            QStringLiteral(":/assets/images/Games-photos/diamond.webp"),
            QStringLiteral(":/assets/images/Boards/diamond.webp"),
            BoardShape::Diamond7x7, 7, 7, kDiamond
        },
        {
            GameId::FourByFour,
            QStringLiteral("4 x 4 Tic-Tac-Toe"),
            QStringLiteral("Start with four pieces already positioned on opposite rows of the 4x4 grid. Slide one of your pieces orthogonally into an adjacent empty square each turn until you align three in a row."),
            QStringLiteral(":/assets/images/Games-photos/4x4.webp"),
            QStringLiteral(":/assets/images/Boards/4x4.webp"),
            BoardShape::Grid, 4, 4, kGrid4x4
        },
        {
            GameId::Pyramid,
            QStringLiteral("Pyramid Tic-Tac-Toe"),
            QStringLiteral("Compete on a stepped 3-tier pyramid of 9 wooden tiles (1, 3, and 5 wide). Align three matching marks vertically, horizontally, or along the slanted pyramid slopes to win."),
            QStringLiteral(":/assets/images/Games-photos/pyramid.webp"),
            QStringLiteral(":/assets/images/Boards/pyramid.webp"),
            BoardShape::Pyramid3x5, 3, 5, kPyramid
        },
        {
            GameId::Numerical,
            QStringLiteral("Numerical Tic-Tac-Toe"),
            QStringLiteral("Player 1 places odd numbers (1, 3, 5, 7, 9) while Player 2 places even numbers (2, 4, 6, 8), using each digit once. Win by making any row, column, or diagonal sum to 15."),
            QStringLiteral(":/assets/images/Games-photos/numerical.webp"),
            QStringLiteral(":/assets/images/Boards/classic.webp"),
            BoardShape::Grid, 3, 3, kGrid3x3
        },
        {
            GameId::Obstacles,
            QStringLiteral("Obstacles Tic-Tac-Toe"),
            QStringLiteral("Play on a 6x6 board where two random stone obstacles appear after each round, blocking spaces permanently. Be the first to align four of your marks around the shifting rocks!"),
            QStringLiteral(":/assets/images/Games-photos/obstacles.webp"),
            QStringLiteral(":/assets/images/Boards/6x6.webp"),
            BoardShape::Grid, 6, 6, kGrid6x6
        },
        {
            GameId::Memory,
            QStringLiteral("Memory Tic-Tac-Toe"),
            QStringLiteral("Placed marks immediately flip face-down behind mystery '?' tiles. Remember where every X and O is hidden as you try to secretly complete three in a row!"),
            QStringLiteral(":/assets/images/Games-photos/memory.webp"),
            QStringLiteral(":/assets/images/Boards/classic.webp"),
            BoardShape::Grid, 3, 3, kGrid3x3
        },
        {
            GameId::Classic,
            QStringLiteral("Classic Tic-Tac-Toe"),
            QStringLiteral("The timeless 3x3 tabletop duel between X and O. Take turns claiming wooden squares and be the first to connect three matching marks in any line."),
            QStringLiteral(":/assets/images/Games-photos/classic.webp"),
            QStringLiteral(":/assets/images/Boards/classic.webp"),
            BoardShape::Grid, 3, 3, kGrid3x3
        }
    };
    return kGames;
}
