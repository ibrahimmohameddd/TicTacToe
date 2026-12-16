#pragma once

#include "SoundManager.h"

#include <QAbstractButton>
#include <QColor>
#include <QFont>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QWidget>

class QVariantAnimation;

namespace UiTheme {

inline const QColor Parchment(0xF9, 0xE4, 0xC8);
inline const QColor CardFill(0xFB, 0xE8, 0xCE);
inline const QColor CardBorder(0xA8, 0x64, 0x32);
inline const QColor CardBorderHover(0xCC, 0x7E, 0x34);
inline const QColor DarkWood(0x8B, 0x4D, 0x24);
inline const QColor DeepWood(0x6E, 0x38, 0x18);
inline const QColor EngravedText(0x5A, 0x31, 0x14);
inline const QColor CreamText(0xFF, 0xF6, 0xE5);
inline const QColor ShadowBrown(0x4A, 0x25, 0x0C);
inline const QColor GoldGlow(0xF6, 0xC4, 0x53);

QFont uiFont(int pixelSize, QFont::Weight weight = QFont::Bold);
QFont displayFont(int pixelSize);

void drawOutlinedText(QPainter& p,
                      const QRectF& rect,
                      const QString& text,
                      const QFont& font,
                      const QColor& fillColor,
                      const QColor& outlineColor,
                      qreal outlineWidth,
                      const QPointF& shadowOffset = QPointF(0.0, 2.0));

void drawArchedOutlinedText(QPainter& p,
                            const QRectF& rect,
                            const QString& text,
                            const QFont& font,
                            const QColor& fillColor,
                            const QColor& outlineColor,
                            qreal outlineWidth,
                            qreal archLiftPx,
                            const QPointF& shadowOffset = QPointF(0.0, 2.5));

void drawShadowedText(QPainter& p,
                      const QRectF& rect,
                      const QString& text,
                      const QFont& font,
                      const QColor& fillColor,
                      const QColor& shadowColor,
                      const QPointF& shadowOffset = QPointF(0.0, 1.5),
                      Qt::Alignment alignment = Qt::AlignCenter);

void drawArchedShadowedText(QPainter& p,
                            const QRectF& rect,
                            const QString& text,
                            const QFont& font,
                            const QColor& fillColor,
                            const QColor& shadowColor,
                            qreal archLiftPx,
                            const QPointF& shadowOffset = QPointF(0.0, 1.0));

void drawHorizontalThreeSlice(QPainter& p,
                              const QRectF& drawRect,
                              const QPixmap& pm,
                              qreal capFraction = 0.24);

} // namespace UiTheme

class WoodenIconButton : public QAbstractButton {
    Q_OBJECT
public:
    enum class CustomIcon {
        None,
        HumanVsHuman,
        HumanVsComputer,
        HumanVsAI,
        SoundOn,
        SoundMuted,
        Restart,
        Undo,
        Home
    };

    explicit WoodenIconButton(const QString& iconResource,
                              CustomIcon customIcon = CustomIcon::None,
                              QWidget* parent = nullptr);

    void setCustomIcon(CustomIcon icon);
    CustomIcon customIcon() const { return m_customIcon; }

    void setSelected(bool selected);
    bool isSelected() const { return m_selected; }

    void setClickSfx(SoundManager::Sfx sfx) { m_clickSfx = sfx; }
    void setPlayClickSound(bool play) { m_playClickSound = play; }

    QSize sizeHint() const override { return QSize(56, 56); }

signals:
    void hoveredChanged(bool hovered);

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void drawVectorIcon(QPainter& p, const QRectF& targetRect) const;

    QString m_iconResource;
    CustomIcon m_customIcon = CustomIcon::None;
    bool m_hovered = false;
    bool m_pressed = false;
    bool m_selected = false;
    bool m_playClickSound = true;
    SoundManager::Sfx m_clickSfx = SoundManager::Sfx::UiClick;
    qreal m_hoverProgress = 0.0;
    QVariantAnimation* m_hoverAnim = nullptr;
};

class WoodenBannerButton : public QAbstractButton {
    Q_OBJECT
public:
    explicit WoodenBannerButton(const QString& bannerResource,
                                const QString& text = QString(),
                                bool interactive = true,
                                QWidget* parent = nullptr);

    void setBannerText(const QString& text);
    QString bannerText() const { return m_text; }

    void setInteractive(bool interactive);
    bool isInteractive() const { return m_interactive; }

    void setSelected(bool selected);
    bool isSelected() const { return m_selected; }

    void setFontScale(qreal scale) { m_fontScale = scale; update(); }
    void setFixedFontPx(int px) { m_fixedFontPx = px; update(); }
    void setStretchBanner(bool stretch) { m_stretchBanner = stretch; update(); }
    void setClickSfx(SoundManager::Sfx sfx) { m_clickSfx = sfx; }

    QSize sizeHint() const override { return QSize(280, 56); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QString m_bannerResource;
    QString m_text;
    bool m_interactive = true;
    bool m_hovered = false;
    bool m_pressed = false;
    bool m_selected = false;
    qreal m_fontScale = 1.0;
    int m_fixedFontPx = 0;
    bool m_stretchBanner = false;
    qreal m_hoverProgress = 0.0;
    SoundManager::Sfx m_clickSfx = SoundManager::Sfx::UiClick;
    QVariantAnimation* m_hoverAnim = nullptr;
};

class FloatingWoodenTooltip : public QWidget {
    Q_OBJECT
public:
    explicit FloatingWoodenTooltip(QWidget* parent = nullptr);

    void showForTarget(const QString& text, const QWidget* target);
    void hideTooltip();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_text;
};
