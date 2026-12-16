#pragma once

#include "GameInfo.h"

#include <QWidget>

class FloatingWoodenTooltip;
class QLabel;
class QLineEdit;
class QPropertyAnimation;
class WoodenBannerButton;
class WoodenIconButton;

class GameDrawerOverlay : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal slideProgress READ slideProgress WRITE setSlideProgress)

public:
    explicit GameDrawerOverlay(QWidget* parent = nullptr);

    void openForGame(const GameInfo& info);
    void openImmediatelyForGame(const GameInfo& info);
    void closeDrawer();

    qreal slideProgress() const { return m_slideProgress; }
    void setSlideProgress(qreal progress);

    QString player1Name() const;
    QString player2Name() const;

signals:
    void startGameRequested(const GameInfo& info,
                            GameMode mode,
                            const QString& player1Name,
                            const QString& player2Name);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void updateDrawerGeometry();
    void updateModeSelection(GameMode mode, bool updateNameDefaults = true);
    int drawerHeight() const;

    GameInfo m_game = allGames().first();
    GameMode m_selectedMode = GameMode::HumanVsHuman;
    qreal m_slideProgress = 0.0;
    bool m_closing = false;
    bool m_p1UserEdited = false;
    bool m_p2UserEdited = false;

    QPropertyAnimation* m_anim = nullptr;
    QWidget* m_panel = nullptr;
    QWidget* m_previewCard = nullptr;
    QWidget* m_titleBanner = nullptr;
    QLabel* m_descLabel = nullptr;
    QLineEdit* m_player1Edit = nullptr;
    QLineEdit* m_player2Edit = nullptr;
    WoodenIconButton* m_btnHuman = nullptr;
    WoodenIconButton* m_btnComputer = nullptr;
    WoodenIconButton* m_btnAi = nullptr;
    WoodenBannerButton* m_startBtn = nullptr;
    FloatingWoodenTooltip* m_tooltip = nullptr;
};
