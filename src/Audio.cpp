#include "Audio.h"

#include "Assets.h"

#include <Windows.h>
#include <mmsystem.h>

#include <cstring>
#include <filesystem>
#include <fstream>

#pragma comment(lib, "Winmm.lib")

namespace radiance
{
    AudioManager::~AudioManager() { StopMusic(); }

    void AudioManager::PlayMusic()
    {
        StopMusic();
        musicError_.clear();
        const std::wstring path = ResolveAssetPath(L"bgm.wav");
        std::ifstream stream(std::filesystem::path(path), std::ios::binary);
        if (!stream)
        {
            musicError_ = L"找不到 bgm.wav";
            return;
        }
        stream.seekg(0, std::ios::end);
        const std::streamoff fileSize = stream.tellg();
        stream.seekg(0, std::ios::beg);
        if (fileSize < 44) { musicError_ = L"BGM WAV 文件损坏"; return; }
        std::vector<char> waveFile(static_cast<size_t>(fileSize));
        if (!stream.read(waveFile.data(), fileSize)) { musicError_ = L"无法读取 BGM"; return; }

        if (std::memcmp(waveFile.data(), "RIFF", 4) != 0 ||
            std::memcmp(waveFile.data() + 8, "WAVE", 4) != 0)
        {
            musicError_ = L"BGM 不是 PCM WAV";
            return;
        }
        WAVEFORMATEX format{};
        const char* pcmData = nullptr;
        DWORD pcmSize = 0;
        bool hasFormat = false;
        size_t offset = 12;
        while (offset + 8 <= waveFile.size())
        {
            DWORD chunkSize = 0;
            std::memcpy(&chunkSize, waveFile.data() + offset + 4, sizeof(chunkSize));
            const size_t payload = offset + 8;
            if (payload + chunkSize > waveFile.size()) break;
            if (std::memcmp(waveFile.data() + offset, "fmt ", 4) == 0 && chunkSize >= 16)
            {
                std::memcpy(&format, waveFile.data() + payload,
                    std::min<size_t>(chunkSize, sizeof(WAVEFORMATEX)));
                hasFormat = true;
            }
            else if (std::memcmp(waveFile.data() + offset, "data", 4) == 0)
            {
                pcmData = waveFile.data() + payload;
                pcmSize = chunkSize;
            }
            offset = payload + ((static_cast<size_t>(chunkSize) + 1u) & ~size_t{ 1u });
        }
        if (!hasFormat || !pcmData || pcmSize == 0 || format.wFormatTag != WAVE_FORMAT_PCM)
        {
            musicError_ = L"BGM 缺少有效 PCM 数据";
            return;
        }
        musicPcm_.assign(pcmData, pcmData + pcmSize);
        MMRESULT result = waveOutOpen(&musicDevice_, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL);
        auto setWaveError = [this](MMRESULT error)
        {
            wchar_t message[256]{};
            if (waveOutGetErrorTextW(error, message, static_cast<UINT>(sizeof(message) / sizeof(message[0]))) == MMSYSERR_NOERROR)
                musicError_ = message;
            else musicError_ = L"waveOut error " + std::to_wstring(error);
        };
        if (result != MMSYSERR_NOERROR) { setWaveError(result); musicDevice_ = nullptr; musicPcm_.clear(); return; }

        musicHeader_ = {};
        musicHeader_.lpData = musicPcm_.data();
        musicHeader_.dwBufferLength = static_cast<DWORD>(musicPcm_.size());
        musicHeader_.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
        musicHeader_.dwLoops = 0xFFFFFFFFu;
        result = waveOutPrepareHeader(musicDevice_, &musicHeader_, sizeof(musicHeader_));
        if (result == MMSYSERR_NOERROR) result = waveOutWrite(musicDevice_, &musicHeader_, sizeof(musicHeader_));
        if (result != MMSYSERR_NOERROR)
        {
            setWaveError(result);
            waveOutReset(musicDevice_);
            if (musicHeader_.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(musicDevice_, &musicHeader_, sizeof(musicHeader_));
            waveOutClose(musicDevice_);
            musicDevice_ = nullptr;
            musicPcm_.clear();
            return;
        }
        waveOutSetVolume(musicDevice_, 0xFFFFFFFFu);
        musicOpen_ = true;
    }

    bool AudioManager::MusicPlaying() const
    {
        return musicOpen_ && musicDevice_ != nullptr && (musicHeader_.dwFlags & WHDR_INQUEUE) != 0;
    }

    void AudioManager::Update(float)
    {
        if (!musicOpen_ || !musicDevice_ || (musicHeader_.dwFlags & WHDR_INQUEUE)) return;

        // Some waveOut drivers finish a very large loop count instead of treating
        // it as endless. Requeue the prepared PCM buffer so long battles keep BGM.
        musicHeader_.dwFlags &= ~WHDR_DONE;
        const MMRESULT result = waveOutWrite(musicDevice_, &musicHeader_, sizeof(musicHeader_));
        if (result != MMSYSERR_NOERROR)
        {
            wchar_t message[256]{};
            if (waveOutGetErrorTextW(result, message,
                static_cast<UINT>(sizeof(message) / sizeof(message[0]))) == MMSYSERR_NOERROR)
                musicError_ = message;
            else musicError_ = L"waveOut error " + std::to_wstring(result);
        }
    }

    void AudioManager::StopMusic()
    {
        if (!musicOpen_) return;
        waveOutReset(musicDevice_);
        if (musicHeader_.dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(musicDevice_, &musicHeader_, sizeof(musicHeader_));
        waveOutClose(musicDevice_);
        musicDevice_ = nullptr;
        musicHeader_ = {};
        musicPcm_.clear();
        musicOpen_ = false;
    }

    void AudioManager::Play(AudioCue cue) const
    {
        const wchar_t* relative = L"";
        switch (cue)
        {
        case AudioCue::Teleport: relative = L"assets/audio/radiance_teleport.wav"; break;
        case AudioCue::SwordShoot: relative = L"assets/audio/radiance_sword_shoot.wav"; break;
        case AudioCue::SwordCircle: relative = L"assets/audio/radiance_sword_create_circular.wav"; break;
        case AudioCue::LaserPrepare: relative = L"assets/audio/radiance_laser_prepare.wav"; break;
        case AudioCue::LightWall: relative = L"assets/audio/radiance_big_vertical_laser_sweep_loop.wav"; break;
        case AudioCue::ScreamShort: relative = L"assets/audio/radiance_scream_short.wav"; break;
        case AudioCue::ScreamLong: relative = L"assets/audio/radiance_scream_long.wav"; break;
        case AudioCue::PlayerSlash: relative = L"assets/audio/hero_nail_slash.wav"; break;
        case AudioCue::PlayerHit: relative = L"assets/audio/hero_damage.wav"; break;
        case AudioCue::BossHit: relative = L"assets/audio/radiance_hurt_from_slash.wav"; break;
        }
        const std::wstring path = ResolveAssetPath(relative);
        PlaySoundW(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
    }
}
