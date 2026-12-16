#include "GameBoardWidget.h"
#include "AssetLoader.h"
#include "GameSession.h"
#include "ScoreTracker.h"
#include "SoundManager.h"
#include "WoodenWidgets.h"

#include <QDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPoint>
#include <QPushButton>
#include <QResizeEvent>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

// Generates a 128x128 alpha-feathered rounded-square sprite:
// Inner 50% has uniform baseColor alpha; outer 25% of each side fades smoothly to 0.
QImage makeFeatheredSquareSprite(const QColor& baseColor) {
    constexpr int kSize = 128;
    QImage sprite(kSize, kSize, QImage::Format_ARGB32_Premultiplied);
    sprite.fill(Qt::transparent);

    const int baseR = baseColor.red();
    const int baseG = baseColor.green();
    const int baseB = baseColor.blue();
    const int maxA = baseColor.alpha();

    for (int y = 0; y < kSize; ++y) {
        const qreal ny = (y + 0.5) / kSize;
        const qreal dy = std::abs(2.0 * ny - 1.0);
        QRgb* rowPtr = reinterpret_cast<QRgb*>(sprite.scanLine(y));
        for (int x = 0; x < kSize; ++x) {
            const qreal nx = (x + 0.5) / kSize;
            const qreal dx = std::abs(2.0 * nx - 1.0);

            const qreal ox = std::max(0.0, dx - 0.5) * 2.0;
            const qreal oy = std::max(0.0, dy - 0.5) * 2.0;
            const qreal edgeDist = std::min(1.0, std::sqrt(ox * ox + oy * oy));

            const qreal factor = (edgeDist <= 0.0)
                                     ? 1.0
                                     : (1.0 - edgeDist * edgeDist * (3.0 - 2.0 * edgeDist));
            const int alpha = static_cast<int>(std::round(maxA * factor));
            if (alpha > 0) {
                const int r = (baseR * alpha + 127) / 255;
                const int g = (baseG * alpha + 127) / 255;
                const int b = (baseB * alpha + 127) / 255;
                rowPtr[x] = qRgba(r, g, b, alpha);
            } else {
                rowPtr[x] = 0;
            }
        }
    }
    return sprite;
}

const QImage& featheredSquareHoverSprite() {
    static const QImage s_sprite = makeFeatheredSquareSprite(QColor(255, 244, 200, 105));
    return s_sprite;
}

const QImage& featheredSquareDarkShadeSprite() {
    // Slightly lighter warm caramel-brown shade (#C47E44) with soft feathered edges
    static const QImage s_sprite = makeFeatheredSquareSprite(QColor(196, 126, 68, 105));
    return s_sprite;
}

class GameHudTitleWidget : public QWidget {
public:
    explicit GameHudTitleWidget(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

    void setGameAndStatus(const QString& title, const QString& statusLabel) {
        m_title = title;
        m_statusLabel = statusLabel;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const qreal w = width();
        const qreal h = height();

        const QPixmap mainBanner = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/main-title-banner.webp"), true, 1280);
        const QPixmap sloganBanner = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/slogan-banner.webp"), true, 1024);

        const qreal mainW = std::min(w * 0.90, h * 4.5);
        const qreal mainH = h * 0.72;
        const QRectF mainRect((w - mainW) * 0.5, h * 0.015, mainW, mainH);
        if (!mainBanner.isNull()) {
            UiTheme::drawHorizontalThreeSlice(p, mainRect, mainBanner, 0.15);
        }

        const QRectF titleRect = mainRect.adjusted(mainRect.width() * 0.08,
                                                   mainRect.height() * 0.04,
                                                   -mainRect.width() * 0.08,
                                                   -mainRect.height() * 0.27);
        const int titlePx = std::max(20, static_cast<int>(mainRect.height() * 0.48));
        UiTheme::drawArchedOutlinedText(p,
                                        titleRect,
                                        m_title,
                                        UiTheme::displayFont(titlePx),
                                        UiTheme::CreamText,
                                        QColor(0x5A, 0x2C, 0x0E),
                                        std::max(1.6, titlePx * 0.055),
                                        mainRect.height() * 0.060,
                                        QPointF(0.0, 2.5));

        const qreal sloganW = mainW * 0.60;
        const qreal sloganH = h * 0.36;
        const QRectF sloganRect((w - sloganW) * 0.5,
                                mainRect.bottom() - sloganH * 0.44,
                                sloganW,
                                sloganH);
        if (!sloganBanner.isNull()) {
            UiTheme::drawHorizontalThreeSlice(p, sloganRect, sloganBanner, 0.24);
        }

        const QRectF modeRect = sloganRect.adjusted(sloganRect.width() * 0.14,
                                                    -sloganRect.height() * 0.03,
                                                    -sloganRect.width() * 0.14,
                                                    -sloganRect.height() * 0.34);
        const int modePx = std::max(12, static_cast<int>(sloganRect.height() * 0.37));
        UiTheme::drawArchedShadowedText(p,
                                        modeRect,
                                        m_statusLabel,
                                        UiTheme::uiFont(modePx, QFont::ExtraBold),
                                        QColor(0x4E, 0x27, 0x0D),
                                        QColor(0xFF, 0xF3, 0xDF, 140),
                                        sloganRect.height() * 0.055,
                                        QPointF(0.0, 1.0));
    }

private:
    QString m_title;
    QString m_statusLabel;
};

class EndMatchDialog : public QDialog {
public:
    enum class Outcome {
        Dismiss,
        PlayAgain,
        BackToMenu
    };

    EndMatchDialog(const QString& title,
                   const QString& subtitle,
                   bool showTrophy,
                   QWidget* parent = nullptr)
        : QDialog(parent) {
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setModal(true);
        setFixedSize(560, 355);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(60, 46, 60, 48);
        root->setSpacing(10);

        // Top bar with top-right circular wooden X close button
        auto* topRow = new QHBoxLayout();
        topRow->setContentsMargins(0, 0, 0, 0);
        topRow->addStretch(1);

        auto* closeBtn = new WoodenIconButton(
            QStringLiteral(":/assets/images/Icons/close.webp"),
            WoodenIconButton::CustomIcon::None,
            this);
        closeBtn->setFixedSize(40, 40);
        closeBtn->setToolTip(QStringLiteral("Inspect Board"));
        connect(closeBtn, &QAbstractButton::clicked, this, [this]() {
            m_outcome = Outcome::Dismiss;
            reject();
        });
        topRow->addWidget(closeBtn);
        root->addLayout(topRow);

        if (showTrophy) {
            auto* trophyLbl = new QLabel(this);
            trophyLbl->setAlignment(Qt::AlignCenter);
            trophyLbl->setAttribute(Qt::WA_TranslucentBackground);
            const QPixmap trophyPm = AssetLoader::instance().loadPixmap(
                QStringLiteral(":/assets/images/Icons/trophy.webp"), true, 256);
            if (!trophyPm.isNull()) {
                trophyLbl->setPixmap(trophyPm.scaled(68, 68, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
            root->addWidget(trophyLbl);
        } else {
            root->addSpacing(8);
        }

        auto* titleLbl = new QLabel(title, this);
        titleLbl->setAlignment(Qt::AlignCenter);
        titleLbl->setWordWrap(true);
        titleLbl->setFont(UiTheme::displayFont(27));
        titleLbl->setStyleSheet(QStringLiteral("color: #5A3114; background: transparent;"));
        root->addWidget(titleLbl);

        auto* subLbl = new QLabel(subtitle, this);
        subLbl->setAlignment(Qt::AlignCenter);
        subLbl->setWordWrap(true);
        subLbl->setFont(UiTheme::uiFont(15, QFont::DemiBold));
        subLbl->setStyleSheet(QStringLiteral("color: #6E3818; background: transparent;"));
        root->addWidget(subLbl);

        root->addStretch(1);

        auto* btnRow = new QHBoxLayout();
        btnRow->setSpacing(16);

        auto* playAgainBtn = new WoodenBannerButton(
            QStringLiteral(":/assets/images/Icons/footer-banner.webp"),
            QStringLiteral("Play Again"),
            true,
            this);
        playAgainBtn->setStretchBanner(true);
        playAgainBtn->setFixedSize(202, 50);
        playAgainBtn->setFixedFontPx(18);
        connect(playAgainBtn, &QAbstractButton::clicked, this, [this]() {
            m_outcome = Outcome::PlayAgain;
            accept();
        });

        auto* menuBtn = new WoodenBannerButton(
            QStringLiteral(":/assets/images/Icons/game-title-banner.webp"),
            QStringLiteral("Back to Menu"),
            true,
            this);
        menuBtn->setStretchBanner(true);
        menuBtn->setFixedSize(202, 50);
        menuBtn->setFixedFontPx(18); // Exact same font size as Play Again
        connect(menuBtn, &QAbstractButton::clicked, this, [this]() {
            m_outcome = Outcome::BackToMenu;
            accept();
        });

        btnRow->addWidget(playAgainBtn);
        btnRow->addWidget(menuBtn);
        root->addLayout(btnRow);
    }

    Outcome outcome() const { return m_outcome; }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const QPixmap panel = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/board.webp"), true, 1280);
        if (!panel.isNull()) {
            p.drawPixmap(rect(), panel);
        } else {
            p.setPen(QPen(UiTheme::DarkWood, 6.0));
            p.setBrush(UiTheme::Parchment);
            p.drawRoundedRect(rect().adjusted(6, 6, -6, -6), 20, 20);
        }
    }

    void keyPressEvent(QKeyEvent* event) override {
        if (event->key() == Qt::Key_Escape) {
            m_outcome = Outcome::Dismiss;
            reject();
            return;
        }
        QDialog::keyPressEvent(event);
    }

    void showEvent(QShowEvent* event) override {
        QDialog::showEvent(event);
        if (m_appearedOnce) {
            return;
        }
        m_appearedOnce = true;

        const QPoint endPos = pos();
        const QPoint startPos = endPos + QPoint(0, 14);
        setWindowOpacity(0.0);
        move(startPos);

        auto* fadeAnim = new QVariantAnimation(this);
        fadeAnim->setDuration(240);
        fadeAnim->setStartValue(0.0);
        fadeAnim->setEndValue(1.0);
        fadeAnim->setEasingCurve(QEasingCurve::OutCubic);
        connect(fadeAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            setWindowOpacity(v.toReal());
        });
        fadeAnim->start(QAbstractAnimation::DeleteWhenStopped);

        auto* slideAnim = new QVariantAnimation(this);
        slideAnim->setDuration(240);
        slideAnim->setStartValue(startPos);
        slideAnim->setEndValue(endPos);
        slideAnim->setEasingCurve(QEasingCurve::OutCubic);
        connect(slideAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            move(v.toPoint());
        });
        slideAnim->start(QAbstractAnimation::DeleteWhenStopped);
    }

private:
    Outcome m_outcome = Outcome::Dismiss;
    bool m_appearedOnce = false;
};

class WordLetterPickerOverlay : public QWidget {
public:
    explicit WordLetterPickerOverlay(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TranslucentBackground);
        hide();

        auto* panel = new QWidget(this);
        panel->setObjectName(QStringLiteral("wordPickerPanel"));
        panel->setStyleSheet(QStringLiteral(
            "#wordPickerPanel {"
            "  background-color: #F9E4C8;"
            "  border: 3px solid #6E3818;"
            "  border-radius: 16px;"
            "}"
        ));

        auto* outer = new QVBoxLayout(this);
        outer->setContentsMargins(0, 0, 0, 0);
        outer->addWidget(panel, 0, Qt::AlignCenter);

        auto* vlay = new QVBoxLayout(panel);
        vlay->setContentsMargins(16, 12, 16, 14);
        vlay->setSpacing(8);

        auto* title = new QLabel(QStringLiteral("Choose Letter (or type A–Z)"), panel);
        title->setAlignment(Qt::AlignCenter);
        title->setFont(UiTheme::uiFont(15, QFont::Bold));
        title->setStyleSheet(QStringLiteral("color: #5A3114; background: transparent;"));
        vlay->addWidget(title);

        auto* grid = new QGridLayout();
        grid->setSpacing(5);
        for (int i = 0; i < 26; ++i) {
            const char ch = static_cast<char>('A' + i);
            auto* btn = new QPushButton(QString(QChar(ch)), panel);
            btn->setFixedSize(38, 38);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setFont(UiTheme::displayFont(17));
            btn->setStyleSheet(QStringLiteral(
                "QPushButton {"
                "  background-color: #FBE8CE;"
                "  color: #5A3114;"
                "  border: 2px solid #9B5A2C;"
                "  border-radius: 8px;"
                "}"
                "QPushButton:hover {"
                "  background-color: #FFECC2;"
                "  border: 2px solid #E29B3B;"
                "}"
                "QPushButton:pressed {"
                "  background-color: #E8C794;"
                "}"
            ));
            connect(btn, &QPushButton::clicked, this, [this, ch]() {
                if (m_onPick) m_onPick(ch);
            });
            grid->addWidget(btn, i / 9, i % 9);
        }
        vlay->addLayout(grid);
    }

    void setPickCallback(std::function<void(char)> cb) { m_onPick = std::move(cb); }
    void setCancelCallback(std::function<void()> cb) { m_onCancel = std::move(cb); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor(0x1E, 0x0E, 0x04, 110));
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (auto* panel = findChild<QWidget*>(QStringLiteral("wordPickerPanel"))) {
            if (!panel->geometry().contains(event->pos())) {
                if (m_onCancel) m_onCancel();
                event->accept();
                return;
            }
        }
        QWidget::mousePressEvent(event);
    }

private:
    std::function<void(char)> m_onPick;
    std::function<void()> m_onCancel;
};

class BoardCanvasWidget : public QWidget {
    Q_OBJECT
public:
    static constexpr bool kDebugDrawGrid = false;

    explicit BoardCanvasWidget(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TranslucentBackground);
        setMouseTracking(true);

        m_dropAnim = new QVariantAnimation(this);
        m_dropAnim->setDuration(540);
        m_dropAnim->setStartValue(0.0);
        m_dropAnim->setEndValue(1.0);
        m_dropAnim->setEasingCurve(QEasingCurve::OutBounce);
        connect(m_dropAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& val) {
            m_dropProgress = val.toReal();
            update();
        });
        connect(m_dropAnim, &QVariantAnimation::finished, this, [this]() {
            m_animatingDrop = false;
            m_dropTargetRow = -1;
            m_dropCol = -1;
            auto cb = std::move(m_dropFinishedCb);
            m_dropFinishedCb = nullptr;
            update();
            if (cb) {
                cb();
            }
        });
    }

    void setBoardState(const GameInfo& game,
                       const std::vector<std::vector<QString>>& displayTokens,
                       const std::vector<std::vector<QString>>& underlyingTokens,
                       bool interactiveTurn,
                       int fourInRowTargetRow = -1,
                       QPoint glimpseCell = QPoint(-1, -1),
                       QPoint selectedOrigin = QPoint(-1, -1),
                       const QVector<QPoint>& validDestinations = {},
                       QPoint pendingTargetCell = QPoint(-1, -1)) {
        m_game = game;
        m_displayTokens = displayTokens;
        m_underlyingTokens = underlyingTokens;
        m_interactiveTurn = interactiveTurn;
        m_glimpseCell = glimpseCell;
        m_selectedOrigin = selectedOrigin;
        m_validDestinations = validDestinations;
        m_pendingTargetCell = pendingTargetCell;
        Q_UNUSED(fourInRowTargetRow);
        updateCursorForHover();
        update();
    }

    void startConnect4DropAnimation(int targetRow,
                                    int col,
                                    const QString& token,
                                    std::function<void()> onFinished) {
        m_dropAnim->stop();
        m_dropTargetRow = targetRow;
        m_dropCol = col;
        m_dropToken = token;
        m_dropProgress = 0.0;
        m_animatingDrop = true;
        m_dropFinishedCb = std::move(onFinished);
        updateCursorForHover();
        m_dropAnim->start();
    }

    void cancelDropAnimation() {
        m_dropFinishedCb = nullptr;
        if (m_dropAnim && m_dropAnim->state() != QAbstractAnimation::Stopped) {
            m_dropAnim->stop();
        }
        m_animatingDrop = false;
        m_dropTargetRow = -1;
        m_dropCol = -1;
        m_dropToken.clear();
        update();
    }

    bool isAnimatingDrop() const { return m_animatingDrop; }

    void setGlimpseCell(QPoint cell) {
        m_glimpseCell = cell;
        update();
    }

    void setWinningCells(const QVector<QPoint>& cells) {
        if (m_winningCells != cells) {
            m_winningCells = cells;
            update();
        }
    }

    void setFourInRowDropLookup(std::function<int(int)> fn) {
        m_fourInRowDropFn = std::move(fn);
    }

    void clearHover() {
        m_hoveredCell = QPoint(-1, -1);
        m_pressedCell = QPoint(-1, -1);
        setCursor(Qt::ArrowCursor);
        update();
    }

signals:
    void cellClicked(int row, int col);

protected:
    void leaveEvent(QEvent* event) override {
        m_hoveredCell = QPoint(-1, -1);
        m_pressedCell = QPoint(-1, -1);
        setCursor(Qt::ArrowCursor);
        update();
        QWidget::leaveEvent(event);
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        const QPoint cell = hitTestCell(event->pos());
        if (cell != m_hoveredCell) {
            m_hoveredCell = cell;
            updateCursorForHover();
            update();
        }
        QWidget::mouseMoveEvent(event);
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && !m_animatingDrop) {
            const QPoint cell = hitTestCell(event->pos());
            if (cell.x() >= 0 && isCellPressable(cell.x(), cell.y())) {
                m_pressedCell = (m_game.id == GameId::FourInARow && m_fourInRowDropFn)
                                    ? QPoint(m_fourInRowDropFn(cell.y()), cell.y())
                                    : cell;
                update();
            }
        }
        QWidget::mousePressEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        const QPoint wasPressedCell = m_pressedCell;
        m_pressedCell = QPoint(-1, -1);
        update();
        Q_UNUSED(wasPressedCell);

        if (event->button() == Qt::LeftButton && !m_animatingDrop) {
            const QPoint cell = hitTestCell(event->pos());
            if (cell.x() >= 0) {
                emit cellClicked(cell.x(), cell.y());
            }
        }
        QWidget::mouseReleaseEvent(event);
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const QPixmap boardPm = AssetLoader::instance().loadPixmap(m_game.boardResource, false, 1400);
        if (boardPm.isNull()) {
            return;
        }

        const QRectF boardRect = computeBoardDrawRect(boardPm.size());
        p.drawPixmap(boardRect.toRect(), boardPm);

        // Sub-pixel optical centering offset (~2px right & ~2px down at 1280x720)
        const QPointF opticalOffset(0.0025 * boardRect.width(), 0.0025 * boardRect.height());

        const QPixmap xPm = AssetLoader::instance().loadPixmap(QStringLiteral(":/assets/images/Icons/X-piece.webp"), true, 512);
        const QPixmap oPm = AssetLoader::instance().loadPixmap(QStringLiteral(":/assets/images/Icons/O-piece.webp"), true, 512);
        const QPixmap rockPm = AssetLoader::instance().loadPixmap(QStringLiteral(":/assets/images/Icons/rock.webp"), true, 512);
        const QPixmap memPm = AssetLoader::instance().loadPixmap(QStringLiteral(":/assets/images/Icons/memory.webp"), true, 512);

        // For Four-in-a-row, determine hovered column & lowest drop row
        int connect4HoverCol = -1;
        int connect4DropRow = -1;
        if (m_game.id == GameId::FourInARow && m_interactiveTurn && m_hoveredCell.y() >= 0) {
            connect4HoverCol = m_hoveredCell.y();
            if (m_fourInRowDropFn) {
                connect4DropRow = m_fourInRowDropFn(connect4HoverCol);
            }
        }

        // Full-column highlight wash for Four-in-a-row (hover light wash + press/focus brown wash)
        if (connect4HoverCol >= 0 && connect4DropRow >= 0) {
            const QRectF topCell = m_game.cellRect(boardRect, 0, connect4HoverCol);
            const QRectF botCell = m_game.cellRect(boardRect, m_game.rows - 1, connect4HoverCol);
            QRectF colRect(topCell.left(), topCell.top(), topCell.width(), botCell.bottom() - topCell.top());
            p.save();
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 244, 200, 38));
            p.drawRoundedRect(colRect, 10.0, 10.0);
            p.restore();
        }
        if (m_game.id == GameId::FourInARow && !m_animatingDrop && m_pressedCell.y() >= 0) {
            const int focusCol = m_pressedCell.y();
            const QRectF topCell = m_game.cellRect(boardRect, 0, focusCol);
            const QRectF botCell = m_game.cellRect(boardRect, m_game.rows - 1, focusCol);
            QRectF colRect(topCell.left(), topCell.top(), topCell.width(), botCell.bottom() - topCell.top());
            p.save();
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(196, 126, 68, 52));
            p.drawRoundedRect(colRect, 10.0, 10.0);
            p.restore();
        }

        const QImage& hoverSprite = featheredSquareHoverSprite();
        const QImage& darkShadeSprite = featheredSquareDarkShadeSprite();
        const QPixmap glowTilePm = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/glowing-tile.webp"), true, 512);

        for (int r = 0; r < m_game.rows; ++r) {
            for (int c = 0; c < m_game.cols; ++c) {
                if (!m_game.isValidCell(r, c)) {
                    continue;
                }

                const QRectF cellR = m_game.cellRect(boardRect, r, c);
                const bool isWinningCell = m_winningCells.contains(QPoint(r, c));
                const bool isHovered = !m_animatingDrop &&
                                       ((m_game.id == GameId::FourInARow)
                                            ? (r == connect4DropRow && c == connect4HoverCol)
                                            : (m_hoveredCell.x() == r && m_hoveredCell.y() == c && isCellHoverable(r, c)));
                const bool isFocused = (m_selectedOrigin == QPoint(r, c)) || (m_pendingTargetCell == QPoint(r, c));
                const bool isPressed = (m_pressedCell == QPoint(r, c));

                // 0. Radiant winning-tile light-up under winning pieces (shifted +2px right, +2px down at 100vw)
                if (isWinningCell) {
                    const qreal winRefW = window() ? static_cast<qreal>(window()->width()) : 1280.0;
                    const qreal glowShift = 2.0 * (winRefW / 1280.0);
                    p.save();
                    if (!glowTilePm.isNull()) {
                        const QRectF glowR = cellR.adjusted(-cellR.width() * 0.066,
                                                            -cellR.height() * 0.066,
                                                            cellR.width() * 0.066,
                                                            cellR.height() * 0.066)
                                                 .translated(glowShift, glowShift);
                        p.setOpacity(0.95);
                        p.drawPixmap(glowR.toRect(), glowTilePm);
                    } else {
                        const qreal rad = std::min(cellR.width(), cellR.height()) * 0.14;
                        p.setPen(QPen(UiTheme::GoldGlow, 3.6));
                        p.setBrush(QColor(255, 240, 170, 95));
                        p.drawRoundedRect(cellR.adjusted(1.5, 1.5, -1.5, -1.5).translated(glowShift, glowShift), rad, rad);
                    }
                    p.restore();
                }

                // 1. Feathered-edge square dark-brown shade on press/focus, warm light on hover
                const bool isColumnFocused = (m_game.id == GameId::FourInARow && !m_animatingDrop &&
                                              m_pressedCell.y() == c && m_pressedCell.y() >= 0);
                if (isPressed || isFocused || isColumnFocused) {
                    const QRectF shadeRect = cellR.adjusted(-cellR.width() * 0.06,
                                                            -cellR.height() * 0.06,
                                                            cellR.width() * 0.06,
                                                            cellR.height() * 0.06);
                    p.drawImage(shadeRect, darkShadeSprite);
                } else if (isHovered && !isWinningCell) {
                    const QRectF hoverRect = cellR.adjusted(-cellR.width() * 0.06,
                                                            -cellR.height() * 0.06,
                                                            cellR.width() * 0.06,
                                                            cellR.height() * 0.06);
                    p.drawImage(hoverRect, hoverSprite);
                }

                // 2. 4x4 valid destination hints & source selection focus rim
                const bool isValidDest = m_validDestinations.contains(QPoint(r, c));
                if (isValidDest) {
                    p.save();
                    const qreal rad = std::min(cellR.width(), cellR.height()) * 0.14;
                    p.setPen(QPen(QColor(0xF6, 0xC4, 0x53, 185), 2.5, Qt::DashLine));
                    p.setBrush(QColor(255, 244, 200, 55));
                    p.drawRoundedRect(cellR.adjusted(3, 3, -3, -3), rad, rad);
                    p.restore();
                }

                if (isFocused) {
                    p.save();
                    const qreal rad = std::min(cellR.width(), cellR.height()) * 0.14;
                    p.setPen(QPen(UiTheme::GoldGlow, 3.4));
                    p.setBrush(Qt::NoBrush);
                    p.drawRoundedRect(cellR.adjusted(1.5, 1.5, -1.5, -1.5), rad, rad);
                    p.restore();
                }

                // 3. Piece / Symbol / Tile rendering (optically centered)
                if (m_animatingDrop && m_game.id == GameId::FourInARow &&
                    r == m_dropTargetRow && c == m_dropCol) {
                    if constexpr (kDebugDrawGrid) {
                        p.save();
                        p.setPen(QPen(Qt::red, 1.5));
                        p.setBrush(Qt::NoBrush);
                        p.drawRect(cellR);
                        p.restore();
                    }
                    continue;
                }

                QString tok = cellDisplayToken(r, c);
                if (tok == QStringLiteral("?") && m_glimpseCell == QPoint(r, c)) {
                    const QString realTok = cellUnderlyingToken(r, c);
                    if (!realTok.isEmpty()) {
                        tok = realTok;
                    }
                }

                const QRectF pieceCellR = cellR.translated(opticalOffset);
                if (tok == QStringLiteral("X") || tok == QStringLiteral("x")) {
                    drawCenteredPixmap(p, pieceCellR, xPm, 0.74);
                } else if (tok == QStringLiteral("O") || tok == QStringLiteral("o")) {
                    drawCenteredPixmap(p, pieceCellR, oPm, 0.74);
                } else if (tok == QStringLiteral("#")) {
                    drawCenteredPixmap(p, pieceCellR, rockPm, 0.76);
                } else if (tok == QStringLiteral("?")) {
                    drawCenteredPixmap(p, pieceCellR, memPm, 0.96);
                } else if (!tok.isEmpty()) {
                    // Carved wooden letter ('S','U','A'..'Z') or digit ('1'..'9')
                    const int px = std::max(14, static_cast<int>(std::min(pieceCellR.width(), pieceCellR.height()) * 0.62));
                    UiTheme::drawShadowedText(p,
                                              pieceCellR,
                                              tok,
                                              UiTheme::displayFont(px),
                                              UiTheme::EngravedText,
                                              QColor(0xFF, 0xF3, 0xDF, 145),
                                              QPointF(0.0, 1.5));
                }

                if constexpr (kDebugDrawGrid) {
                    p.save();
                    p.setPen(QPen(Qt::red, 1.5));
                    p.setBrush(Qt::NoBrush);
                    p.drawRect(cellR);
                    p.restore();
                }
            }
        }

        // 4. Falling Connect-4 token animation layer
        if (m_animatingDrop && m_game.id == GameId::FourInARow &&
            m_dropTargetRow >= 0 && m_dropTargetRow < m_game.rows &&
            m_dropCol >= 0 && m_dropCol < m_game.cols) {
            const QRectF topCell = m_game.cellRect(boardRect, 0, m_dropCol).translated(opticalOffset);
            const QRectF targetCell = m_game.cellRect(boardRect, m_dropTargetRow, m_dropCol).translated(opticalOffset);
            const qreal startY = topCell.center().y() - topCell.height() * 1.15;
            const qreal endY = targetCell.center().y();
            const qreal curY = startY + (endY - startY) * m_dropProgress;
            const QRectF animCell(targetCell.left(),
                                  curY - targetCell.height() * 0.5,
                                  targetCell.width(),
                                  targetCell.height());
            const QPixmap& pm = (m_dropToken == QStringLiteral("O") || m_dropToken == QStringLiteral("o"))
                                    ? oPm
                                    : xPm;
            drawCenteredPixmap(p, animCell, pm, 0.74);
        }
    }

private:
    static void drawCenteredPixmap(QPainter& p, const QRectF& cellR, const QPixmap& pm, qreal ratio) {
        if (pm.isNull()) {
            return;
        }
        QSizeF sz(pm.size());
        sz.scale(cellR.width() * ratio, cellR.height() * ratio, Qt::KeepAspectRatio);
        const QRectF drawR(cellR.center().x() - sz.width() * 0.5,
                           cellR.center().y() - sz.height() * 0.5,
                           sz.width(),
                           sz.height());
        p.drawPixmap(drawR.toRect(), pm);
    }

    QString cellDisplayToken(int r, int c) const {
        if (r >= 0 && r < static_cast<int>(m_displayTokens.size()) &&
            c >= 0 && c < static_cast<int>(m_displayTokens[r].size())) {
            return m_displayTokens[r][c];
        }
        return {};
    }

    QString cellUnderlyingToken(int r, int c) const {
        if (r >= 0 && r < static_cast<int>(m_underlyingTokens.size()) &&
            c >= 0 && c < static_cast<int>(m_underlyingTokens[r].size())) {
            return m_underlyingTokens[r][c];
        }
        return {};
    }

    bool isCellHoverable(int r, int c) const {
        if (!m_interactiveTurn || m_animatingDrop) {
            return false;
        }
        if (m_game.id == GameId::FourByFour) {
            if (m_selectedOrigin.x() >= 0) {
                return m_validDestinations.contains(QPoint(r, c)) || !cellUnderlyingToken(r, c).isEmpty();
            }
            return !cellUnderlyingToken(r, c).isEmpty();
        }
        return cellUnderlyingToken(r, c).isEmpty();
    }

    bool isCellPressable(int r, int c) const {
        if (!m_interactiveTurn || m_animatingDrop) {
            return false;
        }
        if (m_game.id == GameId::FourInARow) {
            return m_fourInRowDropFn && m_fourInRowDropFn(c) >= 0;
        }
        return isCellHoverable(r, c);
    }

    void updateCursorForHover() {
        if (m_hoveredCell.x() >= 0 && m_interactiveTurn && !m_animatingDrop) {
            if (m_game.id == GameId::FourInARow) {
                const bool canDrop = m_fourInRowDropFn && m_fourInRowDropFn(m_hoveredCell.y()) >= 0;
                setCursor(canDrop ? Qt::PointingHandCursor : Qt::ArrowCursor);
                return;
            }
            if (isCellHoverable(m_hoveredCell.x(), m_hoveredCell.y())) {
                setCursor(Qt::PointingHandCursor);
                return;
            }
        }
        setCursor(Qt::ArrowCursor);
    }

    QRectF computeBoardDrawRect(const QSize& imgSize) const {
        const qreal marginX = std::max(28.0, width() * 0.04);
        const qreal marginY = std::max(10.0, height() * 0.02);
        const QRectF avail(marginX, marginY,
                           std::max(40.0, width() - 2.0 * marginX),
                           std::max(40.0, height() - 2.0 * marginY));
        QSizeF sz(imgSize);
        sz.scale(avail.width(), avail.height(), Qt::KeepAspectRatio);
        return QRectF(avail.center().x() - sz.width() * 0.5,
                      avail.center().y() - sz.height() * 0.5,
                      sz.width(),
                      sz.height());
    }

    QPoint hitTestCell(const QPointF& pos) const {
        const QPixmap boardPm = AssetLoader::instance().loadPixmap(m_game.boardResource, false, 1400);
        if (boardPm.isNull()) {
            return QPoint(-1, -1);
        }
        const QRectF boardRect = computeBoardDrawRect(boardPm.size());
        for (int r = 0; r < m_game.rows; ++r) {
            for (int c = 0; c < m_game.cols; ++c) {
                if (!m_game.isValidCell(r, c)) {
                    continue;
                }
                if (m_game.cellRect(boardRect, r, c).contains(pos)) {
                    return QPoint(r, c);
                }
            }
        }
        return QPoint(-1, -1);
    }

    GameInfo m_game = allGames().last();
    std::vector<std::vector<QString>> m_displayTokens;
    std::vector<std::vector<QString>> m_underlyingTokens;
    bool m_interactiveTurn = true;
    QPoint m_glimpseCell{-1, -1};
    QPoint m_selectedOrigin{-1, -1};
    QVector<QPoint> m_validDestinations;
    QPoint m_pendingTargetCell{-1, -1};
    QPoint m_hoveredCell{-1, -1};
    QPoint m_pressedCell{-1, -1};
    QVector<QPoint> m_winningCells;
    std::function<int(int)> m_fourInRowDropFn;

    QVariantAnimation* m_dropAnim = nullptr;
    bool m_animatingDrop = false;
    int m_dropTargetRow = -1;
    int m_dropCol = -1;
    QString m_dropToken;
    qreal m_dropProgress = 0.0;
    std::function<void()> m_dropFinishedCb;
};

} // namespace

GameBoardWidget::GameBoardWidget(QWidget* parent)
    : QWidget(parent),
      m_session(std::make_unique<GameSession>()) {
    setFocusPolicy(Qt::StrongFocus);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 10);
    root->setSpacing(4);

    // Top HUD Bar
    m_hudBar = new QWidget(this);
    m_hudBar->setAttribute(Qt::WA_TranslucentBackground);
    auto* hudLayout = new QHBoxLayout(m_hudBar);
    hudLayout->setContentsMargins(64, 14, 64, 0);
    hudLayout->setSpacing(14);

    m_backBtn = new WoodenIconButton(
        QStringLiteral(":/assets/images/Icons/back.webp"),
        WoodenIconButton::CustomIcon::None,
        m_hudBar);
    m_backBtn->setToolTip(QStringLiteral("Back to Home"));
    connect(m_backBtn, &QAbstractButton::clicked, this, [this]() {
        ++m_sessionGeneration;
        if (auto* c = static_cast<BoardCanvasWidget*>(m_boardCanvas)) {
            c->cancelDropAnimation();
        }
        SoundManager::instance().stopVictoryAfterDelay(3000);
        emit backRequested();
    });

    m_leftBalanceSpacer = new QWidget(m_hudBar);
    m_leftBalanceSpacer->setAttribute(Qt::WA_TranslucentBackground);
    m_leftBalanceSpacer->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_hudTitleWidget = new GameHudTitleWidget(m_hudBar);

    m_undoBtn = new WoodenIconButton(
        QStringLiteral(":/assets/images/Icons/button.webp"),
        WoodenIconButton::CustomIcon::Undo,
        m_hudBar);
    m_undoBtn->setToolTip(QStringLiteral("Undo Move"));
    connect(m_undoBtn, &QAbstractButton::clicked, this, &GameBoardWidget::undoLastMove);

    m_restartBtn = new WoodenIconButton(
        QStringLiteral(":/assets/images/Icons/button.webp"),
        WoodenIconButton::CustomIcon::Restart,
        m_hudBar);
    m_restartBtn->setToolTip(QStringLiteral("Restart Match"));
    connect(m_restartBtn, &QAbstractButton::clicked, this, [this]() {
        SoundManager::instance().stopSfx(SoundManager::Sfx::Victory);
        restartCurrentGame();
    });

    m_settingsBtn = new WoodenIconButton(
        QStringLiteral(":/assets/images/Icons/settings.webp"),
        WoodenIconButton::CustomIcon::None,
        m_hudBar);
    m_settingsBtn->setToolTip(QStringLiteral("Settings"));
    connect(m_settingsBtn, &QAbstractButton::clicked, this, &GameBoardWidget::settingsRequested);

    hudLayout->addStretch(2);
    hudLayout->addWidget(m_backBtn, 0, Qt::AlignVCenter);
    hudLayout->addWidget(m_leftBalanceSpacer, 0, Qt::AlignVCenter);
    hudLayout->addStretch(1);
    hudLayout->addWidget(m_hudTitleWidget, 0, Qt::AlignCenter);
    hudLayout->addStretch(1);
    hudLayout->addWidget(m_undoBtn, 0, Qt::AlignVCenter);
    hudLayout->addWidget(m_restartBtn, 0, Qt::AlignVCenter);
    hudLayout->addWidget(m_settingsBtn, 0, Qt::AlignVCenter);
    hudLayout->addStretch(2);

    root->addWidget(m_hudBar);

    // Center Board Area
    auto* canvas = new BoardCanvasWidget(this);
    canvas->setFourInRowDropLookup([this](int col) {
        return m_session->fourInRowLowestEmpty(col);
    });
    m_boardCanvas = canvas;
    connect(canvas, &BoardCanvasWidget::cellClicked, this, &GameBoardWidget::handleCellClick);
    root->addWidget(m_boardCanvas, 1);

    // Auxiliary selector bar (SUS 'S'/'U' toggle or Numerical 1..9 chips)
    m_auxBar = new QWidget(this);
    m_auxBar->setAttribute(Qt::WA_TranslucentBackground);
    auto* auxLayout = new QHBoxLayout(m_auxBar);
    auxLayout->setContentsMargins(24, 0, 24, 4);
    auxLayout->setSpacing(10);
    auxLayout->addStretch(1);

    // SUS 'S' / 'U' wooden pill toggles (sleek natural proportion)
    for (char ch : {'S', 'U'}) {
        auto* btn = new WoodenBannerButton(
            QStringLiteral(":/assets/images/Icons/game-title-banner.webp"),
            QString(QChar(ch)),
            true,
            m_auxBar);
        btn->setStretchBanner(true);
        btn->setFixedSize(136, 36);
        btn->setFixedFontPx(18);
        connect(btn, &QAbstractButton::clicked, this, [this, ch]() {
            m_susSelectedChar = ch;
            refreshAuxiliaryControls();
        });
        auxLayout->addWidget(btn);
        m_susButtons.append(btn);
    }

    // Numerical 1..9 wooden chip buttons
    for (int num = 1; num <= 9; ++num) {
        auto* chip = new WoodenIconButton(
            QStringLiteral(":/assets/images/Icons/button.webp"),
            WoodenIconButton::CustomIcon::None,
            m_auxBar);
        chip->setFixedSize(46, 46);
        auto* lbl = new QLabel(QString::number(num), chip);
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setFont(UiTheme::displayFont(19));
        lbl->setStyleSheet(QStringLiteral("color: #5A3114; background: transparent;"));
        lbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        lbl->setGeometry(0, 0, 46, 46);

        connect(chip, &QAbstractButton::clicked, this, [this, num]() {
            m_selectedNumber = num;
            refreshAuxiliaryControls();
        });
        auxLayout->addWidget(chip);
        m_numButtons.append(chip);
    }

    auxLayout->addStretch(1);
    m_auxBar->hide();
    root->addWidget(m_auxBar);

    // Word Tic-Tac-Toe A-Z floating letter picker
    auto* picker = new WordLetterPickerOverlay(this);
    picker->setPickCallback([this](char ch) {
        submitWordLetter(ch);
    });
    picker->setCancelCallback([this]() {
        m_pendingWordCell = QPoint(-1, -1);
        m_wordPicker->hide();
        auto* c = static_cast<BoardCanvasWidget*>(m_boardCanvas);
        c->setBoardState(m_game,
                         m_session->displayTokens(),
                         m_session->underlyingTokens(),
                         m_session->isHumanTurn());
    });
    m_wordPicker = picker;

    loadGame(allGames().last(), GameMode::HumanVsHuman);
    updateResponsiveGeometry();
}

GameBoardWidget::~GameBoardWidget() = default;

void GameBoardWidget::loadGame(const GameInfo& game,
                               GameMode mode,
                               const QString& player1Name,
                               const QString& player2Name) {
    m_game = game;
    m_mode = mode;
    m_player1Name = player1Name;
    m_player2Name = player2Name;
    restartCurrentGame();
}

void GameBoardWidget::restartCurrentGame() {
    ++m_sessionGeneration;
    m_scoreRecordedForMatch = false;
    SoundManager::instance().cancelDelayedVictoryStop();

    m_selectedOrigin = QPoint(-1, -1);
    m_pendingWordCell = QPoint(-1, -1);
    if (m_wordPicker) {
        m_wordPicker->hide();
    }

    auto* canvas = static_cast<BoardCanvasWidget*>(m_boardCanvas);
    if (canvas) {
        canvas->cancelDropAnimation();
        canvas->clearHover();
    }

    m_session->startNewGame(m_game, m_mode, m_player1Name, m_player2Name);
    m_susSelectedChar = m_session->currentPlayerSymbolChar();

    if (m_undoBtn) {
        m_undoBtn->setVisible(m_session->isPlayable());
    }
    if (m_restartBtn) {
        m_restartBtn->setVisible(m_session->isPlayable());
    }

    refreshAuxiliaryControls();

    if (canvas) {
        canvas->setWinningCells({});
        canvas->setBoardState(m_game,
                              m_session->displayTokens(),
                              m_session->underlyingTokens(),
                              m_session->isHumanTurn());
    }
    updateHudText();
    updateActionButtonsState();
    setFocus();
}

void GameBoardWidget::playCellForScreenshot(int row, int col) {
    if (!m_session || !m_session->submitHumanMove(row, col)) {
        return;
    }
    auto* canvas = static_cast<BoardCanvasWidget*>(m_boardCanvas);
    if (canvas) {
        canvas->setWinningCells(m_session->winningCells());
        canvas->setBoardState(m_game,
                              m_session->displayTokens(),
                              m_session->underlyingTokens(),
                              m_session->isHumanTurn());
    }
    updateHudText();
    updateActionButtonsState();
}

void GameBoardWidget::updateActionButtonsState() {
    auto* canvas = static_cast<BoardCanvasWidget*>(m_boardCanvas);
    const bool busy = (canvas && canvas->isAnimatingDrop());
    if (m_undoBtn) {
        m_undoBtn->setEnabled(m_session && m_session->canUndo() && !busy);
    }
}

void GameBoardWidget::undoLastMove() {
    if (!m_session || !m_session->canUndo()) {
        return;
    }
    ++m_sessionGeneration;
    m_selectedOrigin = QPoint(-1, -1);
    m_pendingWordCell = QPoint(-1, -1);
    if (m_wordPicker) {
        m_wordPicker->hide();
    }

    auto* canvas = static_cast<BoardCanvasWidget*>(m_boardCanvas);
    if (canvas) {
        canvas->cancelDropAnimation();
        canvas->setGlimpseCell(QPoint(-1, -1));
    }

    if (!m_session->undoLastTurn()) {
        return;
    }

    if (m_game.id == GameId::SUS) {
        m_susSelectedChar = m_session->currentPlayerSymbolChar();
    }
    refreshAuxiliaryControls();
    if (canvas) {
        canvas->setWinningCells({});
        canvas->setBoardState(m_game,
                              m_session->displayTokens(),
                              m_session->underlyingTokens(),
                              m_session->isHumanTurn());
    }
    updateHudText();
    updateActionButtonsState();
    setFocus();
}

void GameBoardWidget::updateHudText() {
    static_cast<GameHudTitleWidget*>(m_hudTitleWidget)
        ->setGameAndStatus(m_game.title, m_session->hudStatusText());
}

void GameBoardWidget::refreshAuxiliaryControls() {
    if (!m_auxBar) {
        return;
    }

    const bool showSus = (m_game.id == GameId::SUS);
    const bool showNum = (m_game.id == GameId::Numerical);
    m_auxBar->setVisible(showSus || showNum);

    if (showSus) {
        const char activeSym = m_session->currentPlayerSymbolChar();
        if (m_susSelectedChar != 'S' && m_susSelectedChar != 'U') {
            m_susSelectedChar = activeSym;
        }
        const QString letters = QStringLiteral("SU");
        for (int i = 0; i < m_susButtons.size(); ++i) {
            const char ch = letters[i].toLatin1();
            m_susButtons[i]->setVisible(true);
            m_susButtons[i]->setSelected(m_susSelectedChar == ch);
        }
    } else {
        for (auto* btn : m_susButtons) {
            btn->setVisible(false);
        }
    }

    if (showNum) {
        const QVector<int> avail = m_session->availableNumericalChoices();
        if (!avail.contains(m_selectedNumber)) {
            m_selectedNumber = avail.isEmpty() ? 0 : avail.first();
        }
        for (int i = 0; i < m_numButtons.size(); ++i) {
            const int num = i + 1;
            const bool isAvail = avail.contains(num) && m_session->isHumanTurn();
            m_numButtons[i]->setVisible(avail.contains(num));
            m_numButtons[i]->setEnabled(isAvail);
            m_numButtons[i]->setSelected(num == m_selectedNumber && isAvail);
        }
    } else {
        for (auto* chip : m_numButtons) {
            chip->setVisible(false);
        }
    }
}

void GameBoardWidget::handleCellClick(int row, int col) {
    emit cellClicked(row, col);

    auto* canvas = static_cast<BoardCanvasWidget*>(m_boardCanvas);
    if (!m_session->isPlayable() || m_session->isGameOver() || !m_session->isHumanTurn() ||
        (canvas && canvas->isAnimatingDrop())) {
        SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
        return;
    }

    // Special interaction 1: 4x4 Tic-Tac-Toe (select own piece, then adjacent empty cell)
    if (m_game.id == GameId::FourByFour) {
        const auto tokens = m_session->underlyingTokens();
        const QString mySym = QString(QChar(m_session->currentPlayerSymbolChar()));
        const QString clickedTok = (row >= 0 && row < static_cast<int>(tokens.size()) &&
                                    col >= 0 && col < static_cast<int>(tokens[row].size()))
                                       ? tokens[row][col]
                                       : QString();

        if (clickedTok == mySym) {
            m_selectedOrigin = QPoint(row, col);
            SoundManager::instance().playSfx(SoundManager::Sfx::UiClick);
            const auto dests = m_session->validDestinationsFrom(row, col);
            canvas->setBoardState(m_game,
                                  m_session->displayTokens(),
                                  m_session->underlyingTokens(),
                                  true,
                                  -1,
                                  QPoint(-1, -1),
                                  m_selectedOrigin,
                                  dests);
            return;
        }

        if (m_selectedOrigin.x() < 0) {
            SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
            return;
        }

        if (!m_session->submitHumanMove(row, col, 0, 0, m_selectedOrigin)) {
            SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
            return;
        }
        m_selectedOrigin = QPoint(-1, -1);
    }
    // Special interaction 2: Word Tic-Tac-Toe (select empty tile, then pick A-Z)
    else if (m_game.id == GameId::Word) {
        const auto tokens = m_session->underlyingTokens();
        if (row < 0 || row >= static_cast<int>(tokens.size()) ||
            col < 0 || col >= static_cast<int>(tokens[row].size()) ||
            !tokens[row][col].isEmpty()) {
            SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
            return;
        }

        m_pendingWordCell = QPoint(row, col);
        SoundManager::instance().playSfx(SoundManager::Sfx::UiClick);
        canvas->setBoardState(m_game,
                              m_session->displayTokens(),
                              m_session->underlyingTokens(),
                              true,
                              -1,
                              QPoint(-1, -1),
                              QPoint(-1, -1),
                              {},
                              m_pendingWordCell);
        m_wordPicker->setGeometry(rect());
        m_wordPicker->raise();
        m_wordPicker->show();
        setFocus();
        return;
    }
    // Special interaction 3: Numerical Tic-Tac-Toe (use selected odd/even number)
    else if (m_game.id == GameId::Numerical) {
        if (m_selectedNumber <= 0 || !m_session->submitHumanMove(row, col, 0, m_selectedNumber)) {
            SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
            return;
        }
    }
    // Special interaction 4: SUS (uses selected 'S' or 'U')
    else if (m_game.id == GameId::SUS) {
        if (!m_session->submitHumanMove(row, col, m_susSelectedChar)) {
            SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
            return;
        }
        m_susSelectedChar = m_session->currentPlayerSymbolChar();
    }
    // Special interaction 5: Four-in-a-row (falling disc drop animation)
    else if (m_game.id == GameId::FourInARow) {
        const int dropRow = m_session->fourInRowLowestEmpty(col);
        const QString dropTok = QString(QChar(m_session->currentPlayerSymbolChar()));
        if (dropRow < 0 || !m_session->submitHumanMove(row, col)) {
            SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
            return;
        }

        const quint64 gen = m_sessionGeneration;
        refreshAuxiliaryControls();
        canvas->setBoardState(m_game,
                              m_session->displayTokens(),
                              m_session->underlyingTokens(),
                              false);
        canvas->startConnect4DropAnimation(dropRow, col, dropTok, [this, canvas, gen]() {
            if (gen != m_sessionGeneration) return;
            SoundManager::instance().playSfx(SoundManager::Sfx::PlaceWood);
            canvas->setWinningCells(m_session->winningCells());
            canvas->setBoardState(m_game,
                                  m_session->displayTokens(),
                                  m_session->underlyingTokens(),
                                  m_session->isHumanTurn());
            updateHudText();
            updateActionButtonsState();
            if (m_session->isGameOver()) {
                checkAndHandleGameOver();
            } else {
                scheduleAiTurnIfNeeded(320);
            }
        });
        updateActionButtonsState();
        return;
    }
    // Standard placement games (Classic, 5x5, Misere, Diamond, Pyramid, Obstacles, Memory)
    else {
        if (!m_session->submitHumanMove(row, col)) {
            SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
            return;
        }
    }

    SoundManager::instance().playSfx(SoundManager::Sfx::PlaceWood);
    refreshAuxiliaryControls();

    const quint64 gen = m_sessionGeneration;

    if (m_game.id == GameId::Memory && !m_session->isGameOver()) {
        canvas->setBoardState(m_game,
                              m_session->displayTokens(),
                              m_session->underlyingTokens(),
                              false,
                              -1,
                              QPoint(row, col));
        updateHudText();
        updateActionButtonsState();

        QTimer::singleShot(450, this, [this, canvas, gen]() {
            if (gen != m_sessionGeneration) return;
            canvas->setGlimpseCell(QPoint(-1, -1));
            SoundManager::instance().playSfx(SoundManager::Sfx::Flip);
            canvas->setBoardState(m_game,
                                  m_session->displayTokens(),
                                  m_session->underlyingTokens(),
                                  m_session->isHumanTurn());
            updateActionButtonsState();
            scheduleAiTurnIfNeeded(320);
        });
        return;
    }

    if (m_game.id == GameId::Memory && m_session->isGameOver()) {
        SoundManager::instance().playSfx(SoundManager::Sfx::Flip);
    }

    canvas->setWinningCells(m_session->winningCells());
    canvas->setBoardState(m_game,
                          m_session->displayTokens(),
                          m_session->underlyingTokens(),
                          m_session->isHumanTurn());
    updateHudText();
    updateActionButtonsState();

    if (m_session->isGameOver()) {
        checkAndHandleGameOver();
    } else {
        scheduleAiTurnIfNeeded(320);
    }
}

void GameBoardWidget::submitWordLetter(char ch) {
    if (m_game.id != GameId::Word || m_pendingWordCell.x() < 0) {
        return;
    }
    const int r = m_pendingWordCell.x();
    const int c = m_pendingWordCell.y();
    m_pendingWordCell = QPoint(-1, -1);
    if (m_wordPicker) {
        m_wordPicker->hide();
    }

    if (!m_session->submitHumanMove(r, c, ch)) {
        SoundManager::instance().playSfx(SoundManager::Sfx::Invalid);
        return;
    }

    SoundManager::instance().playSfx(SoundManager::Sfx::PlaceWood);
    auto* canvas = static_cast<BoardCanvasWidget*>(m_boardCanvas);
    canvas->setWinningCells(m_session->winningCells());
    canvas->setBoardState(m_game,
                          m_session->displayTokens(),
                          m_session->underlyingTokens(),
                          m_session->isHumanTurn());
    updateHudText();
    updateActionButtonsState();

    if (m_session->isGameOver()) {
        checkAndHandleGameOver();
    } else {
        scheduleAiTurnIfNeeded(320);
    }
}

void GameBoardWidget::keyPressEvent(QKeyEvent* event) {
    if (m_game.id == GameId::Word && m_pendingWordCell.x() >= 0) {
        if (event->key() == Qt::Key_Escape) {
            m_pendingWordCell = QPoint(-1, -1);
            if (m_wordPicker) m_wordPicker->hide();
            auto* canvas = static_cast<BoardCanvasWidget*>(m_boardCanvas);
            canvas->setBoardState(m_game,
                                  m_session->displayTokens(),
                                  m_session->underlyingTokens(),
                                  m_session->isHumanTurn());
            event->accept();
            return;
        }
        const QString txt = event->text().toUpper();
        if (txt.size() == 1 && txt[0] >= QChar('A') && txt[0] <= QChar('Z')) {
            submitWordLetter(txt[0].toLatin1());
            event->accept();
            return;
        }
    }

    if (m_game.id == GameId::Numerical && m_session->isHumanTurn()) {
        const QString txt = event->text();
        if (txt.size() == 1 && txt[0] >= QChar('1') && txt[0] <= QChar('9')) {
            const int num = txt[0].digitValue();
            if (m_session->availableNumericalChoices().contains(num)) {
                m_selectedNumber = num;
                refreshAuxiliaryControls();
                SoundManager::instance().playSfx(SoundManager::Sfx::UiClick);
                event->accept();
                return;
            }
        }
    }

    QWidget::keyPressEvent(event);
}

void GameBoardWidget::scheduleAiTurnIfNeeded(int delayMs) {
    if (!m_session->isPlayable() || m_session->isGameOver() || m_session->isHumanTurn()) {
        return;
    }

    const quint64 gen = m_sessionGeneration;
    QTimer::singleShot(delayMs, this, [this, gen]() {
        if (gen != m_sessionGeneration || m_session->isGameOver() || m_session->isHumanTurn()) {
            return;
        }

        const auto before = m_session->underlyingTokens();
        if (!m_session->stepAiMove()) {
            return;
        }

        const auto after = m_session->underlyingTokens();
        QPoint aiCell(-1, -1);
        QString aiTok;
        for (int r = 0; r < static_cast<int>(after.size()) && aiCell.x() < 0; ++r) {
            for (int c = 0; c < static_cast<int>(after[r].size()); ++c) {
                if (before[r][c].isEmpty() && !after[r][c].isEmpty()) {
                    aiCell = QPoint(r, c);
                    aiTok = after[r][c];
                    break;
                }
            }
        }

        auto* canvas = static_cast<BoardCanvasWidget*>(m_boardCanvas);
        if (m_game.id == GameId::FourInARow && aiCell.x() >= 0) {
            refreshAuxiliaryControls();
            canvas->setBoardState(m_game,
                                  m_session->displayTokens(),
                                  m_session->underlyingTokens(),
                                  false);
            canvas->startConnect4DropAnimation(aiCell.x(), aiCell.y(), aiTok, [this, canvas, gen]() {
                if (gen != m_sessionGeneration) return;
                SoundManager::instance().playSfx(SoundManager::Sfx::PlaceWood);
                canvas->setWinningCells(m_session->winningCells());
                canvas->setBoardState(m_game,
                                      m_session->displayTokens(),
                                      m_session->underlyingTokens(),
                                      m_session->isHumanTurn());
                updateHudText();
                updateActionButtonsState();
                if (m_session->isGameOver()) {
                    checkAndHandleGameOver();
                }
            });
            updateActionButtonsState();
            return;
        }

        SoundManager::instance().playSfx(SoundManager::Sfx::PlaceWood);
        if (m_game.id == GameId::SUS) {
            m_susSelectedChar = m_session->currentPlayerSymbolChar();
        }
        refreshAuxiliaryControls();

        if (m_game.id == GameId::Memory && !m_session->isGameOver() && aiCell.x() >= 0) {
            canvas->setBoardState(m_game,
                                  m_session->displayTokens(),
                                  m_session->underlyingTokens(),
                                  false,
                                  -1,
                                  aiCell);
            updateHudText();
            updateActionButtonsState();
            QTimer::singleShot(450, this, [this, canvas, gen]() {
                if (gen != m_sessionGeneration) return;
                canvas->setGlimpseCell(QPoint(-1, -1));
                SoundManager::instance().playSfx(SoundManager::Sfx::Flip);
                canvas->setBoardState(m_game,
                                      m_session->displayTokens(),
                                      m_session->underlyingTokens(),
                                      m_session->isHumanTurn());
                updateActionButtonsState();
            });
            return;
        }

        if (m_game.id == GameId::Memory && m_session->isGameOver()) {
            SoundManager::instance().playSfx(SoundManager::Sfx::Flip);
        }

        canvas->setWinningCells(m_session->winningCells());
        canvas->setBoardState(m_game,
                              m_session->displayTokens(),
                              m_session->underlyingTokens(),
                              m_session->isHumanTurn());
        updateHudText();
        updateActionButtonsState();

        if (m_session->isGameOver()) {
            checkAndHandleGameOver();
        }
    });
}

void GameBoardWidget::checkAndHandleGameOver() {
    if (!m_session->isGameOver()) {
        return;
    }

    if (!m_scoreRecordedForMatch) {
        m_scoreRecordedForMatch = true;
        ScoreTracker::instance().recordWin(m_session->winnerPlayerIndex());
    }
    updateActionButtonsState();

    if (m_session.get() && m_session->shouldPlayVictorySound()) {
        SoundManager::instance().playSfx(SoundManager::Sfx::Victory);
    } else if (m_session->shouldPlayLoseSound()) {
        SoundManager::instance().playSfx(SoundManager::Sfx::Lose);
    } else if (m_session->shouldPlayDrawSound()) {
        SoundManager::instance().playSfx(SoundManager::Sfx::Draw);
    }

    const quint64 gen = m_sessionGeneration;
    QTimer::singleShot(1000, this, [this, gen]() {
        if (gen == m_sessionGeneration && m_session->isGameOver()) {
            showEndMatchDialog();
        }
    });
}

void GameBoardWidget::showEndMatchDialog() {
    const bool showTrophy = !m_session->shouldPlayDrawSound() && !m_session->shouldPlayLoseSound();
    EndMatchDialog dlg(m_session->resultTitle(), m_session->resultSubtitle(), showTrophy, this);
    if (window()) {
        dlg.move(window()->geometry().center() - QPoint(dlg.width() / 2, dlg.height() / 2));
    }
    dlg.exec();

    switch (dlg.outcome()) {
    case EndMatchDialog::Outcome::PlayAgain:
        // Stop victory music immediately when Play Again is clicked
        SoundManager::instance().stopSfx(SoundManager::Sfx::Victory);
        restartCurrentGame();
        break;
    case EndMatchDialog::Outcome::BackToMenu:
        // Let victory music continue for 3s then stop cleanly while resuming home music
        SoundManager::instance().stopVictoryAfterDelay(3000);
        emit backRequested();
        break;
    case EndMatchDialog::Outcome::Dismiss:
        // User dismissed popup with 'X' to inspect the finished board
        break;
    }
}

void GameBoardWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateResponsiveGeometry();
    if (m_wordPicker && m_wordPicker->isVisible()) {
        m_wordPicker->setGeometry(rect());
    }
}

void GameBoardWidget::updateResponsiveGeometry() {
    const int w = std::max(width(), 640);
    const int h = std::max(height(), 360);

    const int hudH = std::max(106, static_cast<int>(h * 0.195));
    if (m_hudBar) {
        m_hudBar->setFixedHeight(hudH);
        if (auto* hl = qobject_cast<QHBoxLayout*>(m_hudBar->layout())) {
            hl->setContentsMargins(std::max(44, static_cast<int>(w * 0.048)),
                                   std::max(12, static_cast<int>(h * 0.022)),
                                   std::max(44, static_cast<int>(w * 0.048)),
                                   0);
        }
    }

    const int btnSide = std::max(48, static_cast<int>(hudH * 0.44));
    if (m_backBtn) {
        m_backBtn->setFixedSize(btnSide, btnSide);
    }
    if (m_leftBalanceSpacer) {
        // Mirrors the 2 extra buttons on the right so the center title banner stays dead-center
        m_leftBalanceSpacer->setFixedSize(2 * btnSide + 20, btnSide);
    }
    if (m_undoBtn) {
        m_undoBtn->setFixedSize(btnSide, btnSide);
    }
    if (m_restartBtn) {
        m_restartBtn->setFixedSize(btnSide, btnSide);
    }
    if (m_settingsBtn) {
        m_settingsBtn->setFixedSize(btnSide, btnSide);
    }
    if (m_hudTitleWidget) {
        m_hudTitleWidget->setFixedSize(std::max(440, static_cast<int>(w * 0.54)), hudH - 10);
    }
}

void GameBoardWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QPixmap bg = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/background.jpeg"), false, 1920);
    if (!bg.isNull()) {
        p.drawPixmap(rect(), bg);
    } else {
        p.fillRect(rect(), UiTheme::Parchment);
    }
}

#include "GameBoardWidget.moc"
