#include "GameCardWidget.h"
#include "AssetLoader.h"
#include "SoundManager.h"
#include "WoodenWidgets.h"

#include <QElapsedTimer>
#include <QEnterEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <algorithm>

GameCardWidget::GameCardWidget(const GameInfo& info, QWidget* parent)
    : QWidget(parent),
      m_info(info) {
    setCursor(Qt::PointingHandCursor);
    setMouseTracking(true);
    setAttribute(Qt::WA_TranslucentBackground);

    m_hoverAnim = new QVariantAnimation(this);
    m_hoverAnim->setDuration(140);
    m_hoverAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_hoverAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& val) {
        m_hoverProgress = val.toReal();
        update();
    });
}

void GameCardWidget::enterEvent(QEnterEvent* event) {
    m_hovered = true;
    m_hoverAnim->stop();
    m_hoverAnim->setStartValue(m_hoverProgress);
    m_hoverAnim->setEndValue(1.0);
    m_hoverAnim->start();

    static QElapsedTimer s_hoverCooldown;
    if (!s_hoverCooldown.isValid() || s_hoverCooldown.elapsed() > 90) {
        s_hoverCooldown.restart();
        SoundManager::instance().playSfx(SoundManager::Sfx::UiClick);
    }

    emit cardHovered(m_info);
    QWidget::enterEvent(event);
}

void GameCardWidget::leaveEvent(QEvent* event) {
    m_hovered = false;
    m_pressed = false;
    m_hoverAnim->stop();
    m_hoverAnim->setStartValue(m_hoverProgress);
    m_hoverAnim->setEndValue(0.0);
    m_hoverAnim->start();

    emit cardUnhovered();
    QWidget::leaveEvent(event);
}

void GameCardWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_pressed = true;
        update();
    }
    QWidget::mousePressEvent(event);
}

void GameCardWidget::mouseReleaseEvent(QMouseEvent* event) {
    const bool wasPressed = m_pressed;
    m_pressed = false;
    update();
    if (wasPressed && event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        SoundManager::instance().playSfx(SoundManager::Sfx::UiClick);
        emit cardClicked(m_info);
    }
    QWidget::mouseReleaseEvent(event);
}

void GameCardWidget::paintStyledCard(QPainter& p,
                                     const QRectF& cardRect,
                                     const GameInfo& info,
                                     qreal hoverProgress,
                                     bool showBanner) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const qreal radius = std::min(18.0, cardRect.height() * 0.11);

    // Soft drop shadow & warm hover glow
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x5A, 0x31, 0x14, 52 + static_cast<int>(28 * hoverProgress)));
    p.drawRoundedRect(cardRect.translated(0.0, 3.5), radius, radius);

    if (hoverProgress > 0.02) {
        QColor glow(0xE8, 0xA8, 0x49, static_cast<int>(120 * hoverProgress));
        p.setPen(QPen(glow, 5.0));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(cardRect.adjusted(-1.5, -1.5, 1.5, 1.5), radius + 1.5, radius + 1.5);
    }

    // Paint the empty wooden card frame asset directly (no flat fill or CSS border)
    const QPixmap framePm = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/Icons/card_frame_empty.webp"), true, 768);
    if (!framePm.isNull()) {
        p.drawPixmap(cardRect.toRect(), framePm);
    }

    const QPixmap bannerPm = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/Icons/game-title-banner.webp"), true, 768);

    QRectF bannerRect;
    if (showBanner) {
        const qreal targetW = cardRect.width() * 0.83;
        const qreal targetH = std::max(24.0, cardRect.height() * 0.23);
        const qreal bottomInset = std::max(2.5, cardRect.height() * 0.025); // ~4px flush at bottom
        bannerRect = QRectF(cardRect.center().x() - targetW * 0.5,
                            cardRect.bottom() - bottomInset - targetH,
                            targetW,
                            targetH);
    }

    // Clip preview inside the inner tray of card_frame_empty
    QPainterPath trayClip;
    trayClip.addRoundedRect(cardRect.adjusted(4.0, 4.0, -4.0, -3.0), radius - 2.0, radius - 2.0);
    p.save();
    p.setClipPath(trayClip);

    // Center game preview in upper cream tray with comfortable padding so it never touches the wooden rim
    const qreal padX = cardRect.width() * 0.095;
    const qreal padTop = cardRect.height() * 0.055;
    const qreal bottomLimit = showBanner
                                  ? (bannerRect.top() + bannerRect.height() * 0.28)
                                  : (cardRect.bottom() - cardRect.height() * 0.11);
    const QRectF previewArea(cardRect.left() + padX,
                             cardRect.top() + padTop,
                             cardRect.width() - 2.0 * padX,
                             std::max(16.0, bottomLimit - (cardRect.top() + padTop)));

    const QPixmap previewPm = AssetLoader::instance().loadPixmap(info.previewResource, true, 768);
    if (!previewPm.isNull()) {
        const qreal imgScale = 1.0 + 0.035 * hoverProgress;
        QSizeF pSize(previewPm.size());
        pSize.scale(previewArea.width() * imgScale, previewArea.height() * imgScale, Qt::KeepAspectRatio);
        const QRectF drawPreview(previewArea.center().x() - pSize.width() * 0.5,
                                 previewArea.center().y() - pSize.height() * 0.5,
                                 pSize.width(),
                                 pSize.height());
        p.drawPixmap(drawPreview.toRect(), previewPm);
    }
    p.restore(); // unclip tray

    // Draw 83%-wide game-title-banner flush against bottom of the card
    if (showBanner) {
        if (!bannerPm.isNull()) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0x3D, 0x1E, 0x09, 55));
            p.drawRoundedRect(bannerRect.translated(0.0, 1.0),
                              bannerRect.height() * 0.45,
                              bannerRect.height() * 0.45);
            UiTheme::drawHorizontalThreeSlice(p, bannerRect, bannerPm, 0.16);
        }

        const QRectF labelRect = bannerRect.adjusted(bannerRect.width() * 0.12,
                                                   bannerRect.height() * 0.08,
                                                   -bannerRect.width() * 0.12,
                                                   -bannerRect.height() * 0.12);
        const int labelPx = std::max(11, static_cast<int>(cardRect.height() * 0.105));
        UiTheme::drawShadowedText(p,
                                  labelRect,
                                  info.title,
                                  UiTheme::uiFont(labelPx, QFont::Bold),
                                  UiTheme::CreamText,
                                  UiTheme::ShadowBrown,
                                  QPointF(0.0, 1.2));
    }

    p.restore();
}

void GameCardWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const qreal liftY = m_pressed ? 1.0 : (-3.0 * m_hoverProgress);
    const QRectF cardRect = QRectF(rect()).adjusted(4.0, 5.0 + liftY, -4.0, -5.0 + liftY);
    paintStyledCard(p, cardRect, m_info, m_hoverProgress, true);
}
