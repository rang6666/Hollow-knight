#pragma once

#include <Windows.h>
#include <mmsystem.h>
#include <string>
#include <vector>

namespace radiance
{
    enum class AudioCue
    {
        Teleport,
        SwordShoot,
        SwordCircle,
        LaserPrepare,
        LightWall,
        ScreamShort,
        ScreamLong,
        PlayerSlash,
        PlayerHit,
        BossHit
    };

    class AudioManager final
    {
    public:
        AudioManager() = default;
        ~AudioManager();
        void PlayMusic();
        void StopMusic();
        void Update(float deltaTime);
        void Play(AudioCue cue) const;
        bool MusicPlaying() const;
        const std::wstring& MusicError() const { return musicError_; }

    private:
        bool musicOpen_ = false;
        std::wstring musicError_;
        HWAVEOUT musicDevice_ = nullptr;
        WAVEHDR musicHeader_{};
        std::vector<char> musicPcm_;
    };
}
