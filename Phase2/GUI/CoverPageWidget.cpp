#include "CoverPageWidget.h"
#include "AssetLoader.h"
#include "BoardGame_Framework.h"
#include "GameInfo.h"
#include "SoundManager.h"
#include "WoodenWidgets.h"
#include "XO_Game.h"

#include <QAbstractButton>
#include <QEnterEvent>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QResizeEvent>
#include <QTimer>
#include <QVariantAnimation>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

namespace {

class CoverStartButton : public QAbstractButton {
public:
    explicit CoverStartButton(QWidget* parent = nullptr)
        : QAbstractButton(parent) {
        setCursor(Qt::PointingHandCursor);
        setMouseTracking(true);
        setAttribute(Qt::WA_TranslucentBackground);

        m_hoverAnim = new QVariantAnimation(this);
        m_hoverAnim->setDuration(140);
        m_hoverAnim->setEasingCurve(QEasingCurve::OutCubic);
        connect(m_hoverAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            m_hoverProgress = v.toReal();
            update();
        });
    }

protected:
    void enterEvent(QEnterEvent* event) override {
        m_hoverAnim->stop();
        m_hoverAnim->setStartValue(m_hoverProgress);
        m_hoverAnim->setEndValue(1.0);
        m_hoverAnim->start();
        QAbstractButton::enterEvent(event);
    }

    void leaveEvent(QEvent* event) override {
        m_pressed = false;
        m_hoverAnim->stop();
        m_hoverAnim->setStartValue(m_hoverProgress);
        m_hoverAnim->setEndValue(0.0);
        m_hoverAnim->start();
        QAbstractButton::leaveEvent(event);
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            m_pressed = true;
            update();
        }
        QAbstractButton::mousePressEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        const bool wasPressed = m_pressed;
        m_pressed = false;
        update();
        if (wasPressed && event->button() == Qt::LeftButton && rect().contains(event->pos())) {
            SoundManager::instance().playSfx(SoundManager::Sfx::EnterGame);
        }
        QAbstractButton::mouseReleaseEvent(event);
    }

    void paintEvent(QPaintEvent*) override {
        const QPixmap pm = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/cover-button.webp"), true, 1280);
        if (pm.isNull()) {
            return;
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const qreal scale = m_pressed ? 0.96 : (1.0 + 0.045 * m_hoverProgress);
        QSizeF sz(pm.size());
        sz.scale(width() * 0.94 * scale, height() * 0.92 * scale, Qt::KeepAspectRatio);
        const QRectF drawR((width() - sz.width()) * 0.5,
                           (height() - sz.height()) * 0.5,
                           sz.width(),
                           sz.height());
        p.drawPixmap(drawR.toRect(), pm);
    }

private:
    bool m_pressed = false;
    qreal m_hoverProgress = 0.0;
    QVariantAnimation* m_hoverAnim = nullptr;
};

struct RosterMember {
    const char* num;
    const char* name;
    const char* id;
};

constexpr RosterMember kRoster[4] = {
    {"01.", "Youssef Ehab Ahmed", "20242428"},
    {"02.", "Ibrahim Mohamed Hosny", "20250006"},
    {"03.", "Saif Khaled Ragab", "20251205"},
    {"04.", "Youssef Sayed Helmy", "20251496"}
};

} // namespace

struct CoverPageWidget::DemoImpl {
    std::shared_ptr<XOBoard> board;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    std::unique_ptr<bgf::GameEngine<char>> engine;
};

CoverPageWidget::CoverPageWidget(QWidget* parent)
    : QWidget(parent),
      m_demo(std::make_unique<DemoImpl>()) {
    m_startBtn = new CoverStartButton(this);
    m_startBtn->setToolTip(QStringLiteral("Start Playing"));
    connect(m_startBtn, &QAbstractButton::clicked, this, [this]() {
        stopDemo();
        emit startPlayingRequested();
    });

    m_stepTimer = new QTimer(this);
    m_stepTimer->setInterval(1000);
    connect(m_stepTimer, &QTimer::timeout, this, &CoverPageWidget::stepDemoMove);

    m_phaseTimer = new QTimer(this);
    m_phaseTimer->setSingleShot(true);

    m_fallAnim = new QVariantAnimation(this);
    m_fallAnim->setDuration(1500);
    m_fallAnim->setStartValue(0.0);
    m_fallAnim->setEndValue(1.0);
    m_fallAnim->setEasingCurve(QEasingCurve::InSine);
    connect(m_fallAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& val) {
        m_fallEasedProgress = val.toReal();
        if (m_fallAnim->duration() > 0) {
            m_fallRawProgress = std::clamp(
                static_cast<qreal>(m_fallAnim->currentTime()) / m_fallAnim->duration(),
                0.0,
                1.0);
        }
        update();
    });
    connect(m_fallAnim, &QVariantAnimation::finished, this, [this]() {
        if (m_phase != DemoPhase::Falling) {
            return;
        }
        m_phase = DemoPhase::ResetPause;
        m_fallingPieces.clear();
        m_winningCells.clear();
        m_demo->board = std::make_shared<XOBoard>();
        update();

        m_phaseTimer->stop();
        disconnect(m_phaseTimer, &QTimer::timeout, this, nullptr);
        connect(m_phaseTimer, &QTimer::timeout, this, [this]() {
            if (m_phase != DemoPhase::ResetPause) {
                return;
            }
            resetDemoBoard();
            m_phase = DemoPhase::Playing;
            m_stepTimer->start();
            update();
        });
        m_phaseTimer->start(1000);
    });

    resetDemoBoard();
    updateStartButtonGeometry();
}

CoverPageWidget::~CoverPageWidget() {
    stopDemo();
}

void CoverPageWidget::resetDemoBoard() {
    m_demo->board = std::make_shared<XOBoard>();
    m_demo->players[0] = std::make_shared<XOMinimaxPlayer>("Smart AI", 'X');
    m_demo->players[1] = std::make_shared<bgf::RandomPlayer<char>>("Random Computer", 'O');
    m_demo->engine = std::make_unique<bgf::GameEngine<char>>(
        m_demo->board, m_demo->players, nullptr);
    m_fallingPieces.clear();
    m_winningCells.clear();
    m_fallRawProgress = 0.0;
    m_fallEasedProgress = 0.0;
}

void CoverPageWidget::startDemo() {
    stopDemo();
    resetDemoBoard();
    m_phase = DemoPhase::Playing;
    m_stepTimer->start();
    update();
}

void CoverPageWidget::stopDemo() {
    m_phase = DemoPhase::Idle;
    if (m_stepTimer) {
        m_stepTimer->stop();
    }
    if (m_phaseTimer) {
        m_phaseTimer->stop();
        disconnect(m_phaseTimer, &QTimer::timeout, this, nullptr);
    }
    if (m_fallAnim) {
        m_fallAnim->stop();
    }
}

void CoverPageWidget::seedShowcaseMovesForScreenshot() {
    stopDemo();
    resetDemoBoard();
    // Recreate showcase configuration matching cover-refrence.webp
    m_demo->engine->submit_move(bgf::Move<char>(0, 0, 'X'));
    m_demo->engine->submit_move(bgf::Move<char>(0, 2, 'O'));
    m_demo->engine->submit_move(bgf::Move<char>(1, 1, 'X'));
    m_demo->engine->submit_move(bgf::Move<char>(1, 0, 'O'));
    m_demo->engine->submit_move(bgf::Move<char>(2, 2, 'X'));
    detectWinningLine();
    update();
}

void CoverPageWidget::stepDemoMove() {
    if (m_phase != DemoPhase::Playing || !m_demo->engine || !m_demo->board) {
        return;
    }

    if (m_demo->board->get_n_moves() == 0) {
        // Pick a strong varied opening corner for Smart AI ('X') cleanly & instantly
        static constexpr int corners[4][2] = {{0, 0}, {0, 2}, {2, 0}, {2, 2}};
        const int idx = QRandomGenerator::global()->bounded(4);
        m_demo->engine->submit_move(bgf::Move<char>(corners[idx][0], corners[idx][1], 'X'));
    } else {
        m_demo->engine->step_ai();
    }
    if (isVisible()) {
        SoundManager::instance().playSfxScaled(SoundManager::Sfx::PlaceWood, 0.20);
    }
    update();

    if (m_demo->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        m_stepTimer->stop();
        detectWinningLine();
        m_phase = DemoPhase::WinPause;
        update();

        m_phaseTimer->stop();
        disconnect(m_phaseTimer, &QTimer::timeout, this, nullptr);
        connect(m_phaseTimer, &QTimer::timeout, this, [this]() {
            if (m_phase == DemoPhase::WinPause) {
                beginFallAnimation();
            }
        });
        m_phaseTimer->start(500);
    }
}

void CoverPageWidget::detectWinningLine() {
    m_winningCells.clear();
    if (!m_demo->board) {
        return;
    }
    const auto& g = m_demo->board->get_board_matrix();
    static constexpr int kLines[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}
    };
    for (const auto& l : kLines) {
        const char a = g[l[0][0]][l[0][1]];
        if ((a == 'X' || a == 'O') &&
            a == g[l[1][0]][l[1][1]] &&
            a == g[l[2][0]][l[2][1]]) {
            m_winningCells << QPoint(l[0][0], l[0][1])
                           << QPoint(l[1][0], l[1][1])
                           << QPoint(l[2][0], l[2][1]);
            break;
        }
    }
}

void CoverPageWidget::beginFallAnimation() {
    if (!m_demo->board) {
        return;
    }
    m_fallingPieces.clear();
    const auto& g = m_demo->board->get_board_matrix();
    auto* rng = QRandomGenerator::global();
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (g[r][c] == 'X' || g[r][c] == 'O') {
                const qreal sign = (rng->bounded(2) == 0) ? -1.0 : 1.0;
                const qreal deg = 35.0 + rng->generateDouble() * 100.0; // 35..135 deg
                m_fallingPieces.append(FallingPiece{r, c, g[r][c], sign * deg});
            }
        }
    }

    m_phase = DemoPhase::Falling;
    m_fallRawProgress = 0.0;
    m_fallEasedProgress = 0.0;
    m_fallAnim->stop();
    m_fallAnim->start();
}

void CoverPageWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    startDemo();
}

void CoverPageWidget::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    stopDemo();
}

void CoverPageWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateStartButtonGeometry();
}

void CoverPageWidget::updateStartButtonGeometry() {
    if (!m_startBtn) {
        return;
    }
    const qreal w = std::max(width(), 640);
    const qreal h = std::max(height(), 360);
    const qreal btnW = w * 0.285;
    const qreal btnH = h * 0.104;
    const qreal leftCenterX = w * 0.265;
    m_startBtn->setGeometry(QRectF(leftCenterX - btnW * 0.5,
                                   h * 0.842,
                                   btnW,
                                   btnH)
                                .toRect());
}

QRectF CoverPageWidget::boardDrawRect() const {
    const qreal w = width();
    const qreal h = height();
    // Symmetrical +10px per side expansion (+20px total width & height vs previous 474px)
    const qreal availW = w * 0.386;
    const qreal availH = h * 0.693;
    const qreal side = std::min(availW, availH);
    const QPointF center(w * 0.737, h * 0.522);
    return QRectF(center.x() - side * 0.5, center.y() - side * 0.5, side, side);
}

void CoverPageWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal w = width();
    const qreal h = height();

    // 1. Background image (cover-background.webp) + top wooden rim cleanup strip
    const QPixmap coverBg = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/cover-background.webp"), false, 1920);
    if (!coverBg.isNull()) {
        p.drawPixmap(rect(), coverBg);
    } else {
        p.fillRect(rect(), UiTheme::Parchment);
    }

    const QPixmap cleanBg = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/background.jpeg"), false, 1920);
    if (!cleanBg.isNull()) {
        const qreal rimFrac = 0.048;
        const int srcRimH = static_cast<int>(cleanBg.height() * rimFrac);
        const int dstRimH = static_cast<int>(h * rimFrac);
        p.drawPixmap(QRect(0, 0, width(), dstRimH),
                     cleanBg,
                     QRect(0, 0, cleanBg.width(), srcRimH));
    }

    const qreal leftCenterX = w * 0.265;

    // 2. Top-left Cairo University & FCAI Logo Bubble
    const QPixmap logosPm = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/Icons/logos.png"), true, 1400);
    if (!logosPm.isNull()) {
        QSizeF sz(logosPm.size());
        sz.scale(w * 0.365, h * 0.115, Qt::KeepAspectRatio);
        const QRectF logoR(leftCenterX - sz.width() * 0.5, h * 0.118, sz.width(), sz.height());
        p.drawPixmap(logoR.toRect(), logosPm);
    }

    // 3. Cover Title Banner ("Tic-Tac-Toe Games / CS213 - OOP Programming")
    const QPixmap titlePm = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/Icons/cover-title.webp"), true, 1400);
    if (!titlePm.isNull()) {
        QSizeF sz(titlePm.size());
        sz.scale(w * 0.425, h * 0.235, Qt::KeepAspectRatio);
        const QRectF titleR(leftCenterX - sz.width() * 0.5, h * 0.248, sz.width(), sz.height());
        p.drawPixmap(titleR.toRect(), titlePm);
    }

    // Helper for warm cream parchment card with soft shadow & wood trim
    auto drawCreamCard = [&](const QRectF& cardRect, qreal radius) {
        p.save();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x5B, 0x2F, 0x13, 38));
        p.drawRoundedRect(cardRect.translated(0.0, 4.0), radius, radius);

        QLinearGradient grad(cardRect.topLeft(), cardRect.bottomLeft());
        grad.setColorAt(0.0, QColor(0xFD, 0xF0, 0xDA));
        grad.setColorAt(1.0, QColor(0xF7, 0xE2, 0xC4));
        p.setPen(QPen(QColor(0xD4, 0xAF, 0x82), 1.6));
        p.setBrush(grad);
        p.drawRoundedRect(cardRect, radius, radius);
        p.restore();
    };

    // 4. Roster Card (4 Team Members)
    const QRectF rosterCard(w * 0.056, h * 0.494, w * 0.418, h * 0.228);
    drawCreamCard(rosterCard, std::max(10.0, h * 0.020));

    const qreal padX = rosterCard.width() * 0.045;
    const qreal rowH = rosterCard.height() / 4.0;
    const int rosterPx = std::clamp(static_cast<int>(rowH * 0.39), 11, 20);
    const QFont rosterNumFont = UiTheme::uiFont(rosterPx, QFont::ExtraBold);
    const QFont rosterTextFont = UiTheme::uiFont(rosterPx, QFont::Bold);

    for (int i = 0; i < 4; ++i) {
        const qreal ry = rosterCard.top() + i * rowH;
        if (i > 0) {
            p.save();
            p.setPen(QPen(QColor(0xE0, 0xC4, 0x9C), 1.2));
            p.drawLine(QPointF(rosterCard.left() + padX * 0.7, ry),
                       QPointF(rosterCard.right() - padX * 0.7, ry));
            p.restore();
        }

        const QRectF rowR(rosterCard.left() + padX, ry, rosterCard.width() - 2.0 * padX, rowH);
        const qreal numW = rowR.width() * 0.095;
        const QRectF numR(rowR.left(), rowR.top(), numW, rowR.height());
        const QRectF nameR(rowR.left() + numW, rowR.top(), rowR.width() * 0.63, rowR.height());
        const QRectF idR(rowR.left() + rowR.width() * 0.72, rowR.top(), rowR.width() * 0.28, rowR.height());

        p.save();
        p.setFont(rosterNumFont);
        p.setPen(QColor(0x9C, 0x5C, 0x2B));
        p.drawText(numR, Qt::AlignLeft | Qt::AlignVCenter, QString::fromLatin1(kRoster[i].num));

        p.setFont(rosterTextFont);
        p.setPen(QColor(0x4E, 0x28, 0x0E));
        p.drawText(nameR, Qt::AlignLeft | Qt::AlignVCenter, QString::fromLatin1(kRoster[i].name));

        p.setFont(rosterNumFont);
        p.drawText(idR, Qt::AlignRight | Qt::AlignVCenter, QString::fromLatin1(kRoster[i].id));
        p.restore();
    }

    // 5. Metadata Pill Card (Section | TA | Supervised by | Academic Year)
    const QRectF metaCard(w * 0.056, h * 0.740, w * 0.418, h * 0.084);
    drawCreamCard(metaCard, std::max(10.0, h * 0.018));

    struct MetaCol {
        const char* label;
        const char* value;
        qreal weight;
    };
    static constexpr MetaCol kMeta[4] = {
        {"Section:", "20", 1.00},
        {"TA:", "Mahetab", 1.25},
        {"Supervised by:", "Dr. Mohammad El-Ramly", 2.65},
        {"Academic Year:", "2026", 1.55}
    };
    const qreal totalWeight = 1.00 + 1.25 + 2.65 + 1.55;
    const int labelPx = std::clamp(static_cast<int>(metaCard.height() * 0.205), 9, 14);
    const int valPx = std::clamp(static_cast<int>(metaCard.height() * 0.245), 10, 17);
    const QFont metaLblFont = UiTheme::uiFont(labelPx, QFont::DemiBold);
    const QFont metaValFont = UiTheme::uiFont(valPx, QFont::ExtraBold);

    qreal colX = metaCard.left() + 6.0;
    const qreal usableMetaW = metaCard.width() - 12.0;
    for (int i = 0; i < 4; ++i) {
        const qreal colW = usableMetaW * (kMeta[i].weight / totalWeight);
        if (i > 0) {
            p.save();
            p.setPen(QPen(QColor(0xD8, 0xB8, 0x8F), 1.2));
            p.drawLine(QPointF(colX, metaCard.top() + metaCard.height() * 0.22),
                       QPointF(colX, metaCard.bottom() - metaCard.height() * 0.22));
            p.restore();
        }
        const QRectF topR(colX + 3.0, metaCard.top() + metaCard.height() * 0.14, colW - 6.0, metaCard.height() * 0.34);
        const QRectF botR(colX + 3.0, metaCard.top() + metaCard.height() * 0.48, colW - 6.0, metaCard.height() * 0.38);

        p.save();
        p.setFont(metaLblFont);
        p.setPen(QColor(0x7C, 0x4A, 0x24));
        p.drawText(topR, Qt::AlignCenter, QString::fromLatin1(kMeta[i].label));

        p.setFont(metaValFont);
        p.setPen(QColor(0x4E, 0x28, 0x0E));
        p.drawText(botR, Qt::AlignCenter, QString::fromLatin1(kMeta[i].value));
        p.restore();

        colX += colW;
    }

    // 6. Right Column: Empty 3x3 Wooden Board & Live AI-vs-Random Pieces + Falling Physics
    const QRectF bRect = boardDrawRect();
    const QPixmap boardPm = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/Boards/classic.webp"), false, 1400);
    if (!boardPm.isNull()) {
        p.drawPixmap(bRect.toRect(), boardPm);
    }

    const GameInfo& classicInfo = allGames().last();
    const QPointF opticalOffset(0.0025 * bRect.width(), 0.0025 * bRect.height());
    const QPixmap xPm = AssetLoader::instance().loadPixmap(QStringLiteral(":/assets/images/Icons/X-piece.webp"), true, 512);
    const QPixmap oPm = AssetLoader::instance().loadPixmap(QStringLiteral(":/assets/images/Icons/O-piece.webp"), true, 512);

    auto drawPieceCentered = [&](const QPointF& center, const QSizeF& tileSz, char sym, qreal angleDeg, qreal opacity) {
        const QPixmap& pm = (sym == 'X') ? xPm : oPm;
        if (pm.isNull() || opacity <= 0.001) {
            return;
        }
        QSizeF sz(pm.size());
        sz.scale(tileSz.width() * 0.74, tileSz.height() * 0.74, Qt::KeepAspectRatio);

        p.save();
        p.setOpacity(opacity);
        p.translate(center);
        if (std::abs(angleDeg) > 0.01) {
            p.rotate(angleDeg);
        }
        p.drawPixmap(QRectF(-sz.width() * 0.5, -sz.height() * 0.5, sz.width(), sz.height()).toRect(), pm);
        p.restore();
    };

    if (m_phase == DemoPhase::Falling) {
        for (const FallingPiece& fp : m_fallingPieces) {
            const QRectF cellR = classicInfo.cellRect(bRect, fp.row, fp.col).translated(opticalOffset);
            const qreal fallDist = (h - cellR.center().y()) + cellR.height() * 1.4;
            const QPointF curCenter(cellR.center().x(),
                                    cellR.center().y() + fallDist * m_fallEasedProgress);
            const qreal curAngle = fp.targetAngleDeg * m_fallRawProgress;
            const qreal opacity = (m_fallRawProgress < 0.70)
                                      ? 1.0
                                      : std::max(0.0, 1.0 - (m_fallRawProgress - 0.70) / 0.30);
            drawPieceCentered(curCenter, cellR.size(), fp.symbol, curAngle, opacity);
        }
    } else if (m_demo->board) {
        // Highlight winning cells immediately with warm radiant golden-amber glow (+2px right & down at 100vw)
        if (!m_winningCells.isEmpty()) {
            const qreal glowShift = 2.0 * (w / 1280.0);
            const QPixmap glowPm = AssetLoader::instance().loadPixmap(
                QStringLiteral(":/assets/images/Icons/glowing-tile.webp"), true, 512);
            p.save();
            for (const QPoint& pt : m_winningCells) {
                const QRectF cellR = classicInfo.cellRect(bRect, pt.x(), pt.y());
                if (!glowPm.isNull()) {
                    // Compensate for the 6.6% outer aura padding in trimmed glowing-tile.webp
                    const QRectF glowR = cellR.adjusted(-cellR.width() * 0.066,
                                                        -cellR.height() * 0.066,
                                                        cellR.width() * 0.066,
                                                        cellR.height() * 0.066)
                                             .translated(glowShift, glowShift);
                    p.setOpacity(0.92);
                    p.drawPixmap(glowR.toRect(), glowPm);
                } else {
                    const qreal rad = std::min(cellR.width(), cellR.height()) * 0.12;
                    p.setPen(QPen(QColor(0xF6, 0xC4, 0x53, 210), 3.0));
                    p.setBrush(QColor(255, 244, 200, 72));
                    p.drawRoundedRect(cellR.adjusted(2.0, 2.0, -2.0, -2.0).translated(glowShift, glowShift), rad, rad);
                }
            }
            p.restore();
        }

        const auto& g = m_demo->board->get_board_matrix();
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                const char sym = g[r][c];
                if (sym == 'X' || sym == 'O') {
                    const QRectF cellR = classicInfo.cellRect(bRect, r, c).translated(opticalOffset);
                    drawPieceCentered(cellR.center(), cellR.size(), sym, 0.0, 1.0);
                }
            }
        }
    }
}
