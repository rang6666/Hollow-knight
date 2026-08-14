#pragma once

#include "Assets.h"
#include "Entity.h"

namespace radiance
{
    // Normal Radiance, Dream_Final_Boss/level407 phase thresholds.
    enum class BossPhase
    {
        ArenaOne = 1,
        SpikeWaves,
        Rage,
        ArenaTwo,
        Ascend,
        Finale
    };

    enum class AttackPattern
    {
        NailSweepRight,
        NailSweepLeft,
        NailSweepTop,
        EyeBeams,
        BeamSweepLeft,
        BeamSweepRight,
        NailFan,
        Orbs,
        SpikeWave,
        AscendBeam
    };

    enum class BossAnimationState
    {
        SunAntic,
        Idle,
        Antic,
        Cast,
        Recover,
        TeleOut,
        TeleIn,
        Stun,
        StunRise,
        Death
    };

    class RadianceBoss final : public Entity
    {
    public:
        RadianceBoss();

        void Reset();
        void Update(float deltaTime) override;
        void Draw() const override;
        RectF Bounds() const override;
        bool AttackIntersects(const RectF& attackBounds) const;

        bool TakeDamage(int amount, unsigned int attackSerial, const Vec2& source);
        bool HasAttackRequest() const { return attackRequested_; }
        AttackPattern ConsumeAttackRequest();

        int Health() const { return health_; }
        int MaxHealth() const { return maxHealth_; }
        BossPhase Phase() const { return phase_; }
        bool IsTransitioning() const { return transitionTimer_ > 0.0f; }
#ifdef _DEBUG
        void DebugAdvancePhase();
#endif

    private:
        void UpdatePhase();
        void QueueNextAttack();
        AttackPattern PickWeightedAttack() const;
        float PatternDuration(AttackPattern pattern) const;
        void PlayAnimation(BossAnimationState state, float duration);
        void AdvanceAnimationState();
        void SelectOriginalTeleportDestination();
        AnimationClip* CurrentClip();
        const AnimationClip* CurrentClip() const;
        Vec2 CurrentDrawOffset() const;

        AnimationClip sunAnticAnimation_;
        AnimationClip idleAnimation_;
        AnimationClip anticAnimation_;
        AnimationClip castAnimation_;
        AnimationClip recoverAnimation_;
        AnimationClip teleOutAnimation_;
        AnimationClip teleInAnimation_;
        AnimationClip stunAnimation_;
        AnimationClip stunRiseAnimation_;
        AnimationClip deathAnimation_;

        const int maxHealth_ = 3000;
        int health_ = 3000;
        BossPhase phase_ = BossPhase::ArenaOne;
        BossAnimationState animationState_ = BossAnimationState::SunAntic;
        AttackPattern nextPattern_ = AttackPattern::EyeBeams;
        AttackPattern previousPattern_ = AttackPattern::AscendBeam;
        bool attackRequested_ = false;
        bool attackQueued_ = false;
        bool teleportPending_ = false;
        unsigned int lastHitAttackSerial_ = 0;
        float elapsed_ = 0.0f;
        float attackCooldown_ = 2.0f;
        float moveTimer_ = 0.0f;
        float animationTimer_ = 0.0f;
        float transitionTimer_ = 0.0f;
        float targetX_ = 900.0f;
        float targetY_ = 330.0f;
        float hitFlashTimer_ = 0.0f;
        float deathTimer_ = 0.0f;
        unsigned int arenaTwoTeleportIndex_ = 10;
#ifdef _DEBUG
        unsigned int debugDamageSerial_ = 0xF0000000u;
#endif
        Vec2 hitRecoil_{};
    };
}
