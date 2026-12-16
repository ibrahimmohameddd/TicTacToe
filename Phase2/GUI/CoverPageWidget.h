#pragma once

#include <QVector>
#include <QWidget>
#include <memory>

class QAbstractButton;
class QPropertyAnimation;
class QTimer;
class QVariantAnimation;

class CoverPageWidget : public QWidget {
    Q_OBJECT
public:
    explicit CoverPageWidget(QWidget* parent = nullptr);
    ~CoverPageWidget() override;

    void startDemo();
    void stopDemo();
    void seedShowcaseMovesForScreenshot();

signals:
    void startPlayingRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    enum class DemoPhase {
        Idle,
        Playing,
        WinPause,
        Falling,
        ResetPause
    };

    struct FallingPiece {
        int row = 0;
        int col = 0;
        char symbol = 'X';
        qreal targetAngleDeg = 0.0;
    };

    struct DemoImpl;

    void resetDemoBoard();
    void stepDemoMove();
    void beginFallAnimation();
    void updateStartButtonGeometry();
    QRectF boardDrawRect() const;
    void detectWinningLine();

    std::unique_ptr<DemoImpl> m_demo;
    DemoPhase m_phase = DemoPhase::Idle;
    QTimer* m_stepTimer = nullptr;
    QTimer* m_phaseTimer = nullptr;
    QVariantAnimation* m_fallAnim = nullptr;
    qreal m_fallRawProgress = 0.0;
    qreal m_fallEasedProgress = 0.0;

    QVector<FallingPiece> m_fallingPieces;
    QVector<QPoint> m_winningCells;

    QAbstractButton* m_startBtn = nullptr;
};
