#include "GameDrawerOverlay.h"
#include "AssetLoader.h"
#include "GameCardWidget.h"
#include "ScoreTracker.h"
#include "SoundManager.h"
#include "WoodenWidgets.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QVBoxLayout>
#include <algorithm>

namespace {

class DrawerPanelWidget : public QWidget {
public:
    explicit DrawerPanelWidget(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TranslucentBackground);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF r = QRectF(rect()).adjusted(0.0, 4.0, 0.0, 0.0);

        // Soft drop shadow above drawer
        QLinearGradient shadowGrad(0.0, 0.0, 0.0, 14.0);
        shadowGrad.setColorAt(0.0, QColor(0, 0, 0, 0));
        shadowGrad.setColorAt(1.0, QColor(0x2D, 0x15, 0x05, 115));
        p.fillRect(QRectF(0.0, 0.0, width(), 14.0), shadowGrad);

        // Outer carved wooden frame
        QPainterPath outer;
        outer.addRoundedRect(r.adjusted(0.0, 4.0, 0.0, 16.0), 22.0, 22.0);
        QLinearGradient woodGrad(0.0, r.top(), 0.0, r.bottom());
        woodGrad.setColorAt(0.0, QColor(0x9C, 0x5A, 0x2B));
        woodGrad.setColorAt(0.08, UiTheme::DarkWood);
        woodGrad.setColorAt(1.0, UiTheme::DeepWood);
        p.fillPath(outer, woodGrad);

        // Top bevel highlight along wooden lip
        p.setPen(QPen(QColor(0xDA, 0x99, 0x58, 180), 2.0));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r.adjusted(2.0, 6.0, -2.0, 14.0), 20.0, 20.0);

        // Warm parchment interior inset
        const QRectF inner = r.adjusted(18.0, 20.0, -18.0, -14.0);
        p.setPen(QPen(QColor(0x5B, 0x2F, 0x13), 2.5));
        p.setBrush(UiTheme::Parchment);
        p.drawRoundedRect(inner, 16.0, 16.0);

        // Subtle wooden corner rivets on top corners of drawer frame
        auto drawRivet = [&](qreal cx, qreal cy) {
            p.setPen(QPen(UiTheme::ShadowBrown, 1.5));
            p.setBrush(QColor(0xDC, 0x9F, 0x5C));
            p.drawEllipse(QPointF(cx, cy), 6.0, 6.0);
        };
        drawRivet(14.0, 18.0);
        drawRivet(width() - 14.0, 18.0);
    }
};

class DrawerPreviewCard : public QWidget {
public:
    explicit DrawerPreviewCard(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TranslucentBackground);
    }

    void setGameInfo(const GameInfo& info) {
        m_info = info;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        const QRectF frame = QRectF(rect()).adjusted(4.0, 4.0, -4.0, -4.0);
        GameCardWidget::paintStyledCard(p, frame, m_info, 0.0, false);
    }

private:
    GameInfo m_info = allGames().first();
};

class DrawerTitleBanner : public QWidget {
public:
    explicit DrawerTitleBanner(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TranslucentBackground);
    }

    void setTitle(const QString& title) {
        m_title = title;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const QPixmap banner = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/main-title-banner.webp"), true, 1280);
        const qreal drawW = width() * 0.74;
        const qreal drawH = height() * 0.94;
        const QRectF drawRect((width() - drawW) * 0.5, (height() - drawH) * 0.5, drawW, drawH);
        if (!banner.isNull()) {
            UiTheme::drawHorizontalThreeSlice(p, drawRect, banner, 0.15);
        }

        const QRectF textRect = drawRect.adjusted(drawRect.width() * 0.09,
                                                  drawRect.height() * 0.08,
                                                  -drawRect.width() * 0.09,
                                                  -drawRect.height() * 0.14);
        const int fontPx = std::max(28, static_cast<int>(drawRect.height() * 0.58));
        UiTheme::drawArchedOutlinedText(p,
                                        textRect,
                                        m_title,
                                        UiTheme::displayFont(fontPx),
                                        UiTheme::CreamText,
                                        QColor(0x5A, 0x2C, 0x0E),
                                        std::max(1.8, fontPx * 0.056),
                                        drawRect.height() * 0.055,
                                        QPointF(0.0, 2.5));
    }

private:
    QString m_title;
};

QString woodenInputStyle() {
    return QStringLiteral(
        "QLineEdit {"
        "  background-color: #FFF7EA;"
        "  color: #5A3114;"
        "  border: 2px solid #9B5A2C;"
        "  border-radius: 10px;"
        "  padding: 6px 12px;"
        "  selection-background-color: #D99B4E;"
        "  selection-color: #FFF6E5;"
        "}"
        "QLineEdit:focus {"
        "  border: 2px solid #D4842A;"
        "  background-color: #FFFDF7;"
        "}"
    );
}

} // namespace

GameDrawerOverlay::GameDrawerOverlay(QWidget* parent)
    : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_TranslucentBackground);
    hide();

    m_panel = new DrawerPanelWidget(this);

    auto* panelLayout = new QHBoxLayout(m_panel);
    panelLayout->setContentsMargins(34, 30, 34, 24);
    panelLayout->setSpacing(26);

    // Left Side (40% width): Improved styled game card
    m_previewCard = new DrawerPreviewCard(m_panel);
    panelLayout->addWidget(m_previewCard, 4);

    // Right Side (60% width): Main Title Banner, Description, Player Name Inputs, Start + Mode Row
    auto* rightCol = new QWidget(m_panel);
    rightCol->setAttribute(Qt::WA_TranslucentBackground);
    auto* rightLayout = new QVBoxLayout(rightCol);
    rightLayout->setContentsMargins(2, 2, 2, 2);
    rightLayout->setSpacing(8);

    m_titleBanner = new DrawerTitleBanner(rightCol);
    m_titleBanner->setFixedHeight(78);
    rightLayout->addWidget(m_titleBanner);

    m_descLabel = new QLabel(rightCol);
    m_descLabel->setFont(UiTheme::uiFont(16, QFont::DemiBold));
    m_descLabel->setStyleSheet(QStringLiteral("color: #6E3818; background: transparent;"));
    m_descLabel->setWordWrap(true);
    m_descLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    rightLayout->addWidget(m_descLabel);

    rightLayout->addStretch(1);

    // Player 1 & Player 2 styled name inputs above the Start / Mode row
    auto* playersRow = new QHBoxLayout();
    playersRow->setSpacing(14);

    auto makePlayerField = [&](const QString& caption, QLineEdit*& editOut) {
        auto* box = new QVBoxLayout();
        box->setSpacing(3);
        auto* lbl = new QLabel(caption, rightCol);
        lbl->setFont(UiTheme::uiFont(13, QFont::Bold));
        lbl->setStyleSheet(QStringLiteral("color: #6E3818; background: transparent;"));
        editOut = new QLineEdit(rightCol);
        editOut->setFont(UiTheme::uiFont(14, QFont::Bold));
        editOut->setStyleSheet(woodenInputStyle());
        editOut->setMaxLength(22);
        editOut->setFixedHeight(38);
        box->addWidget(lbl);
        box->addWidget(editOut);
        return box;
    };

    playersRow->addLayout(makePlayerField(QStringLiteral("Player 1 Name"), m_player1Edit), 1);
    playersRow->addLayout(makePlayerField(QStringLiteral("Player 2 Name"), m_player2Edit), 1);
    connect(m_player1Edit, &QLineEdit::textEdited, this, [this]() { m_p1UserEdited = true; });
    connect(m_player2Edit, &QLineEdit::textEdited, this, [this]() { m_p2UserEdited = true; });
    rightLayout->addLayout(playersRow);

    // Bottom row: 50% wider Start Game button + 3 opponent mode buttons next to it in the same row
    auto* actionRow = new QHBoxLayout();
    actionRow->setContentsMargins(0, 6, 0, 2);
    actionRow->setSpacing(12);

    m_startBtn = new WoodenBannerButton(
        QStringLiteral(":/assets/images/Icons/footer-banner.webp"),
        QStringLiteral("Start Game"),
        true,
        rightCol);
    m_startBtn->setStretchBanner(true);
    m_startBtn->setFixedSize(465, 58);
    m_startBtn->setFontScale(1.18);
    m_startBtn->setClickSfx(SoundManager::Sfx::EnterGame);

    const QString blankBtnRes = QStringLiteral(":/assets/images/Icons/button.webp");
    m_btnHuman = new WoodenIconButton(blankBtnRes, WoodenIconButton::CustomIcon::HumanVsHuman, rightCol);
    m_btnComputer = new WoodenIconButton(blankBtnRes, WoodenIconButton::CustomIcon::HumanVsComputer, rightCol);
    m_btnAi = new WoodenIconButton(blankBtnRes, WoodenIconButton::CustomIcon::HumanVsAI, rightCol);

    m_btnHuman->setFixedSize(56, 56);
    m_btnComputer->setFixedSize(56, 56);
    m_btnAi->setFixedSize(56, 56);

    actionRow->addWidget(m_startBtn);
    actionRow->addSpacing(4);
    actionRow->addWidget(m_btnHuman);
    actionRow->addWidget(m_btnComputer);
    actionRow->addWidget(m_btnAi);
    actionRow->addStretch(1);
    rightLayout->addLayout(actionRow);

    panelLayout->addWidget(rightCol, 6);

    // Floating wooden tooltip inside overlay
    m_tooltip = new FloatingWoodenTooltip(this);

    auto wireModeButton = [this](WoodenIconButton* btn, GameMode mode, const QString& tip) {
        connect(btn, &QAbstractButton::clicked, this, [this, mode]() {
            updateModeSelection(mode, true);
        });
        connect(btn, &WoodenIconButton::hoveredChanged, this, [this, btn, tip](bool hovered) {
            if (hovered && !m_closing) {
                m_tooltip->showForTarget(tip, btn);
            } else {
                m_tooltip->hideTooltip();
            }
        });
    };

    wireModeButton(m_btnHuman, GameMode::HumanVsHuman, QStringLiteral("Human vs Human"));
    wireModeButton(m_btnComputer, GameMode::HumanVsComputer, QStringLiteral("Human vs Computer"));
    wireModeButton(m_btnAi, GameMode::HumanVsAI, QStringLiteral("Human vs AI"));

    connect(m_startBtn, &QAbstractButton::clicked, this, [this]() {
        const GameInfo chosenGame = m_game;
        const GameMode chosenMode = m_selectedMode;
        const QString p1 = player1Name();
        const QString p2 = player2Name();
        closeDrawer();
        emit startGameRequested(chosenGame, chosenMode, p1, p2);
    });

    m_anim = new QPropertyAnimation(this, "slideProgress", this);
    connect(m_anim, &QPropertyAnimation::finished, this, [this]() {
        if (m_closing && m_slideProgress <= 0.001) {
            m_closing = false;
            hide();
        }
    });

    updateModeSelection(GameMode::HumanVsHuman, true);
}

int GameDrawerOverlay::drawerHeight() const {
    return std::max(345, static_cast<int>(height() * 0.51));
}

QString GameDrawerOverlay::player1Name() const {
    return m_player1Edit ? m_player1Edit->text().trimmed() : QStringLiteral("Player 1");
}

QString GameDrawerOverlay::player2Name() const {
    return m_player2Edit ? m_player2Edit->text().trimmed() : QStringLiteral("Player 2");
}

void GameDrawerOverlay::setSlideProgress(qreal progress) {
    m_slideProgress = std::clamp(progress, 0.0, 1.0);
    updateDrawerGeometry();
    update();
}

void GameDrawerOverlay::updateDrawerGeometry() {
    if (!m_panel) {
        return;
    }
    const int dh = drawerHeight();
    const int topY = height() - static_cast<int>(dh * m_slideProgress);
    m_panel->setGeometry(0, topY, width(), dh);

    if (m_titleBanner) {
        m_titleBanner->setFixedHeight(std::clamp(static_cast<int>(dh * 0.25), 76, 100));
    }
    if (m_descLabel) {
        const int descPx = std::clamp(static_cast<int>(dh * 0.049), 16, 19);
        m_descLabel->setFont(UiTheme::uiFont(descPx, QFont::DemiBold));
    }
    if (m_startBtn) {
        const int startW = std::clamp(static_cast<int>(width() * 0.365), 340, 495);
        m_startBtn->setFixedSize(startW, 58);
    }
}

void GameDrawerOverlay::updateModeSelection(GameMode mode, bool updateNameDefaults) {
    m_selectedMode = mode;
    m_btnHuman->setSelected(mode == GameMode::HumanVsHuman);
    m_btnComputer->setSelected(mode == GameMode::HumanVsComputer);
    m_btnAi->setSelected(mode == GameMode::HumanVsAI);

    // Never overwrite or clear player names when Score Tracking is active or custom-edited by user.
    if (ScoreTracker::instance().isActive()) {
        return;
    }

    if (updateNameDefaults && m_player1Edit && m_player2Edit) {
        if (!m_p1UserEdited && m_player1Edit->text().trimmed().isEmpty()) {
            m_player1Edit->setText(QStringLiteral("Player 1"));
        }

        const QString p2 = m_player2Edit->text().trimmed();
        const bool isDefaultP2 = p2.isEmpty() ||
                                 p2 == QStringLiteral("Player 2") ||
                                 p2 == QStringLiteral("Dumb Computer") ||
                                 p2 == QStringLiteral("Smart AI");
        if (!m_p2UserEdited && isDefaultP2) {
            switch (mode) {
            case GameMode::HumanVsHuman:
                m_player2Edit->setText(QStringLiteral("Player 2"));
                break;
            case GameMode::HumanVsComputer:
                m_player2Edit->setText(QStringLiteral("Dumb Computer"));
                break;
            case GameMode::HumanVsAI:
                m_player2Edit->setText(QStringLiteral("Smart AI"));
                break;
            }
        }
    }
}

void GameDrawerOverlay::openForGame(const GameInfo& info) {
    m_game = info;
    m_closing = false;
    m_tooltip->hideTooltip();

    static_cast<DrawerPreviewCard*>(m_previewCard)->setGameInfo(info);
    static_cast<DrawerTitleBanner*>(m_titleBanner)->setTitle(info.title);
    m_descLabel->setText(info.description);

    const auto& tracker = ScoreTracker::instance();
    if (tracker.isActive()) {
        if (m_player1Edit) m_player1Edit->setText(tracker.player1Name());
        if (m_player2Edit) m_player2Edit->setText(tracker.player2Name());
        m_p1UserEdited = true;
        m_p2UserEdited = true;
        updateModeSelection(GameMode::HumanVsHuman, false);
    } else {
        m_p1UserEdited = false;
        m_p2UserEdited = false;
        if (m_player1Edit) m_player1Edit->setText(QStringLiteral("Player 1"));
        if (m_player2Edit) m_player2Edit->setText(QStringLiteral("Player 2"));
        updateModeSelection(GameMode::HumanVsHuman, true);
    }

    if (parentWidget()) {
        setGeometry(parentWidget()->rect());
    }
    show();
    raise();
    setFocus();

    m_anim->stop();
    m_anim->setDuration(280);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    m_anim->setStartValue(m_slideProgress);
    m_anim->setEndValue(1.0);
    m_anim->start();
}

void GameDrawerOverlay::openImmediatelyForGame(const GameInfo& info) {
    m_game = info;
    m_closing = false;
    m_tooltip->hideTooltip();

    static_cast<DrawerPreviewCard*>(m_previewCard)->setGameInfo(info);
    static_cast<DrawerTitleBanner*>(m_titleBanner)->setTitle(info.title);
    m_descLabel->setText(info.description);

    const auto& tracker = ScoreTracker::instance();
    if (tracker.isActive()) {
        if (m_player1Edit) m_player1Edit->setText(tracker.player1Name());
        if (m_player2Edit) m_player2Edit->setText(tracker.player2Name());
        m_p1UserEdited = true;
        m_p2UserEdited = true;
        updateModeSelection(GameMode::HumanVsHuman, false);
    } else {
        m_p1UserEdited = false;
        m_p2UserEdited = false;
        if (m_player1Edit) m_player1Edit->setText(QStringLiteral("Player 1"));
        if (m_player2Edit) m_player2Edit->setText(QStringLiteral("Player 2"));
        updateModeSelection(GameMode::HumanVsHuman, true);
    }

    if (parentWidget()) {
        setGeometry(parentWidget()->rect());
    }
    show();
    raise();
    m_anim->stop();
    setSlideProgress(1.0);
}

void GameDrawerOverlay::closeDrawer() {
    if (!isVisible() || m_closing) {
        return;
    }
    m_closing = true;
    m_tooltip->hideTooltip();

    m_anim->stop();
    m_anim->setDuration(240);
    m_anim->setEasingCurve(QEasingCurve::InCubic);
    m_anim->setStartValue(m_slideProgress);
    m_anim->setEndValue(0.0);
    m_anim->start();
}

void GameDrawerOverlay::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateDrawerGeometry();
    if (m_tooltip) {
        m_tooltip->hideTooltip();
    }
}

void GameDrawerOverlay::mousePressEvent(QMouseEvent* event) {
    if (m_panel && !m_panel->geometry().contains(event->pos())) {
        SoundManager::instance().playSfx(SoundManager::Sfx::UiClick);
        closeDrawer();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void GameDrawerOverlay::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        SoundManager::instance().playSfx(SoundManager::Sfx::UiClick);
        closeDrawer();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void GameDrawerOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const int alpha = static_cast<int>(165.0 * m_slideProgress);
    p.fillRect(rect(), QColor(0x1E, 0x0E, 0x04, alpha));
}
