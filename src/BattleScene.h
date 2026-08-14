#pragma once

#include "Audio.h"
#include "Hazard.h"
#include "HeroAbility.h"
#include "Input.h"
#include "Player.h"
#include "ParticleSystem.h"
#include "RadianceBoss.h"

#include <memory>
#include <vector>

namespace radiance
{
    enum class BattleState { Playing, Victory, Defeat };

    struct PendingAttack
    {
        AttackPattern pattern = AttackPattern::EyeBeams;
        float delay = 0.0f;
        int variant = 0;
    };

    class BattleScene final
    {
    public:
        BattleScene();
        void Reset();
        void Update(float deltaTime, const Input& input);
        void Draw() const;
        BattleState State() const { return state_; }

    private:
        void ConfigurePlatforms(BossPhase phase);
        void ScheduleAttack(AttackPattern pattern);
        void ExecuteAttack(AttackPattern pattern, int variant);
        void SpawnNailComb(AttackPattern direction, bool arenaTwo);
        void SpawnEyeBurst(int burstIndex);
        void SpawnNailFan();
        void SpawnOrbs();
        void UpdateCombat();
        void DrawBackground() const;
        void DrawPlatforms() const;
        void DrawHud() const;
        void DrawResultOverlay() const;
        void EnterResult(BattleState result);
        void StartShake(float duration, float intensity);
        void UpdateCamera(float deltaTime);

        Player player_;
        RadianceBoss boss_;
        AudioManager audio_;
        ParticleSystem particles_;
        std::vector<RectF> platforms_;
        std::vector<std::unique_ptr<Hazard>> hazards_;
        std::vector<std::unique_ptr<RangeAttackVisual>> rangeVisuals_;
        std::vector<std::unique_ptr<HeroAbilityEffect>> heroAbilities_;
        std::vector<PendingAttack> pendingAttacks_;
        Texture swordTexture_;
        Texture beamTexture_;
        Texture orbTexture_;
        Texture sunDialTexture_;
        Texture maskTexture_;
        Texture platformWideTexture_;
        Texture platformSmallTexture_;
        Texture platformThickTexture_;
        Texture spikeTexture_;
        Texture cloudTexture_;
        Texture arenaTopTexture_;
        Texture arenaLeftTexture_;
        Texture arenaRightTexture_;
        Texture screenFlashTexture_;
        Texture resultDimTexture_;
        Texture resultGlowTexture_;
        Texture resultDeathBurstTexture_;
        BossPhase configuredPhase_ = BossPhase::ArenaOne;
        BattleState state_ = BattleState::Playing;
        float elapsed_ = 0.0f;
        float spikeWaveTimer_ = 2.0f;
        float hitStopTimer_ = 0.0f;
        float cameraShakeTimer_ = 0.0f;
        float cameraShakeIntensity_ = 0.0f;
        float screenFlashTimer_ = 0.0f;
        float resultTimer_ = 0.0f;
        Vec2 cameraOffset_{};
        Vec2 cameraCenter_{ WindowWidth * 0.5f, WindowHeight * 0.5f };
        Vec2 cameraShakeOffset_{};
        unsigned int lastAttackSoundSerial_ = 0;
        bool spikeFromLeft_ = true;
        AttackPattern lastExecutedPattern_ = AttackPattern::EyeBeams;
    };
}
