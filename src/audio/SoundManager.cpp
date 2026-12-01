#include "SoundManager.h"
#include <QSoundEffect>
#include <QUrl>
#include <QStandardPaths>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>
#include <QMediaPlayer>
#include <QAudioOutput>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioSink>
#include <QAudioFormat>
#include <QMediaDevices>
#include <QAudioDevice>
#endif
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Audio {

#pragma pack(push, 1)
struct WavHeader {
    char riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t fileSize = 0;
    char wave[4] = {'W', 'A', 'V', 'E'};
    char fmt[4] = {'f', 'm', 't', ' '};
    uint32_t fmtSize = 16;
    uint16_t audioFormat = 1; // PCM
    uint16_t numChannels = 1; // Mono
    uint32_t sampleRate = 22050;
    uint32_t byteRate = 22050 * 2;
    uint16_t blockAlign = 2;
    uint16_t bitsPerSample = 16;
    char data[4] = {'d', 'a', 't', 'a'};
    uint32_t dataSize = 0;
};
#pragma pack(pop)

static void writeWavFile(const QString& filePath, const std::vector<int16_t>& samples, uint32_t sampleRate = 22050) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) return;

    WavHeader header;
    header.sampleRate = sampleRate;
    header.byteRate = sampleRate * 2;
    header.dataSize = static_cast<uint32_t>(samples.size() * sizeof(int16_t));
    header.fileSize = sizeof(WavHeader) - 8 + header.dataSize;

    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    file.write(reinterpret_cast<const char*>(samples.data()), header.dataSize);
    file.close();
}

static bool readWavFile(const QString& filePath, std::vector<int16_t>& outSamples, uint32_t& outSampleRate) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) return false;

    QByteArray data = file.readAll();
    file.close();

    if (data.size() < 44) return false;

    const char* ptr = data.constData();
    if (std::memcmp(ptr, "RIFF", 4) != 0 || std::memcmp(ptr + 8, "WAVE", 4) != 0) {
        return false;
    }

    int offset = 12;
    uint16_t channels = 1;
    uint16_t bitsPerSample = 16;
    outSampleRate = 22050;
    const char* audioDataPtr = nullptr;
    uint32_t audioDataSize = 0;

    while (offset + 8 <= data.size()) {
        char chunkId[5] = {0};
        std::memcpy(chunkId, ptr + offset, 4);
        uint32_t chunkSize = *reinterpret_cast<const uint32_t*>(ptr + offset + 4);
        if (std::memcmp(chunkId, "fmt ", 4) == 0 && offset + 8 + 16 <= data.size()) {
            channels = *reinterpret_cast<const uint16_t*>(ptr + offset + 10);
            outSampleRate = *reinterpret_cast<const uint32_t*>(ptr + offset + 12);
            bitsPerSample = *reinterpret_cast<const uint16_t*>(ptr + offset + 22);
        } else if (std::memcmp(chunkId, "data", 4) == 0) {
            audioDataPtr = ptr + offset + 8;
            audioDataSize = std::min(chunkSize, static_cast<uint32_t>(data.size() - (offset + 8)));
            break;
        }
        offset += 8 + chunkSize;
    }

    if (!audioDataPtr || audioDataSize == 0 || bitsPerSample != 16) return false;

    int numSamples = audioDataSize / sizeof(int16_t);
    const int16_t* srcSamples = reinterpret_cast<const int16_t*>(audioDataPtr);
    if (channels == 1) {
        outSamples.assign(srcSamples, srcSamples + numSamples);
    } else if (channels == 2) {
        outSamples.resize(numSamples / 2);
        for (size_t i = 0; i < outSamples.size(); ++i) {
            int32_t mixed = (static_cast<int32_t>(srcSamples[i * 2]) + static_cast<int32_t>(srcSamples[i * 2 + 1])) / 2;
            outSamples[i] = static_cast<int16_t>(mixed);
        }
    }
    return !outSamples.empty();
}

class MixerIODevice : public QIODevice {
public:
    explicit MixerIODevice(Audio::SoundManager* owner)
        : QIODevice(nullptr)
        , m_owner(owner)
    {}

    bool isSequential() const override { return true; }

    qint64 bytesAvailable() const override {
        return 22050 * 2 + QIODevice::bytesAvailable();
    }

protected:
    qint64 readData(char* data, qint64 maxlen) override {
        if (!m_owner || maxlen < 2) return 0;
        int samples = static_cast<int>(maxlen / 2);
        m_owner->renderMixedAudio(reinterpret_cast<int16_t*>(data), samples, 22050);
        return static_cast<qint64>(samples * 2);
    }
    qint64 writeData(const char*, qint64) override { return 0; }

private:
    Audio::SoundManager* m_owner;
};

static QStringList audioSearchRoots() {
    QStringList candidates;
    auto add = [&](const QString& p) {
        if (!p.isEmpty() && !candidates.contains(p)) candidates.push_back(p);
    };
    add(QDir::currentPath() + "/assets/audio");
    add(QCoreApplication::applicationDirPath() + "/assets/audio");
    add(QCoreApplication::applicationDirPath() + "/../assets/audio");
    add(QCoreApplication::applicationDirPath() + "/../../assets/audio");
    add(QCoreApplication::applicationDirPath() + "/../../../assets/audio");
    const char* src = __FILE__;
    if (src) {
        QDir srcDir = QFileInfo(QString::fromUtf8(src)).absoluteDir();
        add(srcDir.absoluteFilePath("../../assets/audio"));
        add(srcDir.absoluteFilePath("../../../assets/audio"));
    }
    return candidates;
}

static QString resolveAsset(const QString& relPath) {
    if (QFile::exists(relPath)) {
        return QFileInfo(relPath).canonicalFilePath();
    }

    QString fileName = relPath;
    int lastSlash = relPath.lastIndexOf('/');
    if (lastSlash >= 0) {
        fileName = relPath.mid(lastSlash + 1);
    }

    for (const auto& root : audioSearchRoots()) {
        if (!QDir(root).exists()) continue;

        QString exactPath = root + "/" + relPath;
        if (QFile::exists(exactPath)) {
            return QFileInfo(exactPath).canonicalFilePath();
        }

        if (relPath.startsWith("sfx/") || relPath.startsWith("vehicle/") || relPath.startsWith("impacts/") ||
            relPath.startsWith("engine/") || relPath.startsWith("environment/")) {
            QString sfxPath = root + "/sfx/" + fileName;
            if (QFile::exists(sfxPath)) return QFileInfo(sfxPath).canonicalFilePath();
        }
        if (relPath.startsWith("music/")) {
            QString musPath = root + "/music/" + fileName;
            if (QFile::exists(musPath)) return QFileInfo(musPath).canonicalFilePath();
        }

        QStringList subdirs = {"sfx", "music", "vehicle", "impacts", "engine", "environment", ""};
        for (const auto& sub : subdirs) {
            QString cand = sub.isEmpty() ? (root + "/" + fileName) : (root + "/" + sub + "/" + fileName);
            if (QFile::exists(cand)) {
                return QFileInfo(cand).canonicalFilePath();
            }
        }
    }
    return QString();
}

SoundManager::SoundManager(QObject* parent)
    : QObject(parent)
    , m_audioAvailable(true)
    , m_playbackRunning(false)
    , m_masterVolume(1.0f)
    , m_musicVolume(0.75f)
    , m_sfxVolume(0.85f)
    , m_engineRpm(1000.0f)
    , m_engineThrottle(0.0f)
    , m_enginePitch(1.0f)
    , m_engineVolume(0.0f)
    , m_currentVehicleType(Physics::VehicleType::OFFROADER)
    , m_tyreRollVolume(0.0f)
    , m_tyreSkidVolume(0.0f)
    , m_currentBiome("countryside")
    , m_isSkidding(false)
    , m_windVolume(0.0f)
    , m_wasAirborne(false)
    , m_airborneTime(0.0f)
    , m_isAirborne(false)
    , m_lastImpactIntensity(0.0f)
    , m_cooldownImpact(0.0f)
    , m_cooldownLanding(0.0f)
    , m_cooldownJump(0.0f)
    , m_cooldownCrash(0.0f)
    , m_targetMusicTrack(MusicTrack::NONE)
    , m_activeMusicTrack(MusicTrack::NONE)
    , m_musicCurrentVol(0.0f)
    , m_menuMusicVol(0.0f)
    , m_raceMusicVol(0.0f)
    , m_coinStreak(0)
    , m_coinStreakTimer(0.0f)
    , m_sndClick(std::make_unique<QSoundEffect>(this))
    , m_sndCoin(std::make_unique<QSoundEffect>(this))
    , m_sndFuel(std::make_unique<QSoundEffect>(this))
    , m_sndStunt(std::make_unique<QSoundEffect>(this))
    , m_sndCrash(std::make_unique<QSoundEffect>(this))
    , m_sndImpactSoft(std::make_unique<QSoundEffect>(this))
    , m_sndImpactHard(std::make_unique<QSoundEffect>(this))
    , m_sndLandingSoft(std::make_unique<QSoundEffect>(this))
    , m_sndLandingHard(std::make_unique<QSoundEffect>(this))
    , m_sndJump(std::make_unique<QSoundEffect>(this))
    , m_sndMenuMusic(std::make_unique<QSoundEffect>(this))
    , m_sndRaceMusic(std::make_unique<QSoundEffect>(this))
    , m_sndTyreRoll(std::make_unique<QSoundEffect>(this))
    , m_sndTyreSkidAsphalt(std::make_unique<QSoundEffect>(this))
    , m_sndTyreSkidDirt(std::make_unique<QSoundEffect>(this))
    , m_sndTyreSkidSand(std::make_unique<QSoundEffect>(this))
    , m_sndWind(std::make_unique<QSoundEffect>(this))
    , m_synthEnginePhase(0.0f)
    , m_synthWindPhase(0.0f)
    , m_synthSkidPhase(0.0f)
    , m_synthMenuMusicPos(0)
    , m_synthRaceMusicPos(0)
    , m_menuMusicPlayer(std::make_unique<QMediaPlayer>(this))
    , m_raceMusicPlayer(std::make_unique<QMediaPlayer>(this))
    , m_menuAudioOut(std::make_unique<QAudioOutput>(this))
    , m_raceAudioOut(std::make_unique<QAudioOutput>(this))
{
    m_assetBase = resolveAssetBase();
    for (int i = 0; i < ENGINE_TIER_COUNT; ++i) {
        m_sndEngine[i] = std::make_unique<QSoundEffect>(this);
        m_engineTierVolumes[i] = 0.0f;
    }

    initProceduralSounds();
    startPlaybackEngine();
}

QString SoundManager::resolveAssetBase() const {
    for (const auto& root : audioSearchRoots()) {
        if (QDir(root).exists()) {
            return QDir(root).canonicalPath();
        }
    }
    return QString();
}

bool SoundManager::loadValidatedWav(const QString& path, std::vector<int16_t>& outSamples, uint32_t& outRate) {
    return readWavFile(path, outSamples, outRate);
}

void SoundManager::attachEffect(QSoundEffect* effect, const QString& path, bool loop) {
    if (!effect) return;
    if (!path.isEmpty() && QFile::exists(path)) {
        effect->setSource(QUrl::fromLocalFile(path));
        effect->setLoopCount(loop ? QSoundEffect::Infinite : 1);
        m_loadedAssetCount++;
        connect(effect, &QSoundEffect::statusChanged, this, [effect, path]() {
            if (effect->status() == QSoundEffect::Error) {
                qWarning() << "[Audio::SoundManager] QSoundEffect error on" << path;
            }
        });
    } else {
        m_failedAssetCount++;
    }
}

void SoundManager::queueOneShot(const std::vector<int16_t>* bank, float volumeScale) {
    if (!bank || bank->empty()) return;
    std::lock_guard<std::mutex> lock(m_mixMutex);
    if (m_oneShots.size() < 16) {
        OneShotVoice voice;
        voice.bank = bank;
        voice.pos = 0;
        voice.volume = volumeScale;
        m_oneShots.push_back(voice);
    }
}

void SoundManager::startPlaybackEngine() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const auto outputs = QMediaDevices::audioOutputs();
    if (outputs.isEmpty()) {
        m_audioDeviceName = "None (Headless/Offscreen)";
        m_playbackRunning = false;
        return;
    }
    auto dev = QMediaDevices::defaultAudioOutput();
    if (dev.isNull()) {
        m_audioDeviceName = "None (Null Default)";
        m_playbackRunning = false;
        return;
    }
    m_audioDeviceName = dev.description();

    QAudioFormat format;
    format.setSampleRate(22050);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);

    if (!dev.isFormatSupported(format)) {
        // Do not feed 22050Hz Mono Int16 PCM into an incompatible device format;
        // fall back cleanly to QMediaPlayer + QSoundEffect which resample natively.
        m_playbackRunning = false;
        return;
    }

    try {
        m_audioSink = std::make_unique<QAudioSink>(dev, format, this);
        m_mixerDevice = std::make_unique<MixerIODevice>(this);
        if (m_mixerDevice->open(QIODevice::ReadOnly)) {
            m_audioSink->start(m_mixerDevice.get());
            m_playbackRunning = (m_audioSink->state() != QAudio::StoppedState);
        }
    } catch (...) {
        m_playbackRunning = false;
    }
#else
    m_audioDeviceName = "Legacy Audio";
    m_playbackRunning = false;
#endif
}

SoundManager::~SoundManager() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    if (m_audioSink) {
        m_audioSink->stop();
    }
#endif
    if (m_menuMusicPlayer) m_menuMusicPlayer->stop();
    if (m_raceMusicPlayer) m_raceMusicPlayer->stop();
}

static QString makeAudioPath(const char* name) {
    QString tmpDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    if (tmpDir.isEmpty()) tmpDir = "/tmp";
    return tmpDir + QString("/hcr_snd_%1.wav").arg(name);
}

static QString trackAssetPath(MusicTrack track) {
    switch (track) {
        case MusicTrack::MENU: return resolveAsset("music/menu_music.wav");
        case MusicTrack::GARAGE: return resolveAsset("music/garage_music.wav");
        case MusicTrack::RACE: return resolveAsset("music/race_music.wav");
        case MusicTrack::RACE_DESERT: return resolveAsset("music/race_desert.wav");
        case MusicTrack::RACE_MOUNTAIN: return resolveAsset("music/race_mountain.wav");
        case MusicTrack::RACE_MOON: return resolveAsset("music/race_moon.wav");
        case MusicTrack::RACE_NEON: {
            QString neon = resolveAsset("music/race_neon.wav");
            return neon.isEmpty() ? resolveAsset("music/race_music.wav") : neon;
        }
        case MusicTrack::GAME_OVER: return resolveAsset("music/game_over.wav");
        case MusicTrack::POKEMON_CHIPTUNE: return makeAudioPath("music_pokemon");
        case MusicTrack::SOOTHING_PASTORAL: return makeAudioPath("music_soothing");
        case MusicTrack::EDGY_SYNTHWAVE: return makeAudioPath("music_edgy");
        case MusicTrack::ENERGETIC_ARCADE: return resolveAsset("music/race_music.wav");
        case MusicTrack::NONE: break;
    }
    return QString();
}

static bool isRaceMusicTrack(MusicTrack track) {
    switch (track) {
        case MusicTrack::RACE:
        case MusicTrack::RACE_DESERT:
        case MusicTrack::RACE_MOUNTAIN:
        case MusicTrack::RACE_MOON:
        case MusicTrack::RACE_NEON:
        case MusicTrack::POKEMON_CHIPTUNE:
        case MusicTrack::SOOTHING_PASTORAL:
        case MusicTrack::EDGY_SYNTHWAVE:
        case MusicTrack::ENERGETIC_ARCADE:
            return true;
        default:
            return false;
    }
}

void SoundManager::initProceduralSounds() {
    const uint32_t SR = 22050;

    auto makePath = [&](const char* name) -> QString {
        return makeAudioPath(name);
    };

    // Helper PRNG for synthesis fallback
    uint32_t seed = 424242;
    auto rnd = [&]() -> float {
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF;
        return (static_cast<float>(seed) / 2147483647.0f) * 2.0f - 1.0f;
    };

    // Wire QMediaPlayer & QAudioOutput for high-reliability background music streaming
    m_menuMusicPlayer->setAudioOutput(m_menuAudioOut.get());
    m_menuMusicPlayer->setLoops(QMediaPlayer::Infinite);
    m_raceMusicPlayer->setAudioOutput(m_raceAudioOut.get());
    m_raceMusicPlayer->setLoops(QMediaPlayer::Infinite);

    connect(m_menuMusicPlayer.get(), &QMediaPlayer::errorOccurred, this, [](QMediaPlayer::Error error, const QString& errorString) {
        if (error != QMediaPlayer::NoError) {
            qWarning() << "[Audio::SoundManager] Menu music player error:" << error << errorString;
        }
    });
    connect(m_raceMusicPlayer.get(), &QMediaPlayer::errorOccurred, this, [](QMediaPlayer::Error error, const QString& errorString) {
        if (error != QMediaPlayer::NoError) {
            qWarning() << "[Audio::SoundManager] Race music player error:" << error << errorString;
        }
    });

    // 1. Click Sound
    {
        QString path = resolveAsset("sfx/click.wav");
        uint32_t fileSR = 22050;
        bool loaded = false;
        if (!path.isEmpty() && readWavFile(path, m_bankClick, fileSR)) {
            attachEffect(m_sndClick.get(), path, false);
            loaded = true;
        }
        if (!loaded) {
            QString fbPath = makePath("click");
            int count = static_cast<int>(SR * 0.025f);
            m_bankClick.resize(count);
            for (int i = 0; i < count; ++i) {
                float t = static_cast<float>(i) / SR;
                float env = std::exp(-t * 140.0f);
                float s = std::sin(2.0f * M_PI * 1250.0f * t) * env;
                m_bankClick[i] = static_cast<int16_t>(s * 22000.0f);
            }
            writeWavFile(fbPath, m_bankClick, SR);
            attachEffect(m_sndClick.get(), fbPath, false);
        }
    }

    // 2. Coin Sound
    {
        QString path = resolveAsset("sfx/coin.wav");
        uint32_t fileSR = 22050;
        bool loaded = false;
        if (!path.isEmpty() && readWavFile(path, m_bankCoin, fileSR)) {
            attachEffect(m_sndCoin.get(), path, false);
            loaded = true;
        }
        if (!loaded) {
            QString fbPath = makePath("coin");
            int count = static_cast<int>(SR * 0.12f);
            m_bankCoin.resize(count);
            for (int i = 0; i < count; ++i) {
                float t = static_cast<float>(i) / SR;
                float freq = (t < 0.05f) ? 987.77f : 1318.51f;
                float env = (t < 0.05f) ? 1.0f : std::exp(-(t - 0.05f) * 25.0f);
                float s = (std::sin(2.0f * M_PI * freq * t) + 0.25f * std::sin(4.0f * M_PI * freq * t)) * env;
                m_bankCoin[i] = static_cast<int16_t>(s * 24000.0f);
            }
            writeWavFile(fbPath, m_bankCoin, SR);
            attachEffect(m_sndCoin.get(), fbPath, false);
        }
    }

    // 3. Fuel Sound
    {
        QString path = resolveAsset("sfx/fuel.wav");
        uint32_t fileSR = 22050;
        bool loaded = false;
        if (!path.isEmpty() && readWavFile(path, m_bankFuel, fileSR)) {
            attachEffect(m_sndFuel.get(), path, false);
            loaded = true;
        }
        if (!loaded) {
            QString fbPath = makePath("fuel");
            int count = static_cast<int>(SR * 0.22f);
            m_bankFuel.resize(count);
            for (int i = 0; i < count; ++i) {
                float t = static_cast<float>(i) / SR;
                float freq = 280.0f + 680.0f * (t / 0.22f);
                float env = std::sin((t / 0.22f) * M_PI);
                float s = std::sin(2.0f * M_PI * freq * t) * env;
                m_bankFuel[i] = static_cast<int16_t>(s * 24000.0f);
            }
            writeWavFile(fbPath, m_bankFuel, SR);
            attachEffect(m_sndFuel.get(), fbPath, false);
        }
    }

    // 4. Stunt Fanfare
    {
        QString path = resolveAsset("sfx/stunt.wav");
        uint32_t fileSR = 22050;
        bool loaded = false;
        if (!path.isEmpty() && readWavFile(path, m_bankStunt, fileSR)) {
            attachEffect(m_sndStunt.get(), path, false);
            loaded = true;
        }
        if (!loaded) {
            QString fbPath = makePath("stunt");
            int count = static_cast<int>(SR * 0.36f);
            m_bankStunt.resize(count);
            for (int i = 0; i < count; ++i) {
                float t = static_cast<float>(i) / SR;
                float freq = (t < 0.09f) ? 523.25f : (t < 0.18f) ? 659.25f : (t < 0.27f) ? 783.99f : 1046.50f;
                float noteT = std::fmod(t, 0.09f);
                float env = std::exp(-noteT * 14.0f);
                float s = (std::sin(2.0f * M_PI * freq * t) + 0.35f * std::sin(4.0f * M_PI * freq * t)) * env;
                m_bankStunt[i] = static_cast<int16_t>(s * 26000.0f);
            }
            writeWavFile(fbPath, m_bankStunt, SR);
            attachEffect(m_sndStunt.get(), fbPath, false);
        }
    }

    // 5. Crash Sound
    {
        QString path = resolveAsset("sfx/crash.wav");
        uint32_t fileSR = 22050;
        bool loaded = false;
        if (!path.isEmpty() && readWavFile(path, m_bankCrash, fileSR)) {
            attachEffect(m_sndCrash.get(), path, false);
            loaded = true;
        }
        if (!loaded) {
            QString fbPath = makePath("crash");
            int count = static_cast<int>(SR * 0.50f);
            m_bankCrash.resize(count);
            for (int i = 0; i < count; ++i) {
                float t = static_cast<float>(i) / SR;
                float boom = std::sin(2.0f * M_PI * 55.0f * t) * std::exp(-t * 6.0f);
                float crunch = rnd() * std::exp(-t * 12.0f);
                float metal = std::sin(2.0f * M_PI * 420.0f * t) * std::exp(-t * 22.0f);
                float s = boom * 0.75f + crunch * 0.55f + metal * 0.25f;
                m_bankCrash[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 28000.0f);
            }
            writeWavFile(fbPath, m_bankCrash, SR);
            attachEffect(m_sndCrash.get(), fbPath, false);
        }
    }

    // 6. Soft Impact (warm cushioned suspension thump)
    {
        QString fbPath = makePath("impact_soft_warm");
        int count = static_cast<int>(SR * 0.14f);
        m_bankImpactSoft.resize(count);
        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            float env = std::sin(std::min(1.0f, t / 0.012f) * static_cast<float>(M_PI) * 0.5f) * std::exp(-t * 24.0f);
            float bump = std::sin(2.0f * static_cast<float>(M_PI) * 78.0f * t) * env;
            m_bankImpactSoft[i] = static_cast<int16_t>(std::clamp(bump, -1.0f, 1.0f) * 12000.0f);
        }
        writeWavFile(fbPath, m_bankImpactSoft, SR);
        attachEffect(m_sndImpactSoft.get(), fbPath, false);
    }

    // 7. Hard Impact (deep damped chassis thud, zero metallic screech)
    {
        QString fbPath = makePath("impact_hard_warm");
        int count = static_cast<int>(SR * 0.22f);
        m_bankImpactHard.resize(count);
        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            float env = std::sin(std::min(1.0f, t / 0.010f) * static_cast<float>(M_PI) * 0.5f) * std::exp(-t * 16.0f);
            float thud = (std::sin(2.0f * static_cast<float>(M_PI) * 68.0f * t) * 0.75f
                        + std::sin(2.0f * static_cast<float>(M_PI) * 136.0f * t) * 0.25f) * env;
            m_bankImpactHard[i] = static_cast<int16_t>(std::clamp(thud, -1.0f, 1.0f) * 16000.0f);
        }
        writeWavFile(fbPath, m_bankImpactHard, SR);
        attachEffect(m_sndImpactHard.get(), fbPath, false);
    }

    // 8. Soft Landing (cushioned tire touchdown)
    {
        QString fbPath = makePath("landing_soft_warm");
        int count = static_cast<int>(SR * 0.14f);
        m_bankLandingSoft.resize(count);
        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            float env = std::sin(std::min(1.0f, t / 0.012f) * static_cast<float>(M_PI) * 0.5f) * std::exp(-t * 22.0f);
            float thud = std::sin(2.0f * static_cast<float>(M_PI) * (92.0f - 28.0f * (t / 0.14f)) * t) * env;
            m_bankLandingSoft[i] = static_cast<int16_t>(std::clamp(thud, -1.0f, 1.0f) * 13000.0f);
        }
        writeWavFile(fbPath, m_bankLandingSoft, SR);
        attachEffect(m_sndLandingSoft.get(), fbPath, false);
    }

    // 9. Hard Landing (deep soft-damped suspension bottom-out)
    {
        QString fbPath = makePath("landing_hard_warm");
        int count = static_cast<int>(SR * 0.20f);
        m_bankLandingHard.resize(count);
        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            float env = std::sin(std::min(1.0f, t / 0.010f) * static_cast<float>(M_PI) * 0.5f) * std::exp(-t * 15.0f);
            float boom = std::sin(2.0f * static_cast<float>(M_PI) * (76.0f - 22.0f * (t / 0.20f)) * t) * env;
            m_bankLandingHard[i] = static_cast<int16_t>(std::clamp(boom, -1.0f, 1.0f) * 16500.0f);
        }
        writeWavFile(fbPath, m_bankLandingHard, SR);
        attachEffect(m_sndLandingHard.get(), fbPath, false);
    }

    // 10. Jump Takeoff (soft, pleasant pneumatic suspension lift)
    {
        QString fbPath = makePath("jump_soft");
        int count = static_cast<int>(SR * 0.11f);
        m_bankJump.resize(count);
        float phase = 0.0f;
        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            float frac = t / 0.11f;
            float freq = 145.0f + 135.0f * frac;
            phase += freq / static_cast<float>(SR);
            float env = std::sin(frac * static_cast<float>(M_PI)) * std::exp(-frac * 1.6f);
            float s = std::sin(2.0f * static_cast<float>(M_PI) * phase) * env;
            m_bankJump[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 12000.0f);
        }
        writeWavFile(fbPath, m_bankJump, SR);
        attachEffect(m_sndJump.get(), fbPath, false);
    }

    // 11. Tyre Rolling Loop (silky low-passed warm road hum, zero harsh static)
    {
        QString fbPath = makePath("tyre_roll_warm");
        int count = static_cast<int>(SR * 1.2f);
        m_bankTyreRoll.resize(count);
        float lp1 = 0.0f, lp2 = 0.0f;
        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            float r = rnd();
            lp1 += (r - lp1) * 0.035f;
            lp2 += (lp1 - lp2) * 0.035f;
            float hum = std::sin(2.0f * static_cast<float>(M_PI) * 55.0f * t) * 0.25f;
            float s = lp2 * 1.1f + hum;
            m_bankTyreRoll[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 5500.0f);
        }
        writeWavFile(fbPath, m_bankTyreRoll, SR);
        attachEffect(m_sndTyreRoll.get(), fbPath, true);
    }

    // 12. Tyre Skid Loop (soft muffled gravel brush, zero high-pitched screech)
    {
        QString fbPath = makePath("skid_soft");
        int count = static_cast<int>(SR * 1.2f);
        m_bankTyreSkidAsphalt.resize(count);
        float lp1 = 0.0f, lp2 = 0.0f;
        for (int i = 0; i < count; ++i) {
            float r = rnd();
            lp1 += (r - lp1) * 0.055f;
            lp2 += (lp1 - lp2) * 0.055f;
            m_bankTyreSkidAsphalt[i] = static_cast<int16_t>(std::clamp(lp2 * 1.3f, -1.0f, 1.0f) * 6000.0f);
        }
        m_bankTyreSkidDirt = m_bankTyreSkidAsphalt;
        m_bankTyreSkidSand = m_bankTyreSkidAsphalt;
        writeWavFile(fbPath, m_bankTyreSkidAsphalt, SR);
        attachEffect(m_sndTyreSkidAsphalt.get(), fbPath, true);
        attachEffect(m_sndTyreSkidDirt.get(), fbPath, true);
        attachEffect(m_sndTyreSkidSand.get(), fbPath, true);
    }

    // 13. Environmental Wind Loop (gentle soft breeze)
    {
        QString fbPath = makePath("wind_soft");
        int count = static_cast<int>(SR * 2.0f);
        m_bankWind.resize(count);
        float lp1 = 0.0f, lp2 = 0.0f;
        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            float r = rnd();
            float cutoff = 0.045f + 0.015f * std::sin(2.0f * static_cast<float>(M_PI) * 0.5f * t);
            lp1 += (r - lp1) * cutoff;
            lp2 += (lp1 - lp2) * cutoff;
            m_bankWind[i] = static_cast<int16_t>(std::clamp(lp2 * 1.2f, -1.0f, 1.0f) * 5500.0f);
        }
        writeWavFile(fbPath, m_bankWind, SR);
        attachEffect(m_sndWind.get(), fbPath, true);
    }

    // 14. Engine Soundbank Tiers (5 Warm, Mellow, Seamless Purr Loops — replaces harsh 44.1kHz sawtooth buzz)
    const float tierFreqs[ENGINE_TIER_COUNT] = {48.0f, 66.0f, 88.0f, 112.0f, 138.0f};
    for (int k = 0; k < ENGINE_TIER_COUNT; ++k) {
        QString fbPath = makePath(QString("engine_warm_%1").arg(k).toLatin1().constData());
        // Exact integer number of cycles for click-free seamless looping
        int cycles = static_cast<int>(std::round(tierFreqs[k] * 1.0f));
        int count = static_cast<int>(std::round(static_cast<float>(SR) * cycles / tierFreqs[k]));
        m_bankEngineTiers[k].resize(count);
        float lp = 0.0f;
        for (int i = 0; i < count; ++i) {
            float phase = static_cast<float>(i) * static_cast<float>(cycles) / static_cast<float>(count);
            float twoPi = 2.0f * static_cast<float>(M_PI);
            float p1 = std::sin(twoPi * phase) * 0.65f;
            float p2 = std::sin(twoPi * 2.0f * phase) * 0.28f;
            float p3 = std::sin(twoPi * 3.0f * phase) * 0.07f;
            float raw = p1 + p2 + p3;
            lp += 0.14f * (raw - lp);
            m_bankEngineTiers[k][i] = static_cast<int16_t>(std::clamp(lp, -1.0f, 1.0f) * 7500.0f);
        }
        writeWavFile(fbPath, m_bankEngineTiers[k], SR);
        attachEffect(m_sndEngine[k].get(), fbPath, true);
    }

    // 15. Menu Music (QMediaPlayer & QSoundEffect fallback)
    {
        QString menuPath = resolveAsset("music/menu_music.wav");
        uint32_t fileSR = 22050;
        bool loaded = false;
        if (!menuPath.isEmpty() && readWavFile(menuPath, m_bankMenuMusic, fileSR)) {
            attachEffect(m_sndMenuMusic.get(), menuPath, true);
            loaded = true;
        }
        if (!loaded) {
            QString fbPath = makePath("music_menu");
            int count = static_cast<int>(SR * 7.5f);
            m_bankMenuMusic.resize(count);
            float bpm = 128.0f;
            float beatDur = 60.0f / bpm;
            const float bassNotes[4] = {110.0f, 87.31f, 130.81f, 98.0f};
            const float leadMelody[16] = {
                440.0f, 440.0f, 523.25f, 659.25f, 587.33f, 523.25f, 440.0f, 392.0f,
                440.0f, 523.25f, 659.25f, 783.99f, 659.25f, 587.33f, 523.25f, 440.0f
            };

            for (int i = 0; i < count; ++i) {
                float t = static_cast<float>(i) / SR;
                int bar = static_cast<int>(t / (beatDur * 4.0f)) % 4;
                int beat16 = static_cast<int>(t / (beatDur * 0.25f)) % 16;
                float noteT = std::fmod(t, beatDur * 0.25f);
                float bFreq = bassNotes[bar];
                float bEnv = std::exp(-noteT * 12.0f);
                float bass = (std::sin(2.0f * M_PI * bFreq * t) + 0.3f * std::sin(4.0f * M_PI * bFreq * t)) * bEnv;
                float lFreq = leadMelody[beat16];
                float vib = 1.0f + 0.015f * std::sin(2.0f * M_PI * 6.0f * t);
                float lEnv = std::exp(-noteT * 6.0f);
                float phase = std::fmod(t * lFreq * vib, 1.0f);
                float lead = ((phase < 0.5f) ? 0.35f : -0.35f) * lEnv;
                int beat = static_cast<int>(t / beatDur) % 4;
                float bT = std::fmod(t, beatDur);
                float kick = (beat == 0 || beat == 2) ? std::sin(2.0f * M_PI * (120.0f - 80.0f * (bT / beatDur)) * bT) * std::exp(-bT * 22.0f) : 0.0f;
                float snare = (beat == 1 || beat == 3) ? rnd() * std::exp(-bT * 28.0f) * 0.4f : 0.0f;
                float hihat = rnd() * std::exp(-std::fmod(t, beatDur * 0.5f) * 55.0f) * 0.15f;
                float s = (bass * 0.45f + lead * 0.40f + kick * 0.50f + snare + hihat);
                m_bankMenuMusic[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 23000.0f);
            }
            writeWavFile(fbPath, m_bankMenuMusic, SR);
            attachEffect(m_sndMenuMusic.get(), fbPath, true);
            menuPath = fbPath;
        }
        if (m_menuMusicPlayer && !menuPath.isEmpty()) {
            m_menuMusicPlayer->setSource(QUrl::fromLocalFile(menuPath));
        }
    }

    // 16. Race Music (QMediaPlayer & QSoundEffect fallback)
    {
        QString racePath = resolveAsset("music/race_music.wav");
        uint32_t fileSR = 22050;
        bool loaded = false;
        if (!racePath.isEmpty() && readWavFile(racePath, m_bankRaceMusic, fileSR)) {
            attachEffect(m_sndRaceMusic.get(), racePath, true);
            loaded = true;
        }
        if (!loaded) {
            QString fbPath = makePath("music_race");
            int count = static_cast<int>(SR * 6.8f);
            m_bankRaceMusic.resize(count);
            float bpm = 140.0f;
            float beatDur = 60.0f / bpm;
            const float raceBass[4] = {146.83f, 116.54f, 130.81f, 146.83f};
            const float raceLead[16] = {
                587.33f, 587.33f, 698.46f, 783.99f, 880.00f, 783.99f, 698.46f, 587.33f,
                523.25f, 587.33f, 698.46f, 880.00f, 1046.5f, 880.00f, 698.46f, 587.33f
            };

            for (int i = 0; i < count; ++i) {
                float t = static_cast<float>(i) / SR;
                int bar = static_cast<int>(t / (beatDur * 4.0f)) % 4;
                int beat16 = static_cast<int>(t / (beatDur * 0.25f)) % 16;
                float noteT = std::fmod(t, beatDur * 0.25f);
                float bFreq = raceBass[bar];
                float bEnv = std::exp(-noteT * 14.0f);
                float saw = (2.0f * std::fmod(t * bFreq, 1.0f) - 1.0f) * 0.40f * bEnv;
                float lFreq = raceLead[beat16];
                float lEnv = std::exp(-noteT * 8.0f);
                float leadPh = std::fmod(t * lFreq, 1.0f);
                float lead = ((leadPh < 0.4f) ? 0.40f : -0.40f) * lEnv;
                float bT = std::fmod(t, beatDur);
                float kick = std::sin(2.0f * M_PI * (140.0f - 90.0f * (bT / beatDur)) * bT) * std::exp(-bT * 20.0f) * 0.6f;
                int beat = static_cast<int>(t / beatDur) % 4;
                float snare = (beat == 1 || beat == 3) ? rnd() * std::exp(-bT * 30.0f) * 0.5f : 0.0f;
                float hat = rnd() * std::exp(-std::fmod(t, beatDur * 0.25f) * 60.0f) * 0.18f;
                float s = (saw * 0.45f + lead * 0.45f + kick + snare + hat);
                m_bankRaceMusic[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 24000.0f);
            }
            writeWavFile(fbPath, m_bankRaceMusic, SR);
            attachEffect(m_sndRaceMusic.get(), fbPath, true);
            racePath = fbPath;
        }
        if (m_raceMusicPlayer && !racePath.isEmpty()) {
            m_raceMusicPlayer->setSource(QUrl::fromLocalFile(racePath));
        }
    }

    // 17. Pokemon OG Game Boy 8-bit Chiptune Theme
    {
        QString fbPath = makePath("music_pokemon");
        int count = static_cast<int>(SR * 8.0f);
        m_bankPokemonMusic.resize(count);
        float bpm = 136.0f;
        float beatDur = 60.0f / bpm;
        // Classic Pokemon Route 1 / Battle Fanfare Melody (Frequencies in Hz)
        const float pkMelody[16] = {
            392.00f, 523.25f, 587.33f, 659.25f, 783.99f, 659.25f, 587.33f, 523.25f,
            440.00f, 523.25f, 659.25f, 587.33f, 523.25f, 440.00f, 392.00f, 440.00f
        };
        const float pkBass[8] = {130.81f, 130.81f, 174.61f, 174.61f, 196.00f, 196.00f, 130.81f, 196.00f};

        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            int beat16 = static_cast<int>(t / (beatDur * 0.25f)) % 16;
            int bar8 = static_cast<int>(t / (beatDur * 0.5f)) % 8;
            float noteT = std::fmod(t, beatDur * 0.25f);
            float env = std::exp(-noteT * 10.0f);

            // Channel 1: 50% duty cycle square wave (Lead)
            float freq1 = pkMelody[beat16];
            float sq1 = (std::fmod(t * freq1, 1.0f) < 0.50f) ? 0.35f : -0.35f;

            // Channel 2: 25% duty cycle square wave (Harmony / Arpeggio)
            float freq2 = freq1 * 1.5f;
            float sq2 = (std::fmod(t * freq2, 1.0f) < 0.25f) ? 0.22f : -0.22f;

            // Channel 3: 4-bit stepped triangle wave bass
            float bFreq = pkBass[bar8];
            float triPhase = std::fmod(t * bFreq, 1.0f);
            float tri = (triPhase < 0.5f) ? (4.0f * triPhase - 1.0f) : (3.0f - 4.0f * triPhase);
            // 4-bit quantization (16 levels)
            tri = std::round(tri * 8.0f) / 8.0f * 0.45f;

            // Channel 4: Pseudo-random LFSR noise drums
            int beat = static_cast<int>(t / (beatDur * 0.5f)) % 4;
            float drT = std::fmod(t, beatDur * 0.5f);
            float noiseHit = (beat == 1 || beat == 3) ? rnd() * std::exp(-drT * 40.0f) * 0.35f : 0.0f;
            float hat = rnd() * std::exp(-std::fmod(t, beatDur * 0.25f) * 70.0f) * 0.12f;

            float s = (sq1 * env + sq2 * env * 0.7f + tri + noiseHit + hat) * 0.85f;
            m_bankPokemonMusic[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 23000.0f);
        }
        writeWavFile(fbPath, m_bankPokemonMusic, SR);
    }

    // 18. Soothing Pastoral Theme
    {
        QString fbPath = makePath("music_soothing");
        int count = static_cast<int>(SR * 9.0f);
        m_bankSoothingMusic.resize(count);
        float bpm = 92.0f;
        float beatDur = 60.0f / bpm;
        const float chords[4] = {261.63f, 329.63f, 392.00f, 440.00f}; // C - E - G - A

        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            int bar = static_cast<int>(t / (beatDur * 2.0f)) % 4;
            float root = chords[bar];
            float arp = (static_cast<int>(t * 4.0f) % 4 == 0) ? root :
                        (static_cast<int>(t * 4.0f) % 4 == 1) ? root * 1.25f :
                        (static_cast<int>(t * 4.0f) % 4 == 2) ? root * 1.50f : root * 2.0f;

            float noteT = std::fmod(t, 0.25f);
            float env = std::exp(-noteT * 5.0f);
            float chime = std::sin(2.0f * M_PI * arp * t) * env * 0.35f;
            float warmBass = std::sin(2.0f * M_PI * (root * 0.5f) * t) * 0.35f;
            float softPad = std::sin(2.0f * M_PI * root * t * 1.002f) * 0.18f;

            float s = chime + warmBass + softPad;
            m_bankSoothingMusic[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 21000.0f);
        }
        writeWavFile(fbPath, m_bankSoothingMusic, SR);
    }

    // 19. Edgy Cyber Synthwave Theme
    {
        QString fbPath = makePath("music_edgy");
        int count = static_cast<int>(SR * 7.0f);
        m_bankEdgyMusic.resize(count);
        float bpm = 132.0f;
        float beatDur = 60.0f / bpm;
        const float edgyBassNotes[4] = {110.0f, 98.0f, 87.31f, 130.81f};

        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            int bar = static_cast<int>(t / (beatDur * 4.0f)) % 4;
            float bFreq = edgyBassNotes[bar];
            float saw1 = (2.0f * std::fmod(t * bFreq, 1.0f) - 1.0f);
            float saw2 = (2.0f * std::fmod(t * (bFreq * 1.006f), 1.0f) - 1.0f);
            float bass = (saw1 + saw2) * 0.35f;

            // Arpeggio
            float arpFreq = bFreq * (2.0f + 0.5f * (static_cast<int>(t * 8.0f) % 4));
            float leadPh = std::fmod(t * arpFreq, 1.0f);
            float lead = ((leadPh < 0.45f) ? 0.35f : -0.35f) * std::exp(-std::fmod(t, 0.125f) * 12.0f);

            int beat = static_cast<int>(t / beatDur) % 4;
            float bT = std::fmod(t, beatDur);
            float kick = (beat == 0 || beat == 2) ? std::sin(2.0f * M_PI * 80.0f * bT) * std::exp(-bT * 26.0f) * 0.7f : 0.0f;
            float clap = (beat == 1 || beat == 3) ? rnd() * std::exp(-bT * 25.0f) * 0.45f : 0.0f;

            float s = bass * 0.45f + lead * 0.35f + kick + clap;
            m_bankEdgyMusic[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 24000.0f);
        }
        writeWavFile(fbPath, m_bankEdgyMusic, SR);
    }

    // 20. Neck Crunch / Bone Snap SFX
    {
        QString fbPath = makePath("neck_crunch");
        int count = static_cast<int>(SR * 0.35f);
        m_bankNeckCrunch.resize(count);
        for (int i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / SR;
            float snap1 = std::sin(2.0f * M_PI * (420.0f - 300.0f * t) * t) * std::exp(-t * 22.0f);
            float snap2 = (rnd() * 2.0f - 1.0f) * std::exp(-t * 35.0f) * 0.8f;
            float thud = std::sin(2.0f * M_PI * 55.0f * t) * std::exp(-t * 12.0f) * 0.9f;
            float s = snap1 * 0.6f + snap2 + thud;
            m_bankNeckCrunch[i] = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 29000.0f);
        }
        writeWavFile(fbPath, m_bankNeckCrunch, SR);
    }
}

void SoundManager::playEffectSafe(QSoundEffect* effect, float volumeScale) {
    // When QAudioSink software mixer is active, all SFX are already mixed cleanly without 18-stream GStreamer stalls
    if (m_playbackRunning || !effect) return;
    float effVol = std::clamp(m_masterVolume * m_sfxVolume * volumeScale, 0.0f, 1.0f);
    if (std::abs(effect->volume() - effVol) > 0.02f) {
        effect->setVolume(effVol);
    }
    if (effect->isLoaded()) {
        effect->stop();
        effect->play();
    }
}

void SoundManager::updateLoopSafe(QSoundEffect* effect, float targetVol, bool active) {
    if (m_playbackRunning || !effect) return;
    float effVol = std::clamp(m_masterVolume * targetVol, 0.0f, 1.0f);
    if (std::abs(effect->volume() - effVol) > 0.02f) {
        effect->setVolume(effVol);
    }

    if (active && effVol > 0.01f) {
        if (!effect->isPlaying() && effect->isLoaded()) {
            effect->play();
        }
    } else {
        if (effect->isPlaying() && effVol <= 0.005f) {
            effect->stop();
        }
    }
}

void SoundManager::setMasterVolume(float vol) {
    m_masterVolume = std::clamp(vol, 0.0f, 1.0f);
    applyVolumeScales();
}

void SoundManager::setMusicVolume(float vol) {
    m_musicVolume = std::clamp(vol, 0.0f, 1.0f);
    applyVolumeScales();
}

void SoundManager::setSfxVolume(float vol) {
    m_sfxVolume = std::clamp(vol, 0.0f, 1.0f);
    applyVolumeScales();
}

void SoundManager::applyVolumeScales() {
    if (m_playbackRunning) return;
    // Dynamically adjust active loop volumes (fallback mode only)
    // Music volume is driven solely by QAudioSink (when running) or QMediaPlayer (fallback)
    if (m_menuAudioOut) m_menuAudioOut->setVolume(std::clamp(m_masterVolume * m_musicVolume * m_menuMusicVol, 0.0f, 1.0f));
    if (m_raceAudioOut) m_raceAudioOut->setVolume(std::clamp(m_masterVolume * m_musicVolume * m_raceMusicVol, 0.0f, 1.0f));

    if (m_sndTyreRoll) m_sndTyreRoll->setVolume(m_masterVolume * m_sfxVolume * m_tyreRollVolume);
    if (m_sndWind) m_sndWind->setVolume(m_masterVolume * m_sfxVolume * m_windVolume);
    if (m_sndTyreSkidAsphalt) m_sndTyreSkidAsphalt->setVolume(m_masterVolume * m_sfxVolume * m_tyreSkidVolume);
    if (m_sndTyreSkidDirt) m_sndTyreSkidDirt->setVolume(m_masterVolume * m_sfxVolume * m_tyreSkidVolume);
    if (m_sndTyreSkidSand) m_sndTyreSkidSand->setVolume(m_masterVolume * m_sfxVolume * m_tyreSkidVolume);

    for (int k = 0; k < ENGINE_TIER_COUNT; ++k) {
        if (m_sndEngine[k]) {
            m_sndEngine[k]->setVolume(m_masterVolume * m_sfxVolume * m_engineTierVolumes[k]);
        }
    }
}

void SoundManager::setTargetMusic(MusicTrack track) {
    if (m_targetMusicTrack == track) return;
    m_targetMusicTrack = track;

    const QString path = trackAssetPath(track);
    if (path.isEmpty()) return;

    if (track == MusicTrack::MENU || track == MusicTrack::GARAGE || track == MusicTrack::GAME_OVER) {
        uint32_t fileSampleRate = 22050;
        std::vector<int16_t> tempBuf;
        if (loadValidatedWav(path, tempBuf, fileSampleRate)) {
            std::lock_guard<std::mutex> lock(m_mixMutex);
            m_bankMenuMusic.swap(tempBuf);
            m_synthMenuMusicPos = 0;
        }
        if (!m_playbackRunning && m_menuMusicPlayer) {
            m_menuMusicPlayer->stop();
            m_menuMusicPlayer->setSource(QUrl::fromLocalFile(path));
            m_menuMusicPlayer->play();
        }
        return;
    }

    if (!isRaceMusicTrack(track)) return;

    uint32_t fileSampleRate = 22050;
    std::vector<int16_t> tempBuf;
    bool loaded = loadValidatedWav(path, tempBuf, fileSampleRate);
    if (loaded) {
        std::lock_guard<std::mutex> lock(m_mixMutex);
        m_bankRaceMusic.swap(tempBuf);
        m_synthRaceMusicPos = 0;
    }
    if (!m_playbackRunning && m_raceMusicPlayer) {
        m_raceMusicPlayer->stop();
        m_raceMusicPlayer->setSource(QUrl::fromLocalFile(path));
        m_raceMusicPlayer->play();
    }
}

void SoundManager::playNeckCrunch() {
    queueOneShot(&m_bankNeckCrunch, 0.95f);
    playCrash();
}

void SoundManager::stopAllMusic() {
    m_targetMusicTrack = MusicTrack::NONE;
    m_activeMusicTrack = MusicTrack::NONE;
    m_menuMusicVol = 0.0f;
    m_raceMusicVol = 0.0f;
    if (m_sndMenuMusic) m_sndMenuMusic->stop();
    if (m_sndRaceMusic) m_sndRaceMusic->stop();
    if (m_menuMusicPlayer) m_menuMusicPlayer->stop();
    if (m_raceMusicPlayer) m_raceMusicPlayer->stop();
}

void SoundManager::playButtonClick() {
    playEffectSafe(m_sndClick.get(), 0.75f);
    queueOneShot(&m_bankClick, 0.75f);
}

void SoundManager::playCoinPickup() {
    m_coinStreakTimer = 0.40f;
    m_coinStreak++;
    float vol = std::min(1.0f, 0.75f + m_coinStreak * 0.05f);
    playEffectSafe(m_sndCoin.get(), vol);
    queueOneShot(&m_bankCoin, vol);
}

void SoundManager::playFuelPickup() {
    playEffectSafe(m_sndFuel.get(), 0.90f);
    queueOneShot(&m_bankFuel, 0.90f);
}

void SoundManager::playStuntCheer() {
    playEffectSafe(m_sndStunt.get(), 0.95f);
    queueOneShot(&m_bankStunt, 0.95f);
}

void SoundManager::playCrash() {
    if (m_cooldownCrash > 0.0f) return;
    m_cooldownCrash = 0.50f;
    playEffectSafe(m_sndCrash.get(), 1.0f);
    queueOneShot(&m_bankCrash, 1.0f);
}

void SoundManager::playSoftImpact(float intensity) {
    if (m_cooldownImpact > 0.0f) return;
    m_cooldownImpact = 0.08f;
    m_lastImpactIntensity = intensity;
    float vol = std::clamp(intensity * 0.70f, 0.20f, 0.85f);
    playEffectSafe(m_sndImpactSoft.get(), vol);
    queueOneShot(&m_bankImpactSoft, vol);
}

void SoundManager::playHardImpact(float intensity) {
    if (m_cooldownImpact > 0.0f && intensity <= m_lastImpactIntensity) return;
    m_cooldownImpact = 0.10f;
    m_lastImpactIntensity = intensity;
    float vol = std::clamp(intensity * 0.90f, 0.50f, 1.0f);
    playEffectSafe(m_sndImpactHard.get(), vol);
    queueOneShot(&m_bankImpactHard, vol);
}

void SoundManager::playLandingSoft(float intensity) {
    if (m_cooldownLanding > 0.0f) return;
    m_cooldownLanding = 0.12f;
    float vol = std::clamp(intensity * 0.65f, 0.25f, 0.80f);
    playEffectSafe(m_sndLandingSoft.get(), vol);
    queueOneShot(&m_bankLandingSoft, vol);
}

void SoundManager::playLandingHard(float intensity) {
    if (m_cooldownLanding > 0.0f) return;
    m_cooldownLanding = 0.15f;
    float vol = std::clamp(intensity * 0.90f, 0.50f, 1.0f);
    playEffectSafe(m_sndLandingHard.get(), vol);
    queueOneShot(&m_bankLandingHard, vol);
}

void SoundManager::playJumpTakeoff() {
    if (m_cooldownJump > 0.0f) return;
    m_cooldownJump = 0.15f;
    playEffectSafe(m_sndJump.get(), 0.65f);
    queueOneShot(&m_bankJump, 0.65f);
}

void SoundManager::updateEngineRpm(float rpm, float throttle, Physics::VehicleType type) {
    m_engineRpm = std::clamp(rpm, 1000.0f, 8500.0f);
    m_engineThrottle = std::clamp(throttle, 0.0f, 1.0f);
    m_currentVehicleType = type;

    // Pitch ratio: 0.70 at idle up to 2.50 at redline
    m_enginePitch = 0.70f + 1.80f * ((m_engineRpm - 1000.0f) / 7500.0f);

    // Throttle load adds volume & overdrive
    float loadBoost = (m_engineThrottle > 0.05f) ? (0.20f + 0.25f * m_engineThrottle) : 0.0f;
    m_engineVolume = std::clamp(0.40f + 0.25f * ((m_engineRpm - 1000.0f) / 7500.0f) + loadBoost, 0.0f, 1.0f);

    updateEngineLoops();
}

void SoundManager::updateEngineLoops() {
    // 5 Tiers: 1000, 2200, 4200, 6200, 8200 RPM
    const float tierRpm[ENGINE_TIER_COUNT] = {1000.0f, 2200.0f, 4200.0f, 6200.0f, 8200.0f};

    // Calculate crossfade distribution
    float targetWeights[ENGINE_TIER_COUNT] = {0.0f};

    if (m_engineRpm <= tierRpm[0]) {
        targetWeights[0] = 1.0f;
    } else if (m_engineRpm >= tierRpm[ENGINE_TIER_COUNT - 1]) {
        targetWeights[ENGINE_TIER_COUNT - 1] = 1.0f;
    } else {
        for (int k = 0; k < ENGINE_TIER_COUNT - 1; ++k) {
            if (m_engineRpm >= tierRpm[k] && m_engineRpm <= tierRpm[k + 1]) {
                float frac = (m_engineRpm - tierRpm[k]) / (tierRpm[k + 1] - tierRpm[k]);
                targetWeights[k] = 1.0f - frac;
                targetWeights[k + 1] = frac;
                break;
            }
        }
    }

    // Apply smoothed tier volumes
    for (int k = 0; k < ENGINE_TIER_COUNT; ++k) {
        float desiredVol = targetWeights[k] * m_engineVolume;
        m_engineTierVolumes[k] += (desiredVol - m_engineTierVolumes[k]) * 0.35f;
        updateLoopSafe(m_sndEngine[k].get(), m_sfxVolume * m_engineTierVolumes[k] * 0.30f, m_engineTierVolumes[k] > 0.02f);
    }
}

void SoundManager::update(float dt, const Physics::Vehicle& vehicle, const Physics::Terrain& terrain, Core::StateType state) {
    // 1. Update Cooldown Timers
    m_cooldownImpact = std::max(0.0f, m_cooldownImpact - dt);
    m_cooldownLanding = std::max(0.0f, m_cooldownLanding - dt);
    m_cooldownJump = std::max(0.0f, m_cooldownJump - dt);
    m_cooldownCrash = std::max(0.0f, m_cooldownCrash - dt);
    m_coinStreakTimer = std::max(0.0f, m_coinStreakTimer - dt);
    if (m_coinStreakTimer <= 0.0f) m_coinStreak = 0;

    m_currentBiome = terrain.getBiome();

    // 2. Biome-Aware Music State Automation & Smooth Crossfading
    if (state == Core::StateType::GARAGE) {
        setTargetMusic(MusicTrack::GARAGE);
    } else if (state == Core::StateType::MAIN_MENU || state == Core::StateType::STAGE_SELECT) {
        setTargetMusic(MusicTrack::MENU);
    } else if (state == Core::StateType::GAMEPLAY || state == Core::StateType::MULTIPLAYER_RACE ||
               state == Core::StateType::ONLINE_RACE || state == Core::StateType::PAUSED) {
        MusicTrack biomeTrack = MusicTrack::RACE;
        if (m_currentBiome == "desert") {
            biomeTrack = MusicTrack::RACE_DESERT;
        } else if (m_currentBiome == "moon" || m_currentBiome == "arctic") {
            biomeTrack = MusicTrack::RACE_MOON;
        } else if (m_currentBiome == "mountain" || m_currentBiome == "volcano") {
            biomeTrack = MusicTrack::RACE_MOUNTAIN;
        } else if (m_currentBiome == "neon" || m_currentBiome == "highway") {
            biomeTrack = MusicTrack::RACE_NEON;
        }
        setTargetMusic(biomeTrack);
    } else if (state == Core::StateType::GAME_OVER) {
        setTargetMusic(MusicTrack::NONE);
    }

    float crossfadeRate = 2.5f * dt;
    float targetMenuVol = (m_targetMusicTrack == MusicTrack::MENU || m_targetMusicTrack == MusicTrack::GARAGE ||
                           m_targetMusicTrack == MusicTrack::GAME_OVER) ? 1.0f : 0.0f;
    float targetRaceVol = isRaceMusicTrack(m_targetMusicTrack) ? ((state == Core::StateType::PAUSED) ? 0.35f : 1.0f) : 0.0f;

    m_menuMusicVol += (targetMenuVol - m_menuMusicVol) * std::min(1.0f, crossfadeRate);
    m_raceMusicVol += (targetRaceVol - m_raceMusicVol) * std::min(1.0f, crossfadeRate);

    m_activeMusicTrack = (m_raceMusicVol > m_menuMusicVol && m_raceMusicVol > 0.05f) ? MusicTrack::RACE :
                         (m_menuMusicVol > 0.05f) ? MusicTrack::MENU : MusicTrack::NONE;
    m_musicCurrentVol = std::max(m_menuMusicVol, m_raceMusicVol);

    // Single-backend music playback guard:
    // - When QAudioSink (m_playbackRunning) is active, renderMixedAudio() is the sole music output;
    //   keep QMediaPlayer and QSoundEffect music loops strictly stopped so tracks NEVER overlap.
    // - When QAudioSink is unavailable, use ONLY QMediaPlayer (never QSoundEffect simultaneously).
    if (m_playbackRunning) {
        if (m_menuMusicPlayer && m_menuMusicPlayer->playbackState() != QMediaPlayer::StoppedState) {
            m_menuMusicPlayer->stop();
        }
        if (m_raceMusicPlayer && m_raceMusicPlayer->playbackState() != QMediaPlayer::StoppedState) {
            m_raceMusicPlayer->stop();
        }
        if (m_sndMenuMusic && m_sndMenuMusic->isPlaying()) m_sndMenuMusic->stop();
        if (m_sndRaceMusic && m_sndRaceMusic->isPlaying()) m_sndRaceMusic->stop();
    } else {
        float effMenuVol = std::clamp(m_masterVolume * m_musicVolume * m_menuMusicVol, 0.0f, 1.0f);
        float effRaceVol = std::clamp(m_masterVolume * m_musicVolume * m_raceMusicVol, 0.0f, 1.0f);

        if (m_menuAudioOut) m_menuAudioOut->setVolume(effMenuVol);
        if (m_raceAudioOut) m_raceAudioOut->setVolume(effRaceVol);

        if (m_menuMusicPlayer) {
            if (effMenuVol > 0.01f) {
                if (m_menuMusicPlayer->playbackState() != QMediaPlayer::PlayingState) {
                    m_menuMusicPlayer->play();
                }
            } else if (m_menuMusicPlayer->playbackState() == QMediaPlayer::PlayingState && effMenuVol <= 0.005f) {
                m_menuMusicPlayer->pause();
            }
        }

        if (m_raceMusicPlayer) {
            if (effRaceVol > 0.01f) {
                if (m_raceMusicPlayer->playbackState() != QMediaPlayer::PlayingState) {
                    m_raceMusicPlayer->play();
                }
            } else if (m_raceMusicPlayer->playbackState() == QMediaPlayer::PlayingState && effRaceVol <= 0.005f) {
                m_raceMusicPlayer->pause();
            }
        }
    }

    // If not in active gameplay or wreck simulation, silence vehicle audio
    if (state != Core::StateType::GAMEPLAY && state != Core::StateType::MULTIPLAYER_RACE &&
        state != Core::StateType::ONLINE_RACE && state != Core::StateType::GAME_OVER) {
        m_tyreRollVolume = 0.0f;
        m_tyreSkidVolume = 0.0f;
        m_windVolume = 0.0f;
        m_engineVolume = 0.0f;
        updateLoopSafe(m_sndTyreRoll.get(), 0.0f, false);
        updateLoopSafe(m_sndTyreSkidAsphalt.get(), 0.0f, false);
        updateLoopSafe(m_sndTyreSkidDirt.get(), 0.0f, false);
        updateLoopSafe(m_sndTyreSkidSand.get(), 0.0f, false);
        updateLoopSafe(m_sndWind.get(), 0.0f, false);
        for (int k = 0; k < ENGINE_TIER_COUNT; ++k) updateLoopSafe(m_sndEngine[k].get(), 0.0f, false);
        return;
    }

    // 3. Dynamic Engine Synthesis
    if (!vehicle.isDriverDown() && vehicle.fuel() > 0.0f) {
        updateEngineRpm(vehicle.getEngineRpm(), vehicle.gasInput(), vehicle.vehicleType());
    } else {
        // Passive coast / cut engine
        updateEngineRpm(1000.0f, 0.0f, vehicle.vehicleType());
        m_engineVolume *= 0.85f;
    }

    // 4. Tyre Rolling Audio
    bool onGround = vehicle.isRearOnGround() || vehicle.isFrontOnGround();
    float speedKmh = vehicle.getSpeedKmh();

    if (onGround) {
        float targetRoll = std::clamp(speedKmh / 50.0f, 0.0f, 1.0f) * 0.55f;
        m_tyreRollVolume += (targetRoll - m_tyreRollVolume) * std::min(1.0f, 12.0f * dt);
    } else {
        m_tyreRollVolume += (0.0f - m_tyreRollVolume) * std::min(1.0f, 18.0f * dt);
    }
    updateLoopSafe(m_sndTyreRoll.get(), m_sfxVolume * m_tyreRollVolume, m_tyreRollVolume > 0.02f);

    // 5. Tyre Skidding & Traction-Loss (only on heavy braking or extreme slip, soft & non-harsh)
    float slip = vehicle.maxSlipSpeed();
    bool hardBrake = (vehicle.brakeInput() > 0.45f && speedKmh > 22.0f);
    m_isSkidding = onGround && (slip > 3.2f || hardBrake);

    float targetSkid = 0.0f;
    if (m_isSkidding) {
        targetSkid = std::clamp((slip - 2.6f) / 4.5f, 0.15f, 0.65f) * 0.55f;
    }
    m_tyreSkidVolume += (targetSkid - m_tyreSkidVolume) * std::min(1.0f, 15.0f * dt);

    // Route to biome material
    bool isRock = (m_currentBiome == "mountain" || m_currentBiome == "volcano");
    bool isSand = (m_currentBiome == "desert" || m_currentBiome == "moon");
    bool isDirt = (!isRock && !isSand);

    updateLoopSafe(m_sndTyreSkidAsphalt.get(), m_sfxVolume * m_tyreSkidVolume, m_isSkidding && isRock);
    updateLoopSafe(m_sndTyreSkidSand.get(), m_sfxVolume * m_tyreSkidVolume, m_isSkidding && isSand);
    updateLoopSafe(m_sndTyreSkidDirt.get(), m_sfxVolume * m_tyreSkidVolume, m_isSkidding && isDirt);

    // 6. Environmental Wind Rush (Silent in lunar vacuum)
    m_isAirborne = vehicle.isAirborne();
    float targetWind = (m_currentBiome == "moon") ? 0.0f :
                       (std::clamp((speedKmh - 25.0f) / 75.0f, 0.0f, 1.0f) * (m_isAirborne ? 0.65f : 0.35f));
    m_windVolume += (targetWind - m_windVolume) * std::min(1.0f, 8.0f * dt);
    updateLoopSafe(m_sndWind.get(), m_sfxVolume * m_windVolume, m_windVolume > 0.02f);

    // 7. Jump Liftoff & Airborne Unweighting
    if (!m_wasAirborne && m_isAirborne) {
        // Transition to airborne
        if (speedKmh > 15.0f) {
            playJumpTakeoff();
        }
    }
    if (m_isAirborne) {
        m_airborneTime += dt;
    }

    // 8. Landing & Suspension Bottom-Out
    if (m_wasAirborne && !m_isAirborne && m_airborneTime > 0.12f) {
        float vy = -vehicle.chassisVel().y;
        float suspV = -std::min(vehicle.rearSuspVel(), vehicle.frontSuspVel());
        float intensity = std::max(vy / 4.0f, suspV / 3.0f);

        if (vy > 4.5f || suspV > 3.0f) {
            playLandingHard(intensity);
        } else if (vy > 0.8f) {
            playLandingSoft(intensity);
        }
        m_airborneTime = 0.0f;
    }
    m_wasAirborne = m_isAirborne;

    // 9. Collision & Impact Evaluation (ignore minor terrain bumps while driving smoothly)
    float impactV = vehicle.lastImpactVelocity();
    if (impactV > 3.2f) {
        if (impactV >= 8.5f || vehicle.isDriverDown()) {
            playCrash();
        } else if (impactV >= 5.2f) {
            playHardImpact((impactV - 3.0f) / 6.0f);
        } else {
            playSoftImpact((impactV - 3.0f) / 4.0f);
        }
    }
}

void SoundManager::renderMixedAudio(int16_t* buffer, int numSamples, int sampleRate) {
    if (!buffer || numSamples <= 0) return;

    std::lock_guard<std::mutex> lock(m_mixMutex);

    // Select biome-appropriate skid sample bank
    const bool isRock = (m_currentBiome == "mountain" || m_currentBiome == "volcano");
    const bool isSand = (m_currentBiome == "desert" || m_currentBiome == "moon");
    const std::vector<int16_t>& skidBank = isRock ? m_bankTyreSkidAsphalt
                                         : (isSand ? m_bankTyreSkidSand : m_bankTyreSkidDirt);

    for (int i = 0; i < numSamples; ++i) {
        float sum = 0.0f;

        // A. Dual-Bus Crossfaded Background Music (clean, prominent headroom)
        if (m_menuMusicVol > 0.002f && !m_bankMenuMusic.empty()) {
            if (m_synthMenuMusicPos < 0 || m_synthMenuMusicPos >= static_cast<int>(m_bankMenuMusic.size())) {
                m_synthMenuMusicPos = 0;
            }
            float s = static_cast<float>(m_bankMenuMusic[m_synthMenuMusicPos]) / 32767.0f;
            sum += s * m_musicVolume * m_menuMusicVol * 0.68f;
            m_synthMenuMusicPos = (m_synthMenuMusicPos + 1) % static_cast<int>(m_bankMenuMusic.size());
        }
        if (m_raceMusicVol > 0.002f && !m_bankRaceMusic.empty()) {
            if (m_synthRaceMusicPos < 0 || m_synthRaceMusicPos >= static_cast<int>(m_bankRaceMusic.size())) {
                m_synthRaceMusicPos = 0;
            }
            float s = static_cast<float>(m_bankRaceMusic[m_synthRaceMusicPos]) / 32767.0f;
            sum += s * m_musicVolume * m_raceMusicVol * 0.68f;
            m_synthRaceMusicPos = (m_synthRaceMusicPos + 1) % static_cast<int>(m_bankRaceMusic.size());
        }

        // B. Warm, Smooth, Pleasant Engine Purr (replaces raspy 44.1kHz buzz loops)
        m_smoothedEnginePitch += (m_enginePitch - m_smoothedEnginePitch) * 0.0018f;
        m_smoothedEngineVol += (m_engineVolume - m_smoothedEngineVol) * 0.0015f;
        if (m_smoothedEngineVol > 0.005f) {
            const bool isElectric = (m_currentVehicleType == Physics::VehicleType::ELECTRIC_OFFROADER);
            float baseFreq = isElectric ? (115.0f + 95.0f * m_smoothedEnginePitch)
                                        : (42.0f + 38.0f * m_smoothedEnginePitch);
            m_synthEnginePhase += (baseFreq / static_cast<float>(sampleRate));
            if (m_synthEnginePhase >= 1.0f) m_synthEnginePhase -= 1.0f;

            const float twoPi = 2.0f * static_cast<float>(M_PI);
            float rawPurr = 0.0f;
            if (isElectric) {
                // Silky futuristic EV hum (pure sine + gentle fifth shimmer)
                rawPurr = std::sin(twoPi * m_synthEnginePhase) * 0.72f
                        + std::sin(twoPi * 1.5f * m_synthEnginePhase) * 0.22f;
            } else {
                // Warm mellow 4-stroke purr (fundamental + soft octave + subtle 3rd)
                rawPurr = std::sin(twoPi * m_synthEnginePhase) * 0.62f
                        + std::sin(twoPi * 2.0f * m_synthEnginePhase) * 0.28f
                        + std::sin(twoPi * 3.0f * m_synthEnginePhase) * (0.06f + 0.06f * m_engineThrottle);
            }
            // Cascaded 2-pole warm low-pass filter so there is zero harshness or buzz
            float lpAlpha = isElectric ? 0.14f : (0.09f + 0.06f * m_engineThrottle);
            m_engineLpState += lpAlpha * (rawPurr - m_engineLpState);
            m_engineLpState2 += lpAlpha * (m_engineLpState - m_engineLpState2);
            sum += m_engineLpState2 * m_sfxVolume * m_smoothedEngineVol * 0.15f;
        }

        // C. Soft Low-Passed Road Hum (gentle tyre roll, zero static)
        if (m_tyreRollVolume > 0.01f && !m_bankTyreRoll.empty()) {
            size_t pos = m_synthTyreRollPos % m_bankTyreRoll.size();
            float s = static_cast<float>(m_bankTyreRoll[pos]) / 32767.0f;
            m_synthTyreRollPos = (pos + 1) % m_bankTyreRoll.size();
            m_tyreLpState += 0.08f * (s - m_tyreLpState);
            sum += m_tyreLpState * m_sfxVolume * m_tyreRollVolume * 0.08f;
        }

        // D. Soft Muffled Tire Brush on Heavy Brake/Drift (heavily low-passed, zero screech)
        if (m_tyreSkidVolume > 0.01f && !skidBank.empty()) {
            size_t pos = m_synthSkidPos % skidBank.size();
            float s = static_cast<float>(skidBank[pos]) / 32767.0f;
            m_synthSkidPos = (pos + 1) % skidBank.size();
            m_skidLpState += 0.07f * (s - m_skidLpState);
            sum += m_skidLpState * m_sfxVolume * m_tyreSkidVolume * 0.10f;
        }

        // E. Gentle Atmospheric Breeze (soft low-passed wind)
        if (m_windVolume > 0.01f && !m_bankWind.empty()) {
            size_t pos = m_synthWindPos % m_bankWind.size();
            float s = static_cast<float>(m_bankWind[pos]) / 32767.0f;
            m_synthWindPos = (pos + 1) % m_bankWind.size();
            m_windLpState += 0.10f * (s - m_windLpState);
            sum += m_windLpState * m_sfxVolume * m_windVolume * 0.10f;
        }

        // F. Event One-Shots (polyphonic software mixing)
        for (auto it = m_oneShots.begin(); it != m_oneShots.end(); ) {
            if (!it->bank || it->pos >= static_cast<int>(it->bank->size())) {
                it = m_oneShots.erase(it);
            } else {
                float s = static_cast<float>((*it->bank)[it->pos]) / 32767.0f;
                sum += s * m_sfxVolume * it->volume * 0.55f;
                it->pos++;
                ++it;
            }
        }

        // Master Volume Scaling & Warm Anti-Clipping Soft Limiter
        float masterScaled = sum * m_masterVolume;
        float limited = std::tanh(masterScaled * 0.90f);
        buffer[i] = static_cast<int16_t>(limited * 31500.0f);
    }
}

bool SoundManager::exportMixedAudioWav(const std::string& filePath, float durationSeconds, int sampleRate) {
    int totalSamples = static_cast<int>(durationSeconds * sampleRate);
    if (totalSamples <= 0) return false;
    std::vector<int16_t> buffer(totalSamples, 0);
    renderMixedAudio(buffer.data(), totalSamples, sampleRate);
    writeWavFile(QString::fromStdString(filePath), buffer, sampleRate);
    return true;
}

} // namespace Audio
