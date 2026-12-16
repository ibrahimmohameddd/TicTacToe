#include "HomeWidget.h"
#include "AssetLoader.h"
#include "GameCardWidget.h"
#include "ScoreTracker.h"
#include "WoodenWidgets.h"

#include <QFontMetrics>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QResizeEvent>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace {

QRectF computeMainTitlesRect(qreal w, qreal h, const QPixmap& mainTitlesPm) {
    const qreal maxW = w * 0.50;
    const qreal maxH = h * 0.180;
    QSizeF sz = mainTitlesPm.isNull()
                    ? QSizeF(w * 0.48, h * 0.170)
                    : QSizeF(mainTitlesPm.size());
    sz.scale(maxW, maxH, Qt::KeepAspectRatio);
    return QRectF((w - sz.width()) * 0.5, h * 0.012, sz.width(), sz.height());
}

void computeDecorativeXOGeometry(qreal w,
                                 qreal h,
                                 const QPixmap& leftXO,
                                 const QPixmap& rightXO,
                                 QPointF& outLeftCenter,
                                 QSizeF& outLeftSize,
                                 QRectF& outLeftBounds,
                                 QPointF& outRightCenter,
                                 QSizeF& outRightSize,
                                 QRectF& outRightBounds) {
    const qreal xoW = w * 0.116;
    const qreal xoH = h * 0.118;
    const qreal pxScaleW = w / 1280.0;
    const qreal pxScaleH = h / 720.0;

    // Shift ~10px inward and ~5px upward from previous (0.096w, 0.145h)
    outLeftCenter = QPointF(w * 0.096 + 10.0 * pxScaleW, h * 0.145 - 5.0 * pxScaleH);
    outRightCenter = QPointF(w * 0.904 - 10.0 * pxScaleW, h * 0.145 - 5.0 * pxScaleH);

    outLeftSize = leftXO.isNull() ? QSizeF(xoW, xoH) : QSizeF(leftXO.size());
    outLeftSize.scale(xoW, xoH, Qt::KeepAspectRatio);
    QTransform leftXf;
    leftXf.translate(outLeftCenter.x(), outLeftCenter.y());
    leftXf.rotate(-10.0);
    outLeftBounds = leftXf.mapRect(
        QRectF(-outLeftSize.width() * 0.5, -outLeftSize.height() * 0.5,
               outLeftSize.width(), outLeftSize.height()));

    outRightSize = rightXO.isNull() ? QSizeF(xoW, xoH) : QSizeF(rightXO.size());
    outRightSize.scale(xoW, xoH, Qt::KeepAspectRatio);
    QTransform rightXf;
    rightXf.translate(outRightCenter.x(), outRightCenter.y());
    rightXf.rotate(10.0);
    outRightBounds = rightXf.mapRect(
        QRectF(-outRightSize.width() * 0.5, -outRightSize.height() * 0.5,
               outRightSize.width(), outRightSize.height()));
}

class HomeHeaderWidget : public QWidget {
public:
    explicit HomeHeaderWidget(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const qreal w = width();
        const qreal h = parentWidget() ? static_cast<qreal>(parentWidget()->height()) : (height() / 0.205);

        const QPixmap mainTitles = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/main-titles.webp"), true, 1920);
        const QPixmap flare = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/flare.webp"), true, 512);
        const QPixmap leftXO = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/left-decorativeXO.webp"), true, 512);
        const QPixmap rightXO = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/right-decorativeXO.webp"), true, 512);

        const QRectF mainRect = computeMainTitlesRect(w, h, mainTitles);
        if (!mainTitles.isNull()) {
            p.drawPixmap(mainRect.toRect(), mainTitles);
        }

        // Sparkle flares flanking main-titles.webp (left mirrored + outward tilt)
        if (!flare.isNull()) {
            const qreal flareH = h * 0.066;
            const qreal flareW = flareH * (static_cast<qreal>(flare.width()) / std::max(1, flare.height()));
            const qreal flareCenterY = mainRect.top() + mainRect.height() * 0.56;

            const QPointF leftCenter(mainRect.left() - flareW * 0.30 - w * 0.003, flareCenterY);
            p.save();
            p.translate(leftCenter);
            p.rotate(-11.0);
            p.scale(-1.0, 1.0);
            p.drawPixmap(QRectF(-flareW * 0.5, -flareH * 0.5, flareW, flareH).toRect(), flare);
            p.restore();

            const QPointF rightCenter(mainRect.right() + flareW * 0.30 + w * 0.003, flareCenterY);
            p.save();
            p.translate(rightCenter);
            p.rotate(11.0);
            p.drawPixmap(QRectF(-flareW * 0.5, -flareH * 0.5, flareW, flareH).toRect(), flare);
            p.restore();
        }

        QPointF leftCenter, rightCenter;
        QSizeF leftSize, rightSize;
        QRectF leftBounds, rightBounds;
        computeDecorativeXOGeometry(w, h, leftXO, rightXO,
                                    leftCenter, leftSize, leftBounds,
                                    rightCenter, rightSize, rightBounds);

        if (!leftXO.isNull()) {
            p.save();
            p.translate(leftCenter);
            p.rotate(-10.0);
            p.drawPixmap(QRectF(-leftSize.width() * 0.5, -leftSize.height() * 0.5,
                                leftSize.width(), leftSize.height()).toRect(),
                         leftXO);
            p.restore();
        }
        if (!rightXO.isNull()) {
            p.save();
            p.translate(rightCenter);
            p.rotate(10.0);
            p.drawPixmap(QRectF(-rightSize.width() * 0.5, -rightSize.height() * 0.5,
                                rightSize.width(), rightSize.height()).toRect(),
                         rightXO);
            p.restore();
        }
    }
};

class HomePlaquesOverlay : public QWidget {
public:
    explicit HomePlaquesOverlay(QWidget* parent = nullptr)
        : QWidget(parent) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        const auto& tracker = ScoreTracker::instance();
        if (!tracker.isActive()) {
            return;
        }

        const QPixmap plaquePm = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/scores.webp"), true, 1024);
        if (plaquePm.isNull()) {
            return;
        }

        const QPixmap mainTitles = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/main-titles.webp"), true, 1920);
        const QPixmap leftXO = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/left-decorativeXO.webp"), true, 512);
        const QPixmap rightXO = AssetLoader::instance().loadPixmap(
            QStringLiteral(":/assets/images/Icons/right-decorativeXO.webp"), true, 512);

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal w = width();
        const qreal h = height();
        const qreal pxScaleW = w / 1280.0;
        const qreal pxScaleH = h / 720.0;
        const qreal aspect = (plaquePm.height() > 0)
                                 ? (static_cast<qreal>(plaquePm.width()) / plaquePm.height())
                                 : 1.2526;

        const QRectF mainRect = computeMainTitlesRect(w, h, mainTitles);
        QPointF leftCenter, rightCenter;
        QSizeF leftSize, rightSize;
        QRectF xoLeftRect, oxRightRect;
        computeDecorativeXOGeometry(w, h, leftXO, rightXO,
                                    leftCenter, leftSize, xoLeftRect,
                                    rightCenter, rightSize, oxRightRect);

        auto drawHangingPlaque = [&](qreal leftEdge,
                                     qreal rightEdge,
                                     qreal pivotY,
                                     qreal angleDeg,
                                     const QString& playerName,
                                     int score) {
            const qreal plaqueW = std::max(80.0, rightEdge - leftEdge);
            const qreal plaqueH = plaqueW / aspect;
            const QPointF topPivot((leftEdge + rightEdge) * 0.5, pivotY);

            p.save();
            p.translate(topPivot);
            p.rotate(angleDeg);

            const QRectF localR(-plaqueW * 0.5, 0.0, plaqueW, plaqueH);
            p.drawPixmap(localR.toRect(), plaquePm);

            // Measured light-cream slots inside updated taller-rope scores.webp:
            // Name slot  : norm=(0.200, 0.348, 0.600, 0.229)
            // Score slot : norm=(0.200, 0.646, 0.600, 0.237)
            const QRectF nameBox(localR.left() + localR.width() * 0.205,
                                 localR.top() + localR.height() * 0.348,
                                 localR.width() * 0.590,
                                 localR.height() * 0.229);
            const QRectF scoreBox(localR.left() + localR.width() * 0.205,
                                  localR.top() + localR.height() * 0.646,
                                  localR.width() * 0.590,
                                  localR.height() * 0.237);

            int namePx = std::max(9, static_cast<int>(nameBox.height() * 0.58));
            QFont nameFont = UiTheme::uiFont(namePx, QFont::ExtraBold);
            QFontMetrics fm(nameFont);
            while (namePx > 8 && fm.horizontalAdvance(playerName) > nameBox.width() * 0.92) {
                --namePx;
                nameFont.setPixelSize(namePx);
                fm = QFontMetrics(nameFont);
            }
            const QString fittedName = fm.elidedText(
                playerName, Qt::ElideRight, static_cast<int>(nameBox.width() * 0.94));
            UiTheme::drawShadowedText(p,
                                      nameBox,
                                      fittedName,
                                      nameFont,
                                      UiTheme::EngravedText,
                                      QColor(0xFF, 0xF5, 0xE2, 165),
                                      QPointF(0.0, 1.0));

            const int scorePx = std::max(12, static_cast<int>(scoreBox.height() * 0.68));
            UiTheme::drawShadowedText(p,
                                      scoreBox,
                                      QString::number(score),
                                      UiTheme::displayFont(scorePx),
                                      UiTheme::EngravedText,
                                      QColor(0xFF, 0xF5, 0xE2, 165),
                                      QPointF(0.0, 1.2));

            p.restore();
        };

        // Shifted upward by ~5px; outer edge tucks ~2px behind XO/OX, inner edge tucks ~5px behind title banner;
        // ±20 deg inward rotation around top-center hanging pivot.
        const qreal pivotY = h * 0.086 - 5.0 * pxScaleH;
        const qreal leftL = xoLeftRect.right() - 18.0 * pxScaleW;
        const qreal leftR = mainRect.left() + 5.0 * pxScaleW;
        const qreal rightL = mainRect.right() - 5.0 * pxScaleW;
        const qreal rightR = oxRightRect.left() + 18.0 * pxScaleW;

        drawHangingPlaque(leftL, leftR, pivotY, -8.0, tracker.player1Name(), tracker.score1());
        drawHangingPlaque(rightL, rightR, pivotY, +8.0, tracker.player2Name(), tracker.score2());
    }
};

} // namespace

HomeWidget::HomeWidget(QWidget* parent)
    : QWidget(parent) {
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // 1. Header section
    m_headerSpacer = new HomeHeaderWidget(this);
    rootLayout->addWidget(m_headerSpacer);

    // 2. 4x3 Game Grid section
    m_gridContainer = new QWidget(this);
    m_gridContainer->setAttribute(Qt::WA_TranslucentBackground);
    auto* grid = new QGridLayout(m_gridContainer);
    grid->setContentsMargins(68, 4, 68, 6);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(11);

    const auto& games = allGames();
    for (int i = 0; i < games.size(); ++i) {
        auto* card = new GameCardWidget(games[i], m_gridContainer);
        connect(card, &GameCardWidget::cardClicked, this, &HomeWidget::gameSelected);
        connect(card, &GameCardWidget::cardHovered, this, [this](const GameInfo& info) {
            if (m_footerBanner) {
                m_footerBanner->setBannerText(info.title);
            }
        });
        connect(card, &GameCardWidget::cardUnhovered, this, [this]() {
            if (m_footerBanner) {
                m_footerBanner->setBannerText(QStringLiteral("Choose Your Game"));
            }
        });

        const int row = i / 4;
        const int col = i % 4;
        grid->addWidget(card, row, col);
        m_cards.append(card);
    }

    for (int r = 0; r < 3; ++r) {
        grid->setRowStretch(r, 1);
    }
    for (int c = 0; c < 4; ++c) {
        grid->setColumnStretch(c, 1);
    }

    rootLayout->addWidget(m_gridContainer, 1);

    // 3. Footer section
    m_footerContainer = new QWidget(this);
    m_footerContainer->setAttribute(Qt::WA_TranslucentBackground);
    auto* footerLayout = new QHBoxLayout(m_footerContainer);
    footerLayout->setContentsMargins(16, 2, 16, 8);
    footerLayout->setSpacing(12);

    m_settingsBtn = new WoodenIconButton(QStringLiteral(":/assets/images/Icons/settings.webp"),
                                         WoodenIconButton::CustomIcon::None,
                                         m_footerContainer);
    m_settingsBtn->setToolTip(QStringLiteral("Settings"));
    connect(m_settingsBtn, &QAbstractButton::clicked, this, &HomeWidget::settingsRequested);

    m_homeBtn = new WoodenIconButton(QStringLiteral(":/assets/images/Icons/button.webp"),
                                     WoodenIconButton::CustomIcon::Home,
                                     m_footerContainer);
    m_homeBtn->setToolTip(QStringLiteral("Cover Page"));
    connect(m_homeBtn, &QAbstractButton::clicked, this, &HomeWidget::homeRequested);

    m_footerBanner = new WoodenBannerButton(QStringLiteral(":/assets/images/Icons/footer-banner.webp"),
                                            QStringLiteral("Choose Your Game"),
                                            false,
                                            m_footerContainer);
    m_footerBanner->setStretchBanner(true);

    m_footerRightSpacer = new QWidget(m_footerContainer);
    m_footerRightSpacer->setAttribute(Qt::WA_TranslucentBackground);
    m_footerRightSpacer->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_closeBtn = new WoodenIconButton(QStringLiteral(":/assets/images/Icons/close.webp"),
                                      WoodenIconButton::CustomIcon::None,
                                      m_footerContainer);
    m_closeBtn->setToolTip(QStringLiteral("Exit Application"));
    connect(m_closeBtn, &QAbstractButton::clicked, this, &HomeWidget::closeRequested);

    footerLayout->addWidget(m_settingsBtn, 0, Qt::AlignVCenter | Qt::AlignLeft);
    footerLayout->addWidget(m_homeBtn, 0, Qt::AlignVCenter | Qt::AlignLeft);
    footerLayout->addStretch(1);
    footerLayout->addWidget(m_footerBanner, 0, Qt::AlignCenter);
    footerLayout->addStretch(1);
    footerLayout->addWidget(m_footerRightSpacer, 0, Qt::AlignVCenter);
    footerLayout->addWidget(m_closeBtn, 0, Qt::AlignVCenter | Qt::AlignRight);

    rootLayout->addWidget(m_footerContainer);

    m_plaquesOverlay = new HomePlaquesOverlay(this);
    m_plaquesOverlay->show();
    connect(&ScoreTracker::instance(), &ScoreTracker::stateChanged, this, [this]() {
        updateScorePlaquesGeometry();
    });

    updateResponsiveGeometry();
}

void HomeWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    updateResponsiveGeometry();
}

void HomeWidget::updateScorePlaquesGeometry() {
    if (!m_plaquesOverlay) {
        return;
    }
    m_plaquesOverlay->setGeometry(rect());
    m_plaquesOverlay->setVisible(ScoreTracker::instance().isActive());
    // Z-order: grid < plaques < headerSpacer (so top strings pass underneath main-titles & XO/OX)
    if (m_gridContainer) {
        m_gridContainer->lower();
    }
    if (m_plaquesOverlay) {
        m_plaquesOverlay->raise();
    }
    if (m_headerSpacer) {
        m_headerSpacer->raise();
    }
    if (m_footerContainer) {
        m_footerContainer->raise();
    }
    m_plaquesOverlay->update();
}

void HomeWidget::updateResponsiveGeometry() {
    const int w = std::max(width(), 640);
    const int h = std::max(height(), 360);

    const int headerH = std::max(115, static_cast<int>(h * 0.205));
    const int footerH = std::max(54, static_cast<int>(h * 0.100));

    if (m_headerSpacer) {
        m_headerSpacer->setFixedHeight(headerH);
    }
    if (m_footerContainer) {
        m_footerContainer->setFixedHeight(footerH);
    }

    if (m_gridContainer && m_gridContainer->layout()) {
        auto* grid = static_cast<QGridLayout*>(m_gridContainer->layout());
        const int sideMargin = std::max(46, static_cast<int>(w * 0.058));
        grid->setContentsMargins(sideMargin, 2, sideMargin, 4);
        grid->setHorizontalSpacing(std::max(10, static_cast<int>(w * 0.014)));
        grid->setVerticalSpacing(std::max(6, static_cast<int>(h * 0.014)));
    }

    const int btnSide = std::max(44, static_cast<int>(footerH * 0.86));
    if (m_settingsBtn) {
        m_settingsBtn->setFixedSize(btnSide, btnSide);
    }
    if (m_homeBtn) {
        m_homeBtn->setFixedSize(btnSide, btnSide);
    }
    if (m_footerRightSpacer) {
        m_footerRightSpacer->setFixedSize(btnSide, btnSide);
    }
    if (m_closeBtn) {
        m_closeBtn->setFixedSize(btnSide, btnSide);
    }
    if (m_footerBanner) {
        // ~30.5% window width (~390px at 1280px), height ~8.4% (~60px at 720px), ~20px font
        const int bannerW = std::max(300, static_cast<int>(w * 0.305));
        const int bannerH = std::max(44, static_cast<int>(h * 0.084));
        m_footerBanner->setFixedSize(bannerW, bannerH);
        m_footerBanner->setFixedFontPx(std::max(15, static_cast<int>(w * 0.0156)));
    }

    updateScorePlaquesGeometry();
}

void HomeWidget::paintEvent(QPaintEvent*) {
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
