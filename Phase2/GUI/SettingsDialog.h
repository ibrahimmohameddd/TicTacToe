#pragma once

#include <QDialog>
#include <QVector>

class QLabel;
class QLineEdit;
class QSlider;
class WoodenBannerButton;
class WoodenIconButton;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void syncFromSoundManager();
    void syncFromScoreTracker();

    QSlider* m_musicSlider = nullptr;
    QLabel* m_musicValueLabel = nullptr;
    WoodenIconButton* m_musicMuteBtn = nullptr;

    QSlider* m_sfxSlider = nullptr;
    QLabel* m_sfxValueLabel = nullptr;
    WoodenIconButton* m_sfxMuteBtn = nullptr;

    QVector<WoodenBannerButton*> m_trackButtons;

    QLineEdit* m_scoreP1Edit = nullptr;
    QLineEdit* m_scoreP2Edit = nullptr;
    WoodenBannerButton* m_saveNamesBtn = nullptr;
    WoodenBannerButton* m_scoreToggleBtn = nullptr;
    WoodenBannerButton* m_resetScoresBtn = nullptr;
};
