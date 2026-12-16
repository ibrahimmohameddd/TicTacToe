#include "SettingsDialog.h"
#include "AssetLoader.h"
#include "ScoreTracker.h"
#include "SoundManager.h"
#include "WoodenWidgets.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QSlider>
#include <QVBoxLayout>

namespace {

QString woodenSliderStyle() {
    return QStringLiteral(
        "QSlider::groove:horizontal {"
        "  border: 2px solid #7C441E;"
        "  height: 12px;"
        "  background: #DFBA8C;"
        "  border-radius: 6px;"
        "}"
        "QSlider::sub-page:horizontal {"
        "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #C87B3A, stop:1 #8B4D24);"
        "  border: 2px solid #6E3818;"
        "  height: 12px;"
        "  border-radius: 6px;"
        "}"
        "QSlider::handle:horizontal {"
        "  background: qradialgradient(cx:0.4, cy:0.35, radius:0.65, fx:0.4, fy:0.35, stop:0 #FFF2D6, stop:0.65 #D99B4E, stop:1 #7C441E);"
        "  border: 2px solid #5A3114;"
        "  width: 22px;"
        "  height: 22px;"
        "  margin: -7px 0;"
        "  border-radius: 13px;"
        "}"
        "QSlider::handle:horizontal:hover {"
        "  border: 2px solid #F6C453;"
        "}"
    );
}

QString scoreLineEditStyle() {
    return QStringLiteral(
        "QLineEdit {"
        "  background-color: #FFF7EA;"
        "  color: #5A3114;"
        "  border: 2px solid #9B5A2C;"
        "  border-radius: 9px;"
        "  padding: 5px 10px;"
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

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent) {
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setModal(true);
    setFixedSize(640, 565);

    // Generous margins so controls sit cleanly inside board.webp's parchment inset
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(66, 56, 66, 50);
    root->setSpacing(10);

    // Header row
    auto* headerRow = new QHBoxLayout();
    headerRow->setContentsMargins(0, 0, 0, 4);

    auto* leftDummy = new QWidget(this);
    leftDummy->setFixedSize(44, 44);
    leftDummy->setAttribute(Qt::WA_TranslucentBackground);

    auto* titleLbl = new QLabel(QStringLiteral("Settings"), this);
    titleLbl->setAlignment(Qt::AlignCenter);
    titleLbl->setFont(UiTheme::uiFont(26, QFont::Black));
    titleLbl->setStyleSheet(QStringLiteral("color: #5A3114; background: transparent;"));

    auto* topCloseBtn = new WoodenIconButton(
        QStringLiteral(":/assets/images/Icons/close.webp"),
        WoodenIconButton::CustomIcon::None,
        this);
    topCloseBtn->setFixedSize(44, 44);
    topCloseBtn->setToolTip(QStringLiteral("Close Settings"));
    connect(topCloseBtn, &QAbstractButton::clicked, this, &QDialog::accept);

    headerRow->addWidget(leftDummy);
    headerRow->addWidget(titleLbl, 1);
    headerRow->addWidget(topCloseBtn);
    root->addLayout(headerRow);

    // Home Music Volume row
    auto* musicRow = new QHBoxLayout();
    musicRow->setSpacing(12);

    auto* musicLabel = new QLabel(QStringLiteral("Home Music"), this);
    musicLabel->setFixedWidth(122);
    musicLabel->setFont(UiTheme::uiFont(16, QFont::Bold));
    musicLabel->setStyleSheet(QStringLiteral("color: #5A3114; background: transparent;"));

    m_musicSlider = new QSlider(Qt::Horizontal, this);
    m_musicSlider->setRange(0, 100);
    m_musicSlider->setStyleSheet(woodenSliderStyle());
    m_musicSlider->setCursor(Qt::PointingHandCursor);

    m_musicValueLabel = new QLabel(this);
    m_musicValueLabel->setFixedWidth(44);
    m_musicValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_musicValueLabel->setFont(UiTheme::uiFont(15, QFont::Bold));
    m_musicValueLabel->setStyleSheet(QStringLiteral("color: #6E3818; background: transparent;"));

    m_musicMuteBtn = new WoodenIconButton(
        QStringLiteral(":/assets/images/Icons/button.webp"),
        WoodenIconButton::CustomIcon::SoundOn,
        this);
    m_musicMuteBtn->setFixedSize(46, 46);
    m_musicMuteBtn->setToolTip(QStringLiteral("Mute / Unmute Home Music"));

    musicRow->addWidget(musicLabel);
    musicRow->addWidget(m_musicSlider, 1);
    musicRow->addWidget(m_musicValueLabel);
    musicRow->addWidget(m_musicMuteBtn);
    root->addLayout(musicRow);

    // SFX Volume row
    auto* sfxRow = new QHBoxLayout();
    sfxRow->setSpacing(12);

    auto* sfxLabel = new QLabel(QStringLiteral("Sound Effects"), this);
    sfxLabel->setFixedWidth(122);
    sfxLabel->setFont(UiTheme::uiFont(16, QFont::Bold));
    sfxLabel->setStyleSheet(QStringLiteral("color: #5A3114; background: transparent;"));

    m_sfxSlider = new QSlider(Qt::Horizontal, this);
    m_sfxSlider->setRange(0, 100);
    m_sfxSlider->setStyleSheet(woodenSliderStyle());
    m_sfxSlider->setCursor(Qt::PointingHandCursor);

    m_sfxValueLabel = new QLabel(this);
    m_sfxValueLabel->setFixedWidth(44);
    m_sfxValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_sfxValueLabel->setFont(UiTheme::uiFont(15, QFont::Bold));
    m_sfxValueLabel->setStyleSheet(QStringLiteral("color: #6E3818; background: transparent;"));

    m_sfxMuteBtn = new WoodenIconButton(
        QStringLiteral(":/assets/images/Icons/button.webp"),
        WoodenIconButton::CustomIcon::SoundOn,
        this);
    m_sfxMuteBtn->setFixedSize(46, 46);
    m_sfxMuteBtn->setToolTip(QStringLiteral("Mute / Unmute Sound Effects"));

    sfxRow->addWidget(sfxLabel);
    sfxRow->addWidget(m_sfxSlider, 1);
    sfxRow->addWidget(m_sfxValueLabel);
    sfxRow->addWidget(m_sfxMuteBtn);
    root->addLayout(sfxRow);

    // Music Track Switcher row
    auto* trackSection = new QVBoxLayout();
    trackSection->setSpacing(8);

    auto* trackTitle = new QLabel(QStringLiteral("Home Music Track"), this);
    trackTitle->setFont(UiTheme::uiFont(16, QFont::Bold));
    trackTitle->setStyleSheet(QStringLiteral("color: #5A3114; background: transparent;"));
    trackSection->addWidget(trackTitle);

    auto* trackRow = new QHBoxLayout();
    trackRow->setSpacing(12);
    for (int i = 0; i < 3; ++i) {
        auto* pill = new WoodenBannerButton(
            QStringLiteral(":/assets/images/Icons/game-title-banner.webp"),
            QStringLiteral("Song %1").arg(i + 1),
            true,
            this);
        pill->setFixedHeight(44);
        pill->setFontScale(1.1);
        connect(pill, &QAbstractButton::clicked, this, [i]() {
            SoundManager::instance().selectMusicTrack(i);
        });
        trackRow->addWidget(pill, 1);
        m_trackButtons.append(pill);
    }
    trackSection->addLayout(trackRow);
    root->addLayout(trackSection);

    // Score Tracking section
    auto* scoreSection = new QVBoxLayout();
    scoreSection->setSpacing(7);

    auto* scoreTitle = new QLabel(QStringLiteral("Score Tracking"), this);
    scoreTitle->setFont(UiTheme::uiFont(16, QFont::Bold));
    scoreTitle->setStyleSheet(QStringLiteral("color: #5A3114; background: transparent;"));
    scoreSection->addWidget(scoreTitle);

    auto* namesRow = new QHBoxLayout();
    namesRow->setSpacing(12);

    auto makeNameInput = [&](const QString& placeholder, QLineEdit*& outEdit) {
        outEdit = new QLineEdit(this);
        outEdit->setPlaceholderText(placeholder);
        outEdit->setMaxLength(22);
        outEdit->setFixedHeight(36);
        outEdit->setFont(UiTheme::uiFont(14, QFont::Bold));
        outEdit->setStyleSheet(scoreLineEditStyle());
        namesRow->addWidget(outEdit, 1);
    };
    makeNameInput(QStringLiteral("Player 1"), m_scoreP1Edit);
    makeNameInput(QStringLiteral("Player 2"), m_scoreP2Edit);
    scoreSection->addLayout(namesRow);

    auto* scoreActionsRow = new QHBoxLayout();
    scoreActionsRow->setSpacing(10);

    m_saveNamesBtn = new WoodenBannerButton(
        QStringLiteral(":/assets/images/Icons/game-title-banner.webp"),
        QStringLiteral("Save Names"),
        true,
        this);
    m_saveNamesBtn->setStretchBanner(true);
    m_saveNamesBtn->setFixedHeight(40);
    m_saveNamesBtn->setFixedFontPx(14);
    connect(m_saveNamesBtn, &QAbstractButton::clicked, this, [this]() {
        ScoreTracker::instance().setNames(m_scoreP1Edit->text(), m_scoreP2Edit->text());
    });

    m_scoreToggleBtn = new WoodenBannerButton(
        QStringLiteral(":/assets/images/Icons/game-title-banner.webp"),
        QStringLiteral("Tracking: ON"),
        true,
        this);
    m_scoreToggleBtn->setStretchBanner(true);
    m_scoreToggleBtn->setFixedHeight(40);
    m_scoreToggleBtn->setFixedFontPx(14);
    connect(m_scoreToggleBtn, &QAbstractButton::clicked, this, []() {
        auto& tracker = ScoreTracker::instance();
        tracker.setActive(!tracker.isActive());
    });

    m_resetScoresBtn = new WoodenBannerButton(
        QStringLiteral(":/assets/images/Icons/game-title-banner.webp"),
        QStringLiteral("Reset Scores"),
        true,
        this);
    m_resetScoresBtn->setStretchBanner(true);
    m_resetScoresBtn->setFixedHeight(40);
    m_resetScoresBtn->setFixedFontPx(14);
    connect(m_resetScoresBtn, &QAbstractButton::clicked, this, []() {
        ScoreTracker::instance().resetScores();
    });

    scoreActionsRow->addWidget(m_saveNamesBtn, 1);
    scoreActionsRow->addWidget(m_scoreToggleBtn, 1);
    scoreActionsRow->addWidget(m_resetScoresBtn, 1);
    scoreSection->addLayout(scoreActionsRow);

    root->addLayout(scoreSection);

    root->addStretch(1);

    // Bottom Close button
    auto* closeBannerBtn = new WoodenBannerButton(
        QStringLiteral(":/assets/images/Icons/footer-banner.webp"),
        QStringLiteral("Close"),
        true,
        this);
    closeBannerBtn->setFixedSize(230, 50);
    connect(closeBannerBtn, &QAbstractButton::clicked, this, &QDialog::accept);
    root->addWidget(closeBannerBtn, 0, Qt::AlignCenter);

    // Connect controls <-> SoundManager
    auto& sm = SoundManager::instance();
    connect(m_musicSlider, &QSlider::valueChanged, &sm, &SoundManager::setMusicVolume);
    connect(m_sfxSlider, &QSlider::valueChanged, &sm, &SoundManager::setSfxVolume);
    connect(m_musicMuteBtn, &QAbstractButton::clicked, this, [&sm]() {
        sm.setMusicMuted(!sm.isMusicMuted());
    });
    connect(m_sfxMuteBtn, &QAbstractButton::clicked, this, [&sm]() {
        sm.setSfxMuted(!sm.isSfxMuted());
    });

    connect(&sm, &SoundManager::musicVolumeChanged, this, [this](int) { syncFromSoundManager(); });
    connect(&sm, &SoundManager::musicMutedChanged, this, [this](bool) { syncFromSoundManager(); });
    connect(&sm, &SoundManager::sfxVolumeChanged, this, [this](int) { syncFromSoundManager(); });
    connect(&sm, &SoundManager::sfxMutedChanged, this, [this](bool) { syncFromSoundManager(); });
    connect(&sm, &SoundManager::musicTrackChanged, this, [this](int) { syncFromSoundManager(); });

    connect(&ScoreTracker::instance(), &ScoreTracker::stateChanged, this, [this]() {
        syncFromScoreTracker();
    });

    syncFromSoundManager();
    syncFromScoreTracker();
}

void SettingsDialog::syncFromScoreTracker() {
    const auto& tracker = ScoreTracker::instance();
    if (m_scoreP1Edit && !m_scoreP1Edit->hasFocus()) {
        m_scoreP1Edit->setText(tracker.player1Name());
    }
    if (m_scoreP2Edit && !m_scoreP2Edit->hasFocus()) {
        m_scoreP2Edit->setText(tracker.player2Name());
    }
    if (m_scoreToggleBtn) {
        if (tracker.isActive()) {
            m_scoreToggleBtn->setBannerText(QStringLiteral("Tracking: ON"));
            m_scoreToggleBtn->setSelected(true);
        } else {
            m_scoreToggleBtn->setBannerText(QStringLiteral("Tracking: OFF"));
            m_scoreToggleBtn->setSelected(false);
        }
    }
}

void SettingsDialog::syncFromSoundManager() {
    auto& sm = SoundManager::instance();

    m_musicSlider->blockSignals(true);
    m_musicSlider->setValue(sm.musicVolume());
    m_musicSlider->blockSignals(false);
    m_musicValueLabel->setText(QStringLiteral("%1%").arg(sm.musicVolume()));
    m_musicMuteBtn->setCustomIcon(sm.isMusicMuted()
                                      ? WoodenIconButton::CustomIcon::SoundMuted
                                      : WoodenIconButton::CustomIcon::SoundOn);
    m_musicMuteBtn->setSelected(sm.isMusicMuted());

    m_sfxSlider->blockSignals(true);
    m_sfxSlider->setValue(sm.sfxVolume());
    m_sfxSlider->blockSignals(false);
    m_sfxValueLabel->setText(QStringLiteral("%1%").arg(sm.sfxVolume()));
    m_sfxMuteBtn->setCustomIcon(sm.isSfxMuted()
                                    ? WoodenIconButton::CustomIcon::SoundMuted
                                    : WoodenIconButton::CustomIcon::SoundOn);
    m_sfxMuteBtn->setSelected(sm.isSfxMuted());

    for (int i = 0; i < m_trackButtons.size(); ++i) {
        m_trackButtons[i]->setSelected(i == sm.currentTrackIndex());
    }
}

void SettingsDialog::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        SoundManager::instance().playSfx(SoundManager::Sfx::UiClick);
        accept();
        return;
    }
    QDialog::keyPressEvent(event);
}

void SettingsDialog::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QPixmap boardPanel = AssetLoader::instance().loadPixmap(
        QStringLiteral(":/assets/images/Icons/board.webp"), true, 1280);
    if (!boardPanel.isNull()) {
        p.drawPixmap(rect(), boardPanel);
    } else {
        p.setPen(QPen(UiTheme::DarkWood, 6.0));
        p.setBrush(UiTheme::Parchment);
        p.drawRoundedRect(rect().adjusted(6, 6, -6, -6), 20, 20);
    }
}
