#pragma once

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

class QTimer;

#ifdef HAVE_QT_MULTIMEDIA
class QAudioOutput;
class QMediaPlayer;
class QSoundEffect;
#elif defined(Q_OS_WIN)
struct IXAudio2;
struct IXAudio2MasteringVoice;
struct IXAudio2SourceVoice;
#endif

class SoundManager : public QObject {
    Q_OBJECT
public:
    enum class Sfx {
        UiClick,
        EnterGame,
        PlaceWood,
        Flip,
        Invalid,
        Victory,
        Lose,
        Draw
    };
    Q_ENUM(Sfx)

    static SoundManager& instance();

    void initialize();
    void shutdown();

    void playSfx(Sfx sfx);
    void playSfxScaled(Sfx sfx, qreal volumeScale);
    void stopSfx(Sfx sfx);
    void stopVictoryAfterDelay(int delayMs = 3000);
    void cancelDelayedVictoryStop();

    void startHomeMusic();
    void pauseHomeMusic();
    void resumeHomeMusic();
    void selectMusicTrack(int trackIndex);

    int musicVolume() const { return m_musicVolume; }
    bool isMusicMuted() const { return m_musicMuted; }
    int sfxVolume() const { return m_sfxVolume; }
    bool isSfxMuted() const { return m_sfxMuted; }
    int currentTrackIndex() const { return m_currentTrackIndex; }

    bool verifyAllSoundsDecodable(QStringList* errors = nullptr);

public slots:
    void setMusicVolume(int percent);
    void setMusicMuted(bool muted);
    void setSfxVolume(int percent);
    void setSfxMuted(bool muted);

signals:
    void musicVolumeChanged(int percent);
    void musicMutedChanged(bool muted);
    void sfxVolumeChanged(int percent);
    void sfxMutedChanged(bool muted);
    void musicTrackChanged(int trackIndex);

private:
    explicit SoundManager(QObject* parent = nullptr);
    ~SoundManager() override;

    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;

    static QString sfxResourcePath(Sfx sfx);
    static QString trackResourcePath(int trackIndex);

    void applyMusicVolume();
    void applySfxVolume();
    void startTrackInternal(int trackIndex);
    void advanceToNextTrack();

    bool m_initialized = false;
    bool m_musicShouldPlay = false;
    int m_musicVolume = 20;
    bool m_musicMuted = false;
    int m_sfxVolume = 30;
    bool m_sfxMuted = false;
    int m_currentTrackIndex = 0;
    QTimer* m_victoryStopTimer = nullptr;
    QTimer* m_musicPollTimer = nullptr;

#ifdef HAVE_QT_MULTIMEDIA
    QMediaPlayer* m_musicPlayer = nullptr;
    QAudioOutput* m_musicOutput = nullptr;
    QHash<int, QSoundEffect*> m_wavEffects;
    QHash<int, QMediaPlayer*> m_mp3Players;
    QHash<int, QAudioOutput*> m_mp3Outputs;
#elif defined(Q_OS_WIN)
    struct PcmClip {
        QByteArray pcmData;
        QByteArray waveFormatBytes; // Stores WAVEFORMATEX
        bool valid = false;
    };
    struct ActiveSfxVoice {
        Sfx sfx;
        IXAudio2SourceVoice* voice = nullptr;
    };

    bool ensureAudioEngine();
    bool decodeAudioToPcm(const QString& resourcePath, PcmClip& outClip);
    void stopMusicVoice();
    void reclaimFinishedSfxVoices();

    bool m_mfStarted = false;
    IXAudio2* m_xaudio2 = nullptr;
    IXAudio2MasteringVoice* m_masterVoice = nullptr;
    IXAudio2SourceVoice* m_musicVoice = nullptr;
    QVector<ActiveSfxVoice> m_activeSfxVoices;
    QHash<int, PcmClip> m_sfxClips;
    QVector<PcmClip> m_musicClips;
#endif
};
