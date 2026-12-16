#pragma once

#include "GameInfo.h"

#include <QVector>
#include <QWidget>

class GameCardWidget;
class WoodenBannerButton;
class WoodenIconButton;

class HomeWidget : public QWidget {
    Q_OBJECT
public:
    explicit HomeWidget(QWidget* parent = nullptr);

signals:
    void gameSelected(const GameInfo& info);
    void homeRequested();
    void settingsRequested();
    void closeRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void updateResponsiveGeometry();
    void updateScorePlaquesGeometry();

    QWidget* m_headerSpacer = nullptr;
    QWidget* m_gridContainer = nullptr;
    QWidget* m_footerContainer = nullptr;
    QWidget* m_plaquesOverlay = nullptr;
    QWidget* m_footerRightSpacer = nullptr;
    WoodenIconButton* m_settingsBtn = nullptr;
    WoodenIconButton* m_homeBtn = nullptr;
    WoodenBannerButton* m_footerBanner = nullptr;
    WoodenIconButton* m_closeBtn = nullptr;
    QVector<GameCardWidget*> m_cards;
};
