#include "WoodenWidgets.h"
#include "AssetLoader.h"

#include <QEnterEvent>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPainterPath>
#include <QPolygonF>
#include <QVariantAnimation>
#include <algorithm>
#include <cmath>

namespace UiTheme {

QFont uiFont(int pixelSize, QFont::Weight weight) {
    static QString s_chosenFamily;
    if (s_chosenFamily.isEmpty()) {
        const QStringList candidates = {
            QStringLiteral("Nunito"),
            QStringLiteral("Fredoka"),
            QStringLiteral("Baloo 2"),
            QStringLiteral("Arial Rounded MT Bold"),
            QStringLiteral("Quicksand"),
            QStringLiteral("Trebuchet MS"),
            QStringLiteral("Segoe UI")
        };
        const QStringList installed = QFontDatabase::families();
        for (const QString& cand : candidates) {
            if (installed.contains(cand, Qt::CaseInsensitive)) {
                s_chosenFamily = cand;
                break;
            }
        }
        if (s_chosenFamily.isEmpty()) {
            s_chosenFamily = QStringLiteral("Segoe UI");
        }
    }

    QFont f(s_chosenFamily);
    f.setPixelSize(std::max(10, pixelSize));
    f.setWeight(weight);
    f.setStyleStrategy(QFont::PreferAntialias);
    return f;
}

QFont displayFont(int pixelSize) {
    static QString s_displayFamily;
    if (s_displayFamily.isEmpty()) {
        const QStringList candidates = {
            QStringLiteral("Fredoka"),
            QStringLiteral("Baloo 2"),
            QStringLiteral("Arial Rounded MT Bold"),
            QStringLiteral("Cooper Black"),
            QStringLiteral("Trebuchet MS"),
            QStringLiteral("Segoe UI")
        };
        const QStringList installed = QFontDatabase::families();
        for (const QString& cand : candidates) {
            if (installed.contains(cand, Qt::CaseInsensitive)) {
                s_displayFamily = cand;
                break;
            }
        }
        if (s_displayFamily.isEmpty()) {
            s_displayFamily = QStringLiteral("Segoe UI");
        }
    }

    QFont f(s_displayFamily);
    f.setPixelSize(std::max(10, pixelSize));
    f.setWeight(QFont::Bold);
    f.setStyleStrategy(QFont::PreferAntialias);
    return f;
}

void drawOutlinedText(QPainter& p,
                      const QRectF& rect,
                      const QString& text,
                      const QFont& font,
                      const QColor& fillColor,
                      const QColor& outlineColor,
                      qreal outlineWidth,
                      const QPointF& shadowOffset) {
    if (text.isEmpty() || rect.isEmpty()) {
        return;
    }

    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    QFont scaled = font;
    QFontMetricsF fm(scaled);
    qreal textWidth = fm.horizontalAdvance(text);
    const qreal maxW = rect.width() * 0.94;
    if (textWidth > maxW && textWidth > 1.0) {
        const int newPx = std::max(10, static_cast<int>(scaled.pixelSize() * (maxW / textWidth)));
        scaled.setPixelSize(newPx);
        fm = QFontMetricsF(scaled);
        textWidth = fm.horizontalAdvance(text);
    }

    const qreal baselineX = rect.center().x() - textWidth * 0.5;
    const qreal baselineY = rect.center().y() + (fm.ascent() - fm.descent()) * 0.5;

    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    path.addText(baselineX, baselineY, scaled, text);

    if (!shadowOffset.isNull()) {
        QPainterPath shadowPath = path.translated(shadowOffset);
        QColor shadowCol = outlineColor;
        shadowCol.setAlpha(185);
        QPen shadowPen(shadowCol, outlineWidth + 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.strokePath(shadowPath, shadowPen);
        p.fillPath(shadowPath, shadowCol);
    }

    if (outlineWidth > 0.0) {
        QPen outlinePen(outlineColor, outlineWidth * 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.strokePath(path, outlinePen);
    }

    p.fillPath(path, fillColor);
    p.restore();
}

void drawArchedOutlinedText(QPainter& p,
                            const QRectF& rect,
                            const QString& text,
                            const QFont& font,
                            const QColor& fillColor,
                            const QColor& outlineColor,
                            qreal outlineWidth,
                            qreal archLiftPx,
                            const QPointF& shadowOffset) {
    if (text.isEmpty() || rect.isEmpty()) {
        return;
    }

    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    QFont scaled = font;
    QFontMetricsF fm(scaled);
    qreal totalWidth = fm.horizontalAdvance(text);
    const qreal maxW = rect.width() * 0.94;
    if (totalWidth > maxW && totalWidth > 1.0) {
        const int newPx = std::max(10, static_cast<int>(scaled.pixelSize() * (maxW / totalWidth)));
        scaled.setPixelSize(newPx);
        fm = QFontMetricsF(scaled);
        totalWidth = fm.horizontalAdvance(text);
    }

    // Build combined arched QPainterPath so outline/shadow join seamlessly
    const qreal startX = rect.center().x() - totalWidth * 0.5;
    const qreal baseCenterY = rect.center().y() + (fm.ascent() - fm.descent()) * 0.5 + archLiftPx * 0.35;
    const qreal halfSpan = std::max(1.0, totalWidth * 0.5);

    QPainterPath combined;
    combined.setFillRule(Qt::WindingFill);
    qreal cursorX = 0.0;
    for (int i = 0; i < text.size(); ++i) {
        const QString ch = text.mid(i, 1);
        const qreal adv = fm.horizontalAdvance(ch);
        const qreal charMid = cursorX + adv * 0.5;
        const qreal u = (charMid - halfSpan) / halfSpan; // -1 .. +1
        const qreal yOffset = -archLiftPx * (1.0 - u * u);
        // Derivative of y(x) = -archLift * (1 - ((x-cx)/halfSpan)^2):
        // dy/dx = 2 * archLift * u / halfSpan
        const qreal slope = (2.0 * archLiftPx * u) / halfSpan;
        const qreal angleDeg = std::atan(slope) * (180.0 / 3.14159265358979323846);

        QPainterPath glyph;
        glyph.addText(-adv * 0.5, 0.0, scaled, ch);

        QTransform xform;
        xform.translate(startX + charMid, baseCenterY + yOffset);
        xform.rotate(angleDeg);
        combined.addPath(xform.map(glyph));

        cursorX += adv;
    }

    if (!shadowOffset.isNull()) {
        QPainterPath shadowPath = combined.translated(shadowOffset);
        QColor shadowCol = outlineColor;
        shadowCol.setAlpha(185);
        QPen shadowPen(shadowCol, outlineWidth + 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.strokePath(shadowPath, shadowPen);
        p.fillPath(shadowPath, shadowCol);
    }

    if (outlineWidth > 0.0) {
        QPen outlinePen(outlineColor, outlineWidth * 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.strokePath(combined, outlinePen);
    }

    p.fillPath(combined, fillColor);
    p.restore();
}

void drawShadowedText(QPainter& p,
                      const QRectF& rect,
                      const QString& text,
                      const QFont& font,
                      const QColor& fillColor,
                      const QColor& shadowColor,
                      const QPointF& shadowOffset,
                      Qt::Alignment alignment) {
    if (text.isEmpty() || rect.isEmpty()) {
        return;
    }

    p.save();
    p.setRenderHint(QPainter::TextAntialiasing, true);

    QFont scaled = font;
    QFontMetricsF fm(scaled);
    const qreal textWidth = fm.horizontalAdvance(text);
    const qreal maxW = rect.width() * 0.96;
    if (textWidth > maxW && textWidth > 1.0) {
        const int newPx = std::max(9, static_cast<int>(scaled.pixelSize() * (maxW / textWidth)));
        scaled.setPixelSize(newPx);
    }

    p.setFont(scaled);
    if (!shadowOffset.isNull()) {
        p.setPen(shadowColor);
        p.drawText(rect.translated(shadowOffset), static_cast<int>(alignment | Qt::TextSingleLine), text);
    }
    p.setPen(fillColor);
    p.drawText(rect, static_cast<int>(alignment | Qt::TextSingleLine), text);
    p.restore();
}

void drawArchedShadowedText(QPainter& p,
                            const QRectF& rect,
                            const QString& text,
                            const QFont& font,
                            const QColor& fillColor,
                            const QColor& shadowColor,
                            qreal archLiftPx,
                            const QPointF& shadowOffset) {
    if (text.isEmpty() || rect.isEmpty()) {
        return;
    }

    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    QFont scaled = font;
    QFontMetricsF fm(scaled);
    qreal totalWidth = fm.horizontalAdvance(text);
    const qreal maxW = rect.width() * 0.94;
    if (totalWidth > maxW && totalWidth > 1.0) {
        const int newPx = std::max(9, static_cast<int>(scaled.pixelSize() * (maxW / totalWidth)));
        scaled.setPixelSize(newPx);
        fm = QFontMetricsF(scaled);
        totalWidth = fm.horizontalAdvance(text);
    }

    const qreal startX = rect.center().x() - totalWidth * 0.5;
    const qreal baseCenterY = rect.center().y() + (fm.ascent() - fm.descent()) * 0.5 + archLiftPx * 0.35;
    const qreal halfSpan = std::max(1.0, totalWidth * 0.5);

    QPainterPath combined;
    combined.setFillRule(Qt::WindingFill);
    qreal cursorX = 0.0;
    for (int i = 0; i < text.size(); ++i) {
        const QString ch = text.mid(i, 1);
        const qreal adv = fm.horizontalAdvance(ch);
        const qreal charMid = cursorX + adv * 0.5;
        const qreal u = (charMid - halfSpan) / halfSpan;
        const qreal yOffset = -archLiftPx * (1.0 - u * u);
        const qreal slope = (2.0 * archLiftPx * u) / halfSpan;
        const qreal angleDeg = std::atan(slope) * (180.0 / 3.14159265358979323846);

        QPainterPath glyph;
        glyph.addText(-adv * 0.5, 0.0, scaled, ch);

        QTransform xform;
        xform.translate(startX + charMid, baseCenterY + yOffset);
        xform.rotate(angleDeg);
        combined.addPath(xform.map(glyph));

        cursorX += adv;
    }

    if (!shadowOffset.isNull()) {
        p.fillPath(combined.translated(shadowOffset), shadowColor);
    }
    p.fillPath(combined, fillColor);
    p.restore();
}

void drawHorizontalThreeSlice(QPainter& p,
                              const QRectF& drawRect,
                              const QPixmap& pm,
                              qreal capFraction) {
    if (pm.isNull() || pm.width() <= 0 || pm.height() <= 0 || drawRect.isEmpty()) {
        return;
    }

    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const int srcW = pm.width();
    const int srcH = pm.height();
    const int srcCapW = std::max(1, static_cast<int>(srcW * std::clamp(capFraction, 0.05, 0.45)));
    const int srcMidW = std::max(1, srcW - 2 * srcCapW);

    const qreal dstCapW = std::min(drawRect.width() * 0.40,
                                   drawRect.height() * (static_cast<qreal>(srcCapW) / srcH));
    const qreal dstMidW = std::max(0.0, drawRect.width() - 2.0 * dstCapW);

    p.drawPixmap(QRectF(drawRect.left(), drawRect.top(), dstCapW, drawRect.height()),
                 pm,
                 QRectF(0, 0, srcCapW, srcH));
    if (dstMidW > 0.5) {
        p.drawPixmap(QRectF(drawRect.left() + dstCapW - 0.5, drawRect.top(), dstMidW + 1.0, drawRect.height()),
                     pm,
                     QRectF(srcCapW, 0, srcMidW, srcH));
    }
    p.drawPixmap(QRectF(drawRect.right() - dstCapW, drawRect.top(), dstCapW, drawRect.height()),
                 pm,
                 QRectF(srcW - srcCapW, 0, srcCapW, srcH));

    p.restore();
}

} // namespace UiTheme

// ---------------------------------------------------------------------------
// WoodenIconButton
// ---------------------------------------------------------------------------

WoodenIconButton::WoodenIconButton(const QString& iconResource,
                                   CustomIcon customIcon,
                                   QWidget* parent)
    : QAbstractButton(parent),
      m_iconResource(iconResource),
      m_customIcon(customIcon) {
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

void WoodenIconButton::setCustomIcon(CustomIcon icon) {
    if (m_customIcon != icon) {
        m_customIcon = icon;
        update();
    }
}

void WoodenIconButton::setSelected(bool selected) {
    if (m_selected != selected) {
        m_selected = selected;
        update();
    }
}

void WoodenIconButton::enterEvent(QEnterEvent* event) {
    if (isEnabled()) {
        m_hovered = true;
        m_hoverAnim->stop();
        m_hoverAnim->setStartValue(m_hoverProgress);
        m_hoverAnim->setEndValue(1.0);
        m_hoverAnim->start();
        emit hoveredChanged(true);
    }
    QAbstractButton::enterEvent(event);
}

void WoodenIconButton::leaveEvent(QEvent* event) {
    m_hovered = false;
    m_pressed = false;
    m_hoverAnim->stop();
    m_hoverAnim->setStartValue(m_hoverProgress);
    m_hoverAnim->setEndValue(0.0);
    m_hoverAnim->start();
    emit hoveredChanged(false);
    QAbstractButton::leaveEvent(event);
}

void WoodenIconButton::mousePressEvent(QMouseEvent* event) {
    if (!isEnabled()) {
        event->ignore();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        m_pressed = true;
        update();
    }
    QAbstractButton::mousePressEvent(event);
}

void WoodenIconButton::mouseReleaseEvent(QMouseEvent* event) {
    if (!isEnabled()) {
        m_pressed = false;
        event->ignore();
        return;
    }
    const bool wasPressed = m_pressed;
    m_pressed = false;
    update();
    if (wasPressed && event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        if (m_playClickSound) {
            SoundManager::instance().playSfx(m_clickSfx);
        }
    }
    QAbstractButton::mouseReleaseEvent(event);
}

void WoodenIconButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    if (!isEnabled()) {
        p.setOpacity(0.46);
    }

    const qreal side = std::min(width(), height()) * 0.86;
    const QPointF center(width() * 0.5, height() * 0.5);
    const qreal scale = (!isEnabled()) ? 1.0 : (m_pressed ? 0.94 : (1.0 + 0.07 * m_hoverProgress));
    const qreal drawSide = side * scale;
    const QRectF drawRect(center.x() - drawSide * 0.5,
                          center.y() - drawSide * 0.5,
                          drawSide,
                          drawSide);

    if (m_selected || m_hoverProgress > 0.05) {
        QColor halo = UiTheme::GoldGlow;
        const int alpha = m_selected ? 220 : static_cast<int>(130 * m_hoverProgress);
        halo.setAlpha(alpha);
        p.setPen(QPen(halo, m_selected ? 4.0 : 2.8));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(drawRect.adjusted(-2.5, -2.5, 2.5, 2.5));
    }

    const QPixmap pm = AssetLoader::instance().loadPixmap(m_iconResource, true, 512);
    if (!pm.isNull()) {
        p.drawPixmap(drawRect.toRect(), pm);
    }

    if (m_customIcon != CustomIcon::None) {
        const qreal iconSide = drawSide * 0.50;
        const QRectF iconRect(center.x() - iconSide * 0.5,
                              center.y() - iconSide * 0.5,
                              iconSide,
                              iconSide);
        drawVectorIcon(p, iconRect);
    }
}

void WoodenIconButton::drawVectorIcon(QPainter& p, const QRectF& targetRect) const {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    const QColor fg = UiTheme::EngravedText;
    const QColor subtleHi(0xFF, 0xEA, 0xCB, 110);

    auto drawPathBoth = [&](const QPainterPath& path) {
        p.save();
        p.translate(0.0, 1.0);
        p.fillPath(path, subtleHi);
        p.restore();
        p.fillPath(path, fg);
    };

    const qreal x = targetRect.left();
    const qreal y = targetRect.top();
    const qreal w = targetRect.width();
    const qreal h = targetRect.height();

    switch (m_customIcon) {
    case CustomIcon::HumanVsHuman: {
        // Two person silhouettes side by side
        QPainterPath path;
        // Left person (slightly in front)
        path.addEllipse(QPointF(x + w * 0.34, y + h * 0.30), w * 0.14, h * 0.14);
        QPainterPath body1;
        body1.moveTo(x + w * 0.11, y + h * 0.84);
        body1.quadTo(x + w * 0.11, y + h * 0.52, x + w * 0.34, y + h * 0.52);
        body1.quadTo(x + w * 0.57, y + h * 0.52, x + w * 0.57, y + h * 0.84);
        body1.closeSubpath();
        path.addPath(body1);

        // Right person
        path.addEllipse(QPointF(x + w * 0.67, y + h * 0.33), w * 0.125, h * 0.125);
        QPainterPath body2;
        body2.moveTo(x + w * 0.50, y + h * 0.84);
        body2.quadTo(x + w * 0.52, y + h * 0.54, x + w * 0.68, y + h * 0.54);
        body2.quadTo(x + w * 0.88, y + h * 0.54, x + w * 0.88, y + h * 0.84);
        body2.closeSubpath();
        path.addPath(body2);

        drawPathBoth(path);
        break;
    }
    case CustomIcon::HumanVsComputer: {
        // Crisp retro desktop monitor + stand + screen symbol
        const qreal stroke = std::max(2.0, w * 0.085);
        QRectF monitor(x + w * 0.10, y + h * 0.14, w * 0.80, h * 0.54);
        p.setPen(QPen(fg, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(monitor, w * 0.09, w * 0.09);

        // Stand neck and base
        p.drawLine(QPointF(x + w * 0.50, y + h * 0.68), QPointF(x + w * 0.50, y + h * 0.83));
        p.drawLine(QPointF(x + w * 0.28, y + h * 0.84), QPointF(x + w * 0.72, y + h * 0.84));

        // Inner CPU chip / prompt mark
        QRectF inner(x + w * 0.30, y + h * 0.29, w * 0.40, h * 0.24);
        p.setBrush(fg);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(inner, w * 0.04, w * 0.04);
        break;
    }
    case CustomIcon::HumanVsAI: {
        // AI Neural / Sparkle Bot emblem: rounded bot head + antenna + sparkle eyes
        const qreal stroke = std::max(2.0, w * 0.08);
        p.setPen(QPen(fg, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);

        // Antenna
        p.drawLine(QPointF(x + w * 0.50, y + h * 0.12), QPointF(x + w * 0.50, y + h * 0.26));
        p.setBrush(fg);
        p.drawEllipse(QPointF(x + w * 0.50, y + h * 0.10), w * 0.06, h * 0.06);

        // Bot head
        p.setBrush(Qt::NoBrush);
        QRectF head(x + w * 0.14, y + h * 0.28, w * 0.72, h * 0.52);
        p.drawRoundedRect(head, w * 0.16, w * 0.16);

        // Side ears
        p.drawLine(QPointF(x + w * 0.06, y + h * 0.46), QPointF(x + w * 0.06, y + h * 0.62));
        p.drawLine(QPointF(x + w * 0.94, y + h * 0.46), QPointF(x + w * 0.94, y + h * 0.62));

        // 4-point AI sparkle inside visor + glowing eye dot
        QPainterPath star;
        const QPointF sc(x + w * 0.36, y + h * 0.53);
        const qreal sr = w * 0.12;
        star.moveTo(sc.x(), sc.y() - sr);
        star.quadTo(sc.x(), sc.y(), sc.x() + sr, sc.y());
        star.quadTo(sc.x(), sc.y(), sc.x(), sc.y() + sr);
        star.quadTo(sc.x(), sc.y(), sc.x() - sr, sc.y());
        star.quadTo(sc.x(), sc.y(), sc.x(), sc.y() - sr);
        p.setPen(Qt::NoPen);
        p.setBrush(fg);
        p.drawPath(star);
        p.drawEllipse(QPointF(x + w * 0.66, y + h * 0.53), w * 0.075, h * 0.075);
        break;
    }
    case CustomIcon::SoundOn: {
        QPainterPath spk;
        spk.moveTo(x + w * 0.12, y + h * 0.38);
        spk.lineTo(x + w * 0.30, y + h * 0.38);
        spk.lineTo(x + w * 0.52, y + h * 0.18);
        spk.lineTo(x + w * 0.52, y + h * 0.82);
        spk.lineTo(x + w * 0.30, y + h * 0.62);
        spk.lineTo(x + w * 0.12, y + h * 0.62);
        spk.closeSubpath();
        drawPathBoth(spk);

        const qreal stroke = std::max(2.0, w * 0.085);
        p.setPen(QPen(fg, stroke, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(x + w * 0.44, y + h * 0.32, w * 0.28, h * 0.36), -45 * 16, 90 * 16);
        p.drawArc(QRectF(x + w * 0.40, y + h * 0.18, w * 0.48, h * 0.64), -48 * 16, 96 * 16);
        break;
    }
    case CustomIcon::SoundMuted: {
        QPainterPath spk;
        spk.moveTo(x + w * 0.10, y + h * 0.38);
        spk.lineTo(x + w * 0.28, y + h * 0.38);
        spk.lineTo(x + w * 0.50, y + h * 0.18);
        spk.lineTo(x + w * 0.50, y + h * 0.82);
        spk.lineTo(x + w * 0.28, y + h * 0.62);
        spk.lineTo(x + w * 0.10, y + h * 0.62);
        spk.closeSubpath();
        drawPathBoth(spk);

        const qreal stroke = std::max(2.2, w * 0.095);
        p.setPen(QPen(QColor(0x9C, 0x2B, 0x1E), stroke, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(x + w * 0.62, y + h * 0.34), QPointF(x + w * 0.88, y + h * 0.66));
        p.drawLine(QPointF(x + w * 0.88, y + h * 0.34), QPointF(x + w * 0.62, y + h * 0.66));
        break;
    }
    case CustomIcon::Restart: {
        // Bold high-contrast circular refresh arrow with subtle engraved cream rim
        const qreal stroke = std::max(3.2, w * 0.155);
        const QRectF arcRect(x + w * 0.17, y + h * 0.17, w * 0.66, h * 0.66);

        auto paintRefresh = [&](const QColor& col, const QPointF& offset) {
            p.save();
            p.translate(offset);
            p.setPen(QPen(col, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            // Clockwise refresh sweep leaving clean gap before top-right arrowhead
            p.drawArc(arcRect, 55 * 16, 275 * 16);

            // Crisp clockwise-pointing arrowhead at ~42 deg on the circle
            const qreal rad = 42.0 * (3.14159265358979323846 / 180.0);
            const QPointF tipAnchor(arcRect.center().x() + (arcRect.width() * 0.5) * std::cos(rad),
                                    arcRect.center().y() - (arcRect.height() * 0.5) * std::sin(rad));
            p.translate(tipAnchor);
            p.rotate(48.0);
            QPolygonF head;
            head << QPointF(0.0, h * 0.15)
                 << QPointF(-w * 0.17, -h * 0.11)
                 << QPointF(w * 0.17, -h * 0.11);
            p.setPen(Qt::NoPen);
            p.setBrush(col);
            p.drawPolygon(head);
            p.restore();
        };

        paintRefresh(subtleHi, QPointF(0.0, 1.4));
        paintRefresh(fg, QPointF(0.0, 0.0));
        break;
    }
    case CustomIcon::Undo: {
        // Bold curved left-pointing undo arrow (classic rounded U-bend back step)
        const qreal stroke = std::max(3.2, w * 0.155);

        auto paintUndo = [&](const QColor& col, const QPointF& offset) {
            p.save();
            p.translate(offset);

            QPainterPath curve;
            curve.moveTo(x + w * 0.22, y + h * 0.38);
            curve.lineTo(x + w * 0.58, y + h * 0.38);
            curve.cubicTo(x + w * 0.86, y + h * 0.38,
                          x + w * 0.86, y + h * 0.80,
                          x + w * 0.55, y + h * 0.80);
            curve.lineTo(x + w * 0.30, y + h * 0.80);

            p.setPen(QPen(col, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawPath(curve);

            QPolygonF tip;
            tip << QPointF(x + w * 0.07, y + h * 0.38)
                << QPointF(x + w * 0.35, y + h * 0.16)
                << QPointF(x + w * 0.35, y + h * 0.60);
            p.setPen(Qt::NoPen);
            p.setBrush(col);
            p.drawPolygon(tip);

            p.restore();
        };

        paintUndo(subtleHi, QPointF(0.0, 1.4));
        paintUndo(fg, QPointF(0.0, 0.0));
        break;
    }
    case CustomIcon::Home: {
        // Bold wooden house silhouette with pitched roof, chimney & doorway cutout
        auto buildHouse = [&]() {
            QPainterPath house;
            // Roof + chimney combined
            QPainterPath roof;
            roof.moveTo(x + w * 0.08, y + h * 0.50);
            roof.lineTo(x + w * 0.50, y + h * 0.14);
            roof.lineTo(x + w * 0.67, y + h * 0.285);
            roof.lineTo(x + w * 0.67, y + h * 0.17);
            roof.lineTo(x + w * 0.79, y + h * 0.17);
            roof.lineTo(x + w * 0.79, y + h * 0.39);
            roof.lineTo(x + w * 0.92, y + h * 0.50);
            roof.lineTo(x + w * 0.82, y + h * 0.50);
            roof.lineTo(x + w * 0.82, y + h * 0.86);
            roof.lineTo(x + w * 0.18, y + h * 0.86);
            roof.lineTo(x + w * 0.18, y + h * 0.50);
            roof.closeSubpath();

            // Doorway cutout
            QPainterPath door;
            door.addRoundedRect(QRectF(x + w * 0.39, y + h * 0.56, w * 0.22, h * 0.30),
                                w * 0.05,
                                w * 0.05);
            house = roof.subtracted(door);
            return house;
        };

        const QPainterPath hp = buildHouse();
        p.save();
        p.translate(0.0, 1.4);
        p.fillPath(hp, subtleHi);
        p.restore();
        p.fillPath(hp, fg);
        break;
    }
    case CustomIcon::None:
        break;
    }

    p.restore();
}

// ---------------------------------------------------------------------------
// WoodenBannerButton
// ---------------------------------------------------------------------------

WoodenBannerButton::WoodenBannerButton(const QString& bannerResource,
                                       const QString& text,
                                       bool interactive,
                                       QWidget* parent)
    : QAbstractButton(parent),
      m_bannerResource(bannerResource),
      m_text(text),
      m_interactive(interactive) {
    setMouseTracking(true);
    setAttribute(Qt::WA_TranslucentBackground);
    setCursor(m_interactive ? Qt::PointingHandCursor : Qt::ArrowCursor);

    m_hoverAnim = new QVariantAnimation(this);
    m_hoverAnim->setDuration(140);
    m_hoverAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_hoverAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_hoverProgress = v.toReal();
        update();
    });
}

void WoodenBannerButton::setBannerText(const QString& text) {
    if (m_text != text) {
        m_text = text;
        update();
    }
}

void WoodenBannerButton::setInteractive(bool interactive) {
    m_interactive = interactive;
    setCursor(m_interactive ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void WoodenBannerButton::setSelected(bool selected) {
    if (m_selected != selected) {
        m_selected = selected;
        update();
    }
}

void WoodenBannerButton::enterEvent(QEnterEvent* event) {
    if (m_interactive) {
        m_hovered = true;
        m_hoverAnim->stop();
        m_hoverAnim->setStartValue(m_hoverProgress);
        m_hoverAnim->setEndValue(1.0);
        m_hoverAnim->start();
    }
    QAbstractButton::enterEvent(event);
}

void WoodenBannerButton::leaveEvent(QEvent* event) {
    if (m_interactive) {
        m_hovered = false;
        m_pressed = false;
        m_hoverAnim->stop();
        m_hoverAnim->setStartValue(m_hoverProgress);
        m_hoverAnim->setEndValue(0.0);
        m_hoverAnim->start();
    }
    QAbstractButton::leaveEvent(event);
}

void WoodenBannerButton::mousePressEvent(QMouseEvent* event) {
    if (!m_interactive) {
        event->ignore();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        m_pressed = true;
        update();
    }
    QAbstractButton::mousePressEvent(event);
}

void WoodenBannerButton::mouseReleaseEvent(QMouseEvent* event) {
    if (!m_interactive) {
        event->ignore();
        return;
    }
    const bool wasPressed = m_pressed;
    m_pressed = false;
    update();
    if (wasPressed && event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        SoundManager::instance().playSfx(m_clickSfx);
    }
    QAbstractButton::mouseReleaseEvent(event);
}

void WoodenBannerButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QPixmap pm = AssetLoader::instance().loadPixmap(m_bannerResource, true, 1024);
    if (pm.isNull()) {
        return;
    }

    const qreal scale = m_interactive
                            ? (m_pressed ? 0.96 : (1.0 + 0.03 * m_hoverProgress))
                            : 1.0;

    QRectF drawRect;
    if (m_stretchBanner) {
        const qreal targetW = width() * 0.96 * scale;
        const qreal targetH = height() * 0.94 * scale;
        drawRect = QRectF((width() - targetW) * 0.5,
                          (height() - targetH) * 0.5,
                          targetW,
                          targetH);
    } else {
        QSizeF targetSize(pm.size());
        targetSize.scale(width() * 0.96 * scale, height() * 0.94 * scale, Qt::KeepAspectRatio);
        drawRect = QRectF((width() - targetSize.width()) * 0.5,
                          (height() - targetSize.height()) * 0.5,
                          targetSize.width(),
                          targetSize.height());
    }

    if (m_selected || (m_interactive && m_hoverProgress > 0.05)) {
        QColor halo = UiTheme::GoldGlow;
        halo.setAlpha(m_selected ? 225 : static_cast<int>(130 * m_hoverProgress));
        p.setPen(QPen(halo, m_selected ? 3.5 : 2.5));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(drawRect.adjusted(-2.0, -2.0, 2.0, 2.0),
                          drawRect.height() * 0.45,
                          drawRect.height() * 0.45);
    }

    if (m_stretchBanner) {
        UiTheme::drawHorizontalThreeSlice(p, drawRect, pm, 0.24);
    } else {
        p.drawPixmap(drawRect.toRect(), pm);
    }

    // Keep text safely between the stars/rivets on left & right
    const qreal insetFrac = m_stretchBanner ? 0.14 : 0.17;
    const QRectF textRect = drawRect.adjusted(drawRect.width() * insetFrac,
                                              drawRect.height() * 0.10,
                                              -drawRect.width() * insetFrac,
                                              -drawRect.height() * 0.14);
    const int fontPx = (m_fixedFontPx > 0)
                           ? m_fixedFontPx
                           : std::max(12, static_cast<int>(drawRect.height() * 0.42 * m_fontScale));
    UiTheme::drawShadowedText(p,
                              textRect,
                              m_text,
                              UiTheme::uiFont(fontPx, QFont::Bold),
                              UiTheme::CreamText,
                              UiTheme::ShadowBrown,
                              QPointF(0.0, 1.5));
}

// ---------------------------------------------------------------------------
// FloatingWoodenTooltip
// ---------------------------------------------------------------------------

FloatingWoodenTooltip::FloatingWoodenTooltip(QWidget* parent)
    : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_TranslucentBackground);
    hide();
}

void FloatingWoodenTooltip::showForTarget(const QString& text, const QWidget* target) {
    if (!target || !parentWidget()) {
        return;
    }
    m_text = text;

    const QFont f = UiTheme::uiFont(14, QFont::Bold);
    const QFontMetrics fm(f);
    const int tipW = fm.horizontalAdvance(text) + 28;
    const int tipH = 34 + 8; // +8px arrow

    const QPoint targetTopCenter = target->mapTo(parentWidget(), QPoint(target->width() / 2, 0));
    int x = targetTopCenter.x() - tipW / 2;
    int y = targetTopCenter.y() - tipH - 6;

    x = std::clamp(x, 8, std::max(8, parentWidget()->width() - tipW - 8));
    y = std::max(6, y);

    setGeometry(x, y, tipW, tipH);
    raise();
    show();
    update();
}

void FloatingWoodenTooltip::hideTooltip() {
    hide();
}

void FloatingWoodenTooltip::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bodyRect(1.5, 1.5, width() - 3.0, height() - 10.0);
    const qreal cx = width() * 0.5;

    QPainterPath bubble;
    bubble.addRoundedRect(bodyRect, 10.0, 10.0);

    QPolygonF arrow;
    arrow << QPointF(cx - 7.0, bodyRect.bottom() - 1.0)
          << QPointF(cx + 7.0, bodyRect.bottom() - 1.0)
          << QPointF(cx, height() - 2.0);
    QPainterPath arrowPath;
    arrowPath.addPolygon(arrow);
    bubble = bubble.united(arrowPath);

    p.setPen(QPen(QColor(0xE2, 0xA4, 0x54), 2.0));
    p.setBrush(UiTheme::EngravedText);
    p.drawPath(bubble);

    UiTheme::drawShadowedText(p,
                              bodyRect,
                              m_text,
                              UiTheme::uiFont(14, QFont::Bold),
                              UiTheme::CreamText,
                              UiTheme::ShadowBrown,
                              QPointF(0.0, 1.0));
}
