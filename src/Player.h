#pragma once

#include "Assets.h"
#include "Entity.h"
#include "HeroAbility.h"
#include "Input.h"

#include <vector>

namespace radiance
{
    enum class AttackDirection { Horizontal, Up, Down };

    class Player final : public Entity
    {
    public:
        Player();

        void Reset();
        void HandleInput(const Input& input);
        void Update(float deltaTime) override;
        void Draw() const override;
        RectF Bounds() const override;

        void SetPlatforms(const std::vector<RectF>* platforms) { platforms_ = platforms; }
        void SetHorizontalBounds(float left, float right) { worldLeft_ = left; worldRight_ = right; }
        void PlaceOnPlatform(const RectF& platform, float protectionSeconds = 1.0f);
        bool TakeDamage(int amount, const Vec2& source);

        bool IsAttacking() const { return attackTimer_ > 0.06f; }
        RectF AttackBounds() const;
        unsigned int AttackSerial() const { return attackSerial_; }
        AttackDirection CurrentAttackDirection() const { return attackDirection_; }
        void BounceFromDownStrike();
        void RecoilFromNailHit();
        int Health() const { return health_; }
        int MaxHealth() const { return maxHealth_; }
        float InvincibleTime() const { return invincibleTimer_; }
        bool HasAbilityRequest() const { return pendingAbility_.type != HeroAbilityType::None; }
        HeroAbilityRequest ConsumeAbilityRequest();
        void GainSoul(int amount) { soul_ = std::min(maxSoul_, soul_ + amount); }
        int Soul() const { return soul_; }
        int MaxSoul() const { return maxSoul_; }
        bool DebugInvincible() const { return debugInvincible_; }

    private:
        void ResolvePlatforms(const Vec2& previousPosition);
        void QueueAbility(HeroAbilityType type, float animationDuration);

        Vec2 velocity_{};
        const std::vector<RectF>* platforms_ = nullptr;
        AnimationClip idleAnimation_;
        AnimationClip runAnimation_;
        AnimationClip airborneAnimation_;
        AnimationClip fallAnimation_;
        AnimationClip dashAnimation_;
        AnimationClip attackAnimation_;
        AnimationClip alternateAttackAnimation_;
        AnimationClip upAttackAnimation_;
        AnimationClip downAttackAnimation_;
        AnimationClip attackEffectAnimation_;
        AnimationClip alternateAttackEffectAnimation_;
        AnimationClip upAttackEffectAnimation_;
        AnimationClip downAttackEffectAnimation_;
        AnimationClip dashEffectAnimation_;
        AnimationClip landAnimation_;
        AnimationClip wallJumpPuffAnimation_;
        AnimationClip doubleJumpAnimation_;
        AnimationClip wallSlideAnimation_;
        AnimationClip wallJumpAnimation_;
        AnimationClip recoilAnimation_;
        AnimationClip deathAnimation_;
        AnimationClip shadowDashAnimation_;
        AnimationClip shadowDashBurstAnimation_;
        AnimationClip doubleJumpWingsAnimation_;
        AnimationClip superDashChargeAnimation_;
        AnimationClip superDashAnimation_;
        AnimationClip superDashTrailAnimation_;
        AnimationClip spellCastAnimation_;
        AnimationClip screamAnimation_;
        AnimationClip quakeFallAnimation_;
        AnimationClip greatSlashAnimation_;
        AnimationClip cycloneAnimation_;
        AnimationClip dashSlashAnimation_;
        Texture focusGlowTexture_;

        int maxHealth_ = 9;
        int health_ = 9;
        int facing_ = 1;
        float moveAxis_ = 0.0f;
        bool grounded_ = false;
        bool jumpRequested_ = false;
        bool dashRequested_ = false;
        bool attackRequested_ = false;
        bool spellRequested_ = false;
        bool attackHeld_ = false;
        bool attackReleased_ = false;
        bool superDashHeld_ = false;
        bool superDashReleased_ = false;
        bool focusHeld_ = false;
        bool focusChanneling_ = false;
        bool upHeld_ = false;
        bool downHeld_ = false;
        bool doubleJumpAvailable_ = true;
        bool wallSliding_ = false;
        int wallSide_ = 0;
        AttackDirection attackDirection_ = AttackDirection::Horizontal;

        float dashTimer_ = 0.0f;
        float dashCooldown_ = 0.0f;
        float attackTimer_ = 0.0f;
        float attackCooldown_ = 0.0f;
        float invincibleTimer_ = 0.0f;
        float hurtFlashTimer_ = 0.0f;
        float deathTimer_ = 0.0f;
        float nailChargeTimer_ = 0.0f;
        float abilityAnimationTimer_ = 0.0f;
        float shadowDashCooldown_ = 0.0f;
        float superDashChargeTimer_ = 0.0f;
        float superDashTimer_ = 0.0f;
        float dashSlashWindowTimer_ = 0.0f;
        float spellInvincibleTimer_ = 0.0f;
        float landEffectTimer_ = 0.0f;
        float wallPuffTimer_ = 0.0f;
        float focusTimer_ = 0.0f;
        float focusPulseTimer_ = 0.0f;
        unsigned int attackSerial_ = 0;
        unsigned int abilitySerial_ = 0x10000u;
        int maxSoul_ = 99;
        int soul_ = 99;
        bool shadowDashActive_ = false;
        bool debugInvincible_ = false;
        HeroAbilityType activeAbility_ = HeroAbilityType::None;
        HeroAbilityRequest pendingAbility_{};
        Vec2 lastSafePosition_{};
        float worldLeft_ = ArenaLeft;
        float worldRight_ = ArenaRight;
    };
}
