#include "SoundManager.h"
#include "AssetLoader.h"

#include <QRandomGenerator>
#include <QTimer>
#include <QUrl>
#include <algorithm>

#ifdef HAVE_QT_MULTIMEDIA
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QSoundEffect>
#elif defined(Q_OS_WIN)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mmreg.h>
#include <objbase.h>
#include <shlwapi.h>
#include <xaudio2.h>
#include <cstring>
#endif

SoundManager& SoundManager::instance() {
    static SoundManager s_instance;
    return s_instance;
}

SoundManager::SoundManager(QObject* parent)
    : QObject(parent) {
    m_victoryStopTimer = new QTimer(this);
    m_victoryStopTimer->setSingleShot(true);
    connect(m_victoryStopTimer, &QTimer::timeout, this, [this]() {
        stopSfx(Sfx::Victory);
    });

#if !defined(HAVE_QT_MULTIMEDIA) && defined(Q_OS_WIN)
    m_musicPollTimer = new QTimer(this);
    m_musicPollTimer->setInterval(250);
    connect(m_musicPollTimer, &QTimer::timeout, this, [this]() {
        if (!m_musicShouldPlay || !m_musicVoice) {
            return;
        }
        XAUDIO2_VOICE_STATE st{};
        m_musicVoice->GetState(&st);
        if (st.BuffersQueued == 0) {
            advanceToNextTrack();
        }
    });
#endif
}

SoundManager::~SoundManager() {
    shutdown();
}

QString SoundManager::sfxResourcePath(Sfx sfx) {
    switch (sfx) {
    case Sfx::UiClick:
        return QStringLiteral(":/assets/sounds/ui-click.mp3");
    case Sfx::EnterGame:
        return QStringLiteral(":/assets/sounds/Enter-game.mp3");
    case Sfx::PlaceWood:
        return QStringLiteral(":/assets/sounds/place-wood.mp3");
    case Sfx::Flip:
        return QStringLiteral(":/assets/sounds/flip.wav");
    case Sfx::Invalid:
        return QStringLiteral(":/assets/sounds/invalid.wav");
    case Sfx::Victory:
        return QStringLiteral(":/assets/sounds/victory.mp3");
    case Sfx::Lose:
        return QStringLiteral(":/assets/sounds/lose.wav");
    case Sfx::Draw:
        return QStringLiteral(":/assets/sounds/draw.mp3");
    }
    return {};
}

QString SoundManager::trackResourcePath(int trackIndex) {
    switch (trackIndex) {
    case 0:
        return QStringLiteral(":/assets/sounds/Home-music/song1.wav");
    case 1:
        return QStringLiteral(":/assets/sounds/Home-music/song2.wav");
    case 2:
        return QStringLiteral(":/assets/sounds/Home-music/song3.wav");
    default:
        return QStringLiteral(":/assets/sounds/Home-music/song1.wav");
    }
}

void SoundManager::initialize() {
    if (m_initialized) {
        return;
    }
    m_initialized = true;
    m_currentTrackIndex = QRandomGenerator::global()->bounded(3);

#ifdef HAVE_QT_MULTIMEDIA
    m_musicOutput = new QAudioOutput(this);
    m_musicPlayer = new QMediaPlayer(this);
    m_musicPlayer->setAudioOutput(m_musicOutput);
    m_musicPlayer->setLoops(1);
    connect(m_musicPlayer, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus st) {
        if (st == QMediaPlayer::EndOfMedia && m_musicShouldPlay) {
            advanceToNextTrack();
        }
    });

    const QVector<Sfx> wavSfx = {Sfx::Flip, Sfx::Invalid, Sfx::Lose};
    for (Sfx sfx : wavSfx) {
        auto* effect = new QSoundEffect(this);
        effect->setSource(QUrl(QStringLiteral("qrc") + sfxResourcePath(sfx)));
        m_wavEffects.insert(static_cast<int>(sfx), effect);
    }

    const QVector<Sfx> mp3Sfx = {
        Sfx::UiClick, Sfx::EnterGame, Sfx::PlaceWood, Sfx::Victory, Sfx::Draw
    };
    for (Sfx sfx : mp3Sfx) {
        auto* out = new QAudioOutput(this);
        auto* player = new QMediaPlayer(this);
        player->setAudioOutput(out);
        player->setSource(QUrl(QStringLiteral("qrc") + sfxResourcePath(sfx)));
        m_mp3Outputs.insert(static_cast<int>(sfx), out);
        m_mp3Players.insert(static_cast<int>(sfx), player);
    }
#elif defined(Q_OS_WIN)
    if (ensureAudioEngine()) {
        const QVector<Sfx> allSfx = {
            Sfx::UiClick, Sfx::EnterGame, Sfx::PlaceWood,
            Sfx::Flip, Sfx::Invalid, Sfx::Victory, Sfx::Lose, Sfx::Draw
        };
        for (Sfx sfx : allSfx) {
            PcmClip clip;
            if (decodeAudioToPcm(sfxResourcePath(sfx), clip)) {
                m_sfxClips.insert(static_cast<int>(sfx), std::move(clip));
            }
        }
        m_musicClips.resize(3);
        decodeAudioToPcm(trackResourcePath(0), m_musicClips[0]);
        decodeAudioToPcm(trackResourcePath(1), m_musicClips[1]);
        decodeAudioToPcm(trackResourcePath(2), m_musicClips[2]);
    }
#endif

    applyMusicVolume();
    applySfxVolume();
}

void SoundManager::shutdown() {
    cancelDelayedVictoryStop();
    m_musicShouldPlay = false;
    if (m_musicPollTimer) {
        m_musicPollTimer->stop();
    }
#ifdef HAVE_QT_MULTIMEDIA
    if (m_musicPlayer) {
        m_musicPlayer->stop();
    }
#elif defined(Q_OS_WIN)
    stopMusicVoice();
    for (const ActiveSfxVoice& entry : m_activeSfxVoices) {
        if (entry.voice) {
            entry.voice->Stop(0);
            entry.voice->FlushSourceBuffers();
            entry.voice->DestroyVoice();
        }
    }
    m_activeSfxVoices.clear();

    if (m_masterVoice) {
        m_masterVoice->DestroyVoice();
        m_masterVoice = nullptr;
    }
    if (m_xaudio2) {
        m_xaudio2->Release();
        m_xaudio2 = nullptr;
    }
    if (m_mfStarted) {
        MFShutdown();
        m_mfStarted = false;
    }
#endif
    m_initialized = false;
}

void SoundManager::playSfx(Sfx sfx) {
    if (!m_initialized) {
        return;
    }
    if (sfx == Sfx::Victory) {
        cancelDelayedVictoryStop();
        if (m_musicMuted || m_musicVolume <= 0) {
            return;
        }
    } else if (m_sfxMuted || m_sfxVolume <= 0) {
        return;
    }

    const float targetVol = (sfx == Sfx::Victory)
                                ? (static_cast<float>(m_musicVolume) / 100.0f)
                                : (static_cast<float>(m_sfxVolume) / 100.0f);

#ifdef HAVE_QT_MULTIMEDIA
    const int key = static_cast<int>(sfx);
    if (m_wavEffects.contains(key)) {
        m_wavEffects[key]->setVolume(targetVol);
        m_wavEffects[key]->play();
    } else if (m_mp3Players.contains(key)) {
        if (m_mp3Outputs.contains(key) && m_mp3Outputs[key]) {
            m_mp3Outputs[key]->setVolume(targetVol);
        }
        auto* player = m_mp3Players[key];
        player->setPosition(0);
        player->play();
    }
#elif defined(Q_OS_WIN)
    if (!m_xaudio2) {
        return;
    }
    reclaimFinishedSfxVoices();

    const int key = static_cast<int>(sfx);
    auto it = m_sfxClips.constFind(key);
    if (it == m_sfxClips.constEnd() || !it->valid || it->pcmData.isEmpty()) {
        return;
    }

    const PcmClip& clip = it.value();
    const WAVEFORMATEX* wf = reinterpret_cast<const WAVEFORMATEX*>(clip.waveFormatBytes.constData());
    IXAudio2SourceVoice* voice = nullptr;
    if (FAILED(m_xaudio2->CreateSourceVoice(&voice, wf)) || !voice) {
        return;
    }

    XAUDIO2_BUFFER buf{};
    buf.Flags = XAUDIO2_END_OF_STREAM;
    buf.AudioBytes = static_cast<UINT32>(clip.pcmData.size());
    buf.pAudioData = reinterpret_cast<const BYTE*>(clip.pcmData.constData());

    voice->SetVolume(targetVol);
    if (SUCCEEDED(voice->SubmitSourceBuffer(&buf)) && SUCCEEDED(voice->Start(0))) {
        m_activeSfxVoices.append(ActiveSfxVoice{sfx, voice});
    } else {
        voice->DestroyVoice();
    }
#endif
}

void SoundManager::playSfxScaled(Sfx sfx, qreal volumeScale) {
    if (!m_initialized || m_sfxMuted || m_sfxVolume <= 0) {
        return;
    }
    // Normalized against the 30% default SFX level so volumeScale=0.20 plays at 20% on default,
    // and scales proportionally if the user adjusts or mutes SFX.
    const float vol = std::clamp(
        static_cast<float>(volumeScale * (static_cast<qreal>(m_sfxVolume) / 30.0)),
        0.0f,
        1.0f);

#ifdef HAVE_QT_MULTIMEDIA
    const int key = static_cast<int>(sfx);
    if (m_wavEffects.contains(key)) {
        m_wavEffects[key]->setVolume(vol);
        m_wavEffects[key]->play();
    } else if (m_mp3Players.contains(key)) {
        if (m_mp3Outputs.contains(key) && m_mp3Outputs[key]) {
            m_mp3Outputs[key]->setVolume(vol);
        }
        auto* player = m_mp3Players[key];
        player->setPosition(0);
        player->play();
    }
#elif defined(Q_OS_WIN)
    if (!m_xaudio2) {
        return;
    }
    reclaimFinishedSfxVoices();

    const int key = static_cast<int>(sfx);
    auto it = m_sfxClips.constFind(key);
    if (it == m_sfxClips.constEnd() || !it->valid || it->pcmData.isEmpty()) {
        return;
    }

    const PcmClip& clip = it.value();
    const WAVEFORMATEX* wf = reinterpret_cast<const WAVEFORMATEX*>(clip.waveFormatBytes.constData());
    IXAudio2SourceVoice* voice = nullptr;
    if (FAILED(m_xaudio2->CreateSourceVoice(&voice, wf)) || !voice) {
        return;
    }

    XAUDIO2_BUFFER buf{};
    buf.Flags = XAUDIO2_END_OF_STREAM;
    buf.AudioBytes = static_cast<UINT32>(clip.pcmData.size());
    buf.pAudioData = reinterpret_cast<const BYTE*>(clip.pcmData.constData());

    voice->SetVolume(vol);
    if (SUCCEEDED(voice->SubmitSourceBuffer(&buf)) && SUCCEEDED(voice->Start(0))) {
        m_activeSfxVoices.append(ActiveSfxVoice{sfx, voice});
    } else {
        voice->DestroyVoice();
    }
#endif
}

void SoundManager::stopSfx(Sfx sfx) {
    if (sfx == Sfx::Victory) {
        cancelDelayedVictoryStop();
    }
#ifdef HAVE_QT_MULTIMEDIA
    const int key = static_cast<int>(sfx);
    if (m_wavEffects.contains(key) && m_wavEffects[key]) {
        m_wavEffects[key]->stop();
    } else if (m_mp3Players.contains(key) && m_mp3Players[key]) {
        m_mp3Players[key]->stop();
    }
#elif defined(Q_OS_WIN)
    for (int i = m_activeSfxVoices.size() - 1; i >= 0; --i) {
        if (m_activeSfxVoices[i].sfx == sfx) {
            IXAudio2SourceVoice* v = m_activeSfxVoices[i].voice;
            if (v) {
                v->Stop(0);
                v->FlushSourceBuffers();
                v->DestroyVoice();
            }
            m_activeSfxVoices.removeAt(i);
        }
    }
#else
    Q_UNUSED(sfx);
#endif
}

void SoundManager::stopVictoryAfterDelay(int delayMs) {
    if (m_victoryStopTimer) {
        m_victoryStopTimer->start(std::max(0, delayMs));
    }
}

void SoundManager::cancelDelayedVictoryStop() {
    if (m_victoryStopTimer && m_victoryStopTimer->isActive()) {
        m_victoryStopTimer->stop();
    }
}

void SoundManager::startHomeMusic() {
    m_musicShouldPlay = true;
    startTrackInternal(m_currentTrackIndex);
}

void SoundManager::pauseHomeMusic() {
    m_musicShouldPlay = false;
    if (m_musicPollTimer) {
        m_musicPollTimer->stop();
    }
#ifdef HAVE_QT_MULTIMEDIA
    if (m_musicPlayer) {
        m_musicPlayer->pause();
    }
#elif defined(Q_OS_WIN)
    if (m_musicVoice) {
        m_musicVoice->Stop(0);
    }
#endif
}

void SoundManager::resumeHomeMusic() {
    m_musicShouldPlay = true;
#ifdef HAVE_QT_MULTIMEDIA
    if (m_musicPlayer) {
        if (m_musicPlayer->source().isEmpty()) {
            startTrackInternal(m_currentTrackIndex);
        } else {
            m_musicPlayer->play();
        }
    }
#elif defined(Q_OS_WIN)
    if (m_musicVoice) {
        m_musicVoice->Start(0);
        if (m_musicPollTimer) {
            m_musicPollTimer->start();
        }
    } else {
        startTrackInternal(m_currentTrackIndex);
    }
#endif
}

void SoundManager::selectMusicTrack(int trackIndex) {
    const int clamped = std::clamp(trackIndex, 0, 2);
    const bool changed = (m_currentTrackIndex != clamped);
    m_currentTrackIndex = clamped;
    if (changed) {
        emit musicTrackChanged(m_currentTrackIndex);
    }
    if (m_initialized) {
        m_musicShouldPlay = true;
        startTrackInternal(m_currentTrackIndex);
    }
}

void SoundManager::advanceToNextTrack() {
    m_currentTrackIndex = (m_currentTrackIndex + 1) % 3;
    emit musicTrackChanged(m_currentTrackIndex);
    if (m_initialized) {
        startTrackInternal(m_currentTrackIndex);
    }
}

void SoundManager::startTrackInternal(int trackIndex) {
#ifdef HAVE_QT_MULTIMEDIA
    if (!m_musicPlayer) {
        return;
    }
    m_musicPlayer->stop();
    m_musicPlayer->setSource(QUrl(QStringLiteral("qrc") + trackResourcePath(trackIndex)));
    applyMusicVolume();
    if (m_musicShouldPlay) {
        m_musicPlayer->play();
    }
#elif defined(Q_OS_WIN)
    if (!m_xaudio2 || trackIndex < 0 || trackIndex >= m_musicClips.size()) {
        return;
    }
    stopMusicVoice();

    const PcmClip& clip = m_musicClips[trackIndex];
    if (!clip.valid || clip.pcmData.isEmpty()) {
        return;
    }

    const WAVEFORMATEX* wf = reinterpret_cast<const WAVEFORMATEX*>(clip.waveFormatBytes.constData());
    if (FAILED(m_xaudio2->CreateSourceVoice(&m_musicVoice, wf)) || !m_musicVoice) {
        m_musicVoice = nullptr;
        return;
    }

    XAUDIO2_BUFFER buf{};
    buf.Flags = XAUDIO2_END_OF_STREAM;
    buf.AudioBytes = static_cast<UINT32>(clip.pcmData.size());
    buf.pAudioData = reinterpret_cast<const BYTE*>(clip.pcmData.constData());
    buf.LoopCount = 0;

    applyMusicVolume();
    if (SUCCEEDED(m_musicVoice->SubmitSourceBuffer(&buf))) {
        if (m_musicShouldPlay) {
            m_musicVoice->Start(0);
            if (m_musicPollTimer) {
                m_musicPollTimer->start();
            }
        }
    } else {
        stopMusicVoice();
    }
#else
    Q_UNUSED(trackIndex);
#endif
}

void SoundManager::setMusicVolume(int percent) {
    const int clamped = std::clamp(percent, 0, 100);
    if (m_musicVolume == clamped) {
        return;
    }
    m_musicVolume = clamped;
    applyMusicVolume();
    emit musicVolumeChanged(m_musicVolume);
}

void SoundManager::setMusicMuted(bool muted) {
    if (m_musicMuted == muted) {
        return;
    }
    m_musicMuted = muted;
    applyMusicVolume();
    emit musicMutedChanged(m_musicMuted);
}

void SoundManager::setSfxVolume(int percent) {
    const int clamped = std::clamp(percent, 0, 100);
    if (m_sfxVolume == clamped) {
        return;
    }
    m_sfxVolume = clamped;
    applySfxVolume();
    emit sfxVolumeChanged(m_sfxVolume);
}

void SoundManager::setSfxMuted(bool muted) {
    if (m_sfxMuted == muted) {
        return;
    }
    m_sfxMuted = muted;
    applySfxVolume();
    emit sfxMutedChanged(m_sfxMuted);
}

void SoundManager::applyMusicVolume() {
    const float vol = m_musicMuted ? 0.0f : (static_cast<float>(m_musicVolume) / 100.0f);
#ifdef HAVE_QT_MULTIMEDIA
    if (m_musicOutput) {
        m_musicOutput->setVolume(vol);
    }
    const int vicKey = static_cast<int>(Sfx::Victory);
    if (m_mp3Outputs.contains(vicKey) && m_mp3Outputs[vicKey]) {
        m_mp3Outputs[vicKey]->setVolume(vol);
    }
#elif defined(Q_OS_WIN)
    if (m_musicVoice) {
        m_musicVoice->SetVolume(vol);
    }
    for (const ActiveSfxVoice& entry : m_activeSfxVoices) {
        if (entry.sfx == Sfx::Victory && entry.voice) {
            entry.voice->SetVolume(vol);
        }
    }
#else
    Q_UNUSED(vol);
#endif
}

void SoundManager::applySfxVolume() {
    const float vol = m_sfxMuted ? 0.0f : (static_cast<float>(m_sfxVolume) / 100.0f);
#ifdef HAVE_QT_MULTIMEDIA
    for (auto* effect : m_wavEffects) {
        if (effect) {
            effect->setVolume(vol);
        }
    }
    const int vicKey = static_cast<int>(Sfx::Victory);
    for (auto it = m_mp3Outputs.constBegin(); it != m_mp3Outputs.constEnd(); ++it) {
        if (it.key() != vicKey && it.value()) {
            it.value()->setVolume(vol);
        }
    }
#elif defined(Q_OS_WIN)
    for (const ActiveSfxVoice& entry : m_activeSfxVoices) {
        if (entry.sfx != Sfx::Victory && entry.voice) {
            entry.voice->SetVolume(vol);
        }
    }
#else
    Q_UNUSED(vol);
#endif
}

bool SoundManager::verifyAllSoundsDecodable(QStringList* errors) {
    const QStringList allPaths = {
        sfxResourcePath(Sfx::UiClick),
        sfxResourcePath(Sfx::EnterGame),
        sfxResourcePath(Sfx::PlaceWood),
        sfxResourcePath(Sfx::Flip),
        sfxResourcePath(Sfx::Invalid),
        sfxResourcePath(Sfx::Victory),
        sfxResourcePath(Sfx::Lose),
        sfxResourcePath(Sfx::Draw),
        trackResourcePath(0),
        trackResourcePath(1),
        trackResourcePath(2)
    };

#ifdef HAVE_QT_MULTIMEDIA
    bool ok = true;
    for (const QString& path : allPaths) {
        if (AssetLoader::instance().readAssetBytes(path).isEmpty()) {
            ok = false;
            if (errors) {
                errors->append(QStringLiteral("Missing sound resource: %1").arg(path));
            }
        }
    }
    return ok;
#elif defined(Q_OS_WIN)
    bool ok = true;
    for (const QString& path : allPaths) {
        PcmClip clip;
        if (!decodeAudioToPcm(path, clip) || !clip.valid || clip.pcmData.isEmpty()) {
            ok = false;
            if (errors) {
                errors->append(QStringLiteral("Failed to decode sound: %1").arg(path));
            }
        }
    }
    return ok;
#else
    Q_UNUSED(allPaths);
    Q_UNUSED(errors);
    return true;
#endif
}

#if !defined(HAVE_QT_MULTIMEDIA) && defined(Q_OS_WIN)
bool SoundManager::ensureAudioEngine() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    if (!m_mfStarted) {
        if (FAILED(MFStartup(MF_VERSION))) {
            return false;
        }
        m_mfStarted = true;
    }

    if (!m_xaudio2) {
        if (FAILED(XAudio2Create(&m_xaudio2, 0, XAUDIO2_DEFAULT_PROCESSOR)) || !m_xaudio2) {
            return false;
        }
    }

    if (!m_masterVoice) {
        if (FAILED(m_xaudio2->CreateMasteringVoice(&m_masterVoice)) || !m_masterVoice) {
            m_xaudio2->Release();
            m_xaudio2 = nullptr;
            return false;
        }
    }
    return true;
}

bool SoundManager::decodeAudioToPcm(const QString& resourcePath, PcmClip& outClip) {
    outClip = {};

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (!m_mfStarted) {
        if (FAILED(MFStartup(MF_VERSION))) {
            return false;
        }
        m_mfStarted = true;
    }

    const QByteArray bytes = AssetLoader::instance().readAssetBytes(resourcePath);
    if (bytes.isEmpty()) {
        return false;
    }

    IStream* memStream = SHCreateMemStream(
        reinterpret_cast<const BYTE*>(bytes.constData()),
        static_cast<UINT>(bytes.size()));
    if (!memStream) {
        return false;
    }

    using PFN_MFCreateMFByteStreamOnStream = HRESULT(WINAPI*)(IStream*, IMFByteStream**);
    static auto pMFCreateMFByteStreamOnStream = []() -> PFN_MFCreateMFByteStreamOnStream {
        HMODULE mod = GetModuleHandleW(L"mfplat.dll");
        if (!mod) {
            mod = LoadLibraryW(L"mfplat.dll");
        }
        return mod ? reinterpret_cast<PFN_MFCreateMFByteStreamOnStream>(
                         reinterpret_cast<void*>(
                             GetProcAddress(mod, "MFCreateMFByteStreamOnStream")))
                   : nullptr;
    }();

    IMFByteStream* mfByteStream = nullptr;
    HRESULT hr = pMFCreateMFByteStreamOnStream
                     ? pMFCreateMFByteStreamOnStream(memStream, &mfByteStream)
                     : E_NOTIMPL;
    if (SUCCEEDED(hr) && mfByteStream) {
        IMFAttributes* bsAttrs = nullptr;
        if (SUCCEEDED(mfByteStream->QueryInterface(IID_PPV_ARGS(&bsAttrs))) && bsAttrs) {
            const std::wstring originName = resourcePath.toStdWString();
            bsAttrs->SetString(MF_BYTESTREAM_ORIGIN_NAME, originName.c_str());
            bsAttrs->Release();
        }

        IMFAttributes* attrs = nullptr;
        MFCreateAttributes(&attrs, 1);

        IMFSourceReader* reader = nullptr;
        hr = MFCreateSourceReaderFromByteStream(mfByteStream, attrs, &reader);
        if (attrs) {
            attrs->Release();
        }

        if (SUCCEEDED(hr) && reader) {
            IMFMediaType* partialType = nullptr;
            hr = MFCreateMediaType(&partialType);
            if (SUCCEEDED(hr) && partialType) {
                partialType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                partialType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
                partialType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                hr = reader->SetCurrentMediaType(
                    static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
                    nullptr,
                    partialType);
                partialType->Release();
            }

            if (SUCCEEDED(hr)) {
                IMFMediaType* actualType = nullptr;
                hr = reader->GetCurrentMediaType(
                    static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
                    &actualType);
                if (SUCCEEDED(hr) && actualType) {
                    WAVEFORMATEX* wf = nullptr;
                    UINT32 wfSize = 0;
                    hr = MFCreateWaveFormatExFromMFMediaType(actualType, &wf, &wfSize);
                    if (SUCCEEDED(hr) && wf && wfSize >= sizeof(WAVEFORMATEX)) {
                        outClip.waveFormatBytes = QByteArray(
                            reinterpret_cast<const char*>(wf),
                            static_cast<int>(wfSize));
                        CoTaskMemFree(wf);

                        while (true) {
                            DWORD flags = 0;
                            IMFSample* sample = nullptr;
                            hr = reader->ReadSample(
                                static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
                                0,
                                nullptr,
                                &flags,
                                nullptr,
                                &sample);
                            if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
                                if (sample) {
                                    sample->Release();
                                }
                                break;
                            }
                            if (sample) {
                                IMFMediaBuffer* buffer = nullptr;
                                if (SUCCEEDED(sample->ConvertToContiguousBuffer(&buffer)) && buffer) {
                                    BYTE* data = nullptr;
                                    DWORD len = 0;
                                    if (SUCCEEDED(buffer->Lock(&data, nullptr, &len)) && data && len > 0) {
                                        outClip.pcmData.append(
                                            reinterpret_cast<const char*>(data),
                                            static_cast<int>(len));
                                        buffer->Unlock();
                                    }
                                    buffer->Release();
                                }
                                sample->Release();
                            }
                        }

                        outClip.valid = !outClip.pcmData.isEmpty();
                    }
                    actualType->Release();
                }
            }
            reader->Release();
        }
        mfByteStream->Release();
    }
    memStream->Release();
    return outClip.valid;
}

void SoundManager::stopMusicVoice() {
    if (m_musicVoice) {
        m_musicVoice->Stop(0);
        m_musicVoice->FlushSourceBuffers();
        m_musicVoice->DestroyVoice();
        m_musicVoice = nullptr;
    }
}

void SoundManager::reclaimFinishedSfxVoices() {
    for (int i = m_activeSfxVoices.size() - 1; i >= 0; --i) {
        IXAudio2SourceVoice* v = m_activeSfxVoices[i].voice;
        if (!v) {
            m_activeSfxVoices.removeAt(i);
            continue;
        }
        XAUDIO2_VOICE_STATE st{};
        v->GetState(&st);
        if (st.BuffersQueued == 0) {
            v->Stop(0);
            v->DestroyVoice();
            m_activeSfxVoices.removeAt(i);
        }
    }
}
#endif
