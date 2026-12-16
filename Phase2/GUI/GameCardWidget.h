#pragma once

#include "GameInfo.h"

#include <QRectF>
#include <QWidget>

class QPainter;
class QVariantAnimation;

class GameCardWidget : public QWidget {
    Q_OBJECT
public:
    explicit GameCardWidget(const GameInfo& info, QWidget* parent = nullptr);

    const GameInfo& gameInfo() const { return m_info; }

    static void paintStyledCard(QPainter& p,
                                const QRectF& cardRect,
                                const GameInfo& info,
                                qreal hoverProgress = 0.0,
                                bool showBanner = true);

    QSize sizeHint() const override { return QSize(248, 152); }
    QSize minimumSizeHint() const override { return QSize(172, 106); }

signals:
    void cardClicked(const GameInfo& info);
    void cardHovered(const GameInfo& info);
    void cardUnhovered();

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    GameInfo m_info;
    bool m_hovered = false;
    bool m_pressed = false;
    qreal m_hoverProgress = 0.0;
    QVariantAnimation* m_hoverAnim = nullptr;
};
