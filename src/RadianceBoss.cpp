#include "RadianceBoss.h"

#include <array>
#include <limits>

namespace radiance
{
    namespace
    {
        // The extracted frames use different canvases to retain the original tk2d
        // pivot and effect extents. One uniform scale must be used for every clip;
        // resizing each state independently distorts Radiance between actions.
        // Slightly larger than the former 1/3 projection. The same factor is
        // shared by every animation, pivot offset and collider conversion.
        constexpr float RadianceSpriteScale = 0.37f;
        constexpr int ScaledCanvas(int sourcePixels)
        {
            return static_cast<int>(sourcePixels * RadianceSpriteScale + 0.5f);
        }

        // level407/Control coordinates. The two arenas have different camera
        // locks, so each has its own world-to-1280x720 viewport projection.
        constexpr float ArenaOneCenterX = 60.80f;
        constexpr float ArenaOneCenterY = 28.085f;
        constexpr float ArenaOnePixelsPerUnit = 34.61f;
        constexpr float ArenaTwoCenterX = 60.24f;
        constexpr float ArenaTwoCenterY = 43.35f;
        constexpr float ArenaTwoPixelsPerUnit = 28.04f;

        Vec2 ArenaOneToScreen(float worldX, float worldY)
        {
            return { 640.0f + (worldX - ArenaOneCenterX) * ArenaOnePixelsPerUnit,
                325.0f - (worldY - ArenaOneCenterY) * ArenaOnePixelsPerUnit };
        }

        Vec2 ArenaTwoToScreen(float worldX, float worldY)
        {
            return { 640.0f + (worldX - ArenaTwoCenterX) * ArenaTwoPixelsPerUnit,
                350.0f - (worldY - ArenaTwoCenterY) * ArenaTwoPixelsPerUnit };
        }

        constexpr std::array<Vec2, 10> ArenaTwoTeleportWorld = { {
            { 60.00f, 37.00f }, { 66.75f, 41.60f }, { 79.50f, 40.50f },
            { 72.80f, 49.50f }, { 66.60f, 49.50f }, { 59.90f, 49.70f },
            { 54.10f, 39.50f }, { 52.70f, 47.50f }, { 46.70f, 47.90f },
            { 40.98f, 41.00f }
        } };

        constexpr std::array<Vec2, 6> RadianceColliderWorld = { {
            { -2.7019768f, 2.8848877f }, { -0.23085785f, 3.4444180f },
            { 2.4501190f, 2.8685837f }, { 1.6260300f, 0.3754158f },
            { -0.25818634f, -0.9131470f }, { -2.1789131f, 0.45595932f }
        } };

        template <size_t PolygonSize>
        bool OverlapsOnAxis(const std::array<Vec2, PolygonSize>& polygon,
            const std::array<Vec2, 4>& rectangle, const Vec2& axis)
        {
            float polygonMin = std::numeric_limits<float>::max();
            float polygonMax = std::numeric_limits<float>::lowest();
            float rectangleMin = std::numeric_limits<float>::max();
            float rectangleMax = std::numeric_limits<float>::lowest();
            for (const Vec2& point : polygon)
            {
                const float projection = point.x * axis.x + point.y * axis.y;
                polygonMin = std::min(polygonMin, projection);
                polygonMax = std::max(polygonMax, projection);
            }
            for (const Vec2& point : rectangle)
            {
                const float projection = point.x * axis.x + point.y * axis.y;
                rectangleMin = std::min(rectangleMin, projection);
                rectangleMax = std::max(rectangleMax, projection);
            }
            return polygonMin <= rectangleMax && polygonMax >= rectangleMin;
        }

        struct WeightedPattern
        {
            AttackPattern pattern;
            float weight;
        };

        constexpr std::array<WeightedPattern, 8> ArenaOnePool = { {
            { AttackPattern::NailSweepRight, 0.50f },
            { AttackPattern::NailSweepLeft, 0.50f },
            { AttackPattern::NailSweepTop, 0.75f },
            { AttackPattern::EyeBeams, 1.00f },
            { AttackPattern::BeamSweepLeft, 0.75f },
            { AttackPattern::BeamSweepRight, 0.75f },
            { AttackPattern::NailFan, 1.00f },
            { AttackPattern::Orbs, 1.00f }
        } };

        constexpr std::array<WeightedPattern, 6> ArenaTwoPool = { {
            { AttackPattern::NailSweepRight, 0.50f },
            { AttackPattern::NailFan, 1.00f },
            { AttackPattern::Orbs, 1.00f },
            { AttackPattern::EyeBeams, 1.00f },
            { AttackPattern::BeamSweepLeft, 0.75f },
            { AttackPattern::BeamSweepRight, 0.75f }
        } };
    }

    RadianceBoss::RadianceBoss()
    {
        sunAnticAnimation_.LoadSequence(L"assets/boss/animations/sun_antic", 32, ScaledCanvas(254), ScaledCanvas(198), 12.0f, false);
        idleAnimation_.LoadSequence(L"assets/boss/animations/idle", 9, ScaledCanvas(841), ScaledCanvas(617), 12.0f);
        anticAnimation_.LoadSequence(L"assets/boss/animations/antic", 4, ScaledCanvas(691), ScaledCanvas(595), 12.0f, false);
        castAnimation_.LoadSequence(L"assets/boss/animations/cast", 5, ScaledCanvas(877), ScaledCanvas(649), 12.0f, false);
        recoverAnimation_.LoadSequence(L"assets/boss/animations/recover", 13, ScaledCanvas(841), ScaledCanvas(617), 12.0f, false);
        teleOutAnimation_.LoadSequence(L"assets/boss/animations/tele_out", 5, ScaledCanvas(1080), ScaledCanvas(1104), 15.0f, false);
        teleInAnimation_.LoadSequence(L"assets/boss/animations/tele_in", 5, ScaledCanvas(1080), ScaledCanvas(1104), 15.0f, false);
        stunAnimation_.LoadSequence(L"assets/boss/animations/stun", 10, ScaledCanvas(1039), ScaledCanvas(955), 12.0f, false);
        stunRiseAnimation_.LoadSequence(L"assets/boss/animations/stun_rise", 5, ScaledCanvas(1039), ScaledCanvas(955), 12.0f, false);
        deathAnimation_.LoadSequence(L"assets/boss/animations/death", 3, ScaledCanvas(847), ScaledCanvas(796), 12.0f, false);
        Reset();
    }

    void RadianceBoss::Reset()
    {
        // Original First Tele destination: (60.63, 27.0, 0.006).
        position_ = ArenaOneToScreen(60.63f, 27.0f);
        targetX_ = position_.x;
        targetY_ = position_.y;
        health_ = maxHealth_;
        phase_ = BossPhase::ArenaOne;
        animationState_ = BossAnimationState::SunAntic;
        nextPattern_ = AttackPattern::EyeBeams;
        previousPattern_ = AttackPattern::AscendBeam;
        attackRequested_ = attackQueued_ = teleportPending_ = false;
        lastHitAttackSerial_ = 0;
        elapsed_ = 0.0f;
        attackCooldown_ = 1.8f;
        moveTimer_ = 3.0f;
        animationTimer_ = sunAnticAnimation_.Duration();
        transitionTimer_ = 1.25f;
        hitFlashTimer_ = deathTimer_ = 0.0f;
        arenaTwoTeleportIndex_ = static_cast<unsigned int>(ArenaTwoTeleportWorld.size());
        hitRecoil_ = {};
        sunAnticAnimation_.Reset();
        alive_ = true;
    }

    void RadianceBoss::Update(float deltaTime)
    {
        elapsed_ += deltaTime;
        hitFlashTimer_ = std::max(0.0f, hitFlashTimer_ - deltaTime);
        hitRecoil_ *= std::max(0.0f, 1.0f - deltaTime * 18.0f);
        transitionTimer_ = std::max(0.0f, transitionTimer_ - deltaTime);
        if (!alive_)
        {
            deathTimer_ += deltaTime;
            deathAnimation_.Update(deltaTime);
            return;
        }

        if (AnimationClip* clip = CurrentClip()) clip->Update(deltaTime);
        if (animationState_ != BossAnimationState::Idle)
        {
            animationTimer_ -= deltaTime;
            if (animationTimer_ <= 0.0f) AdvanceAnimationState();
        }

        // The extracted idle frames already contain Radiance's hovering motion.
        // Adding a sine transform here would double that motion and is non-original.
        if (!teleportPending_) position_.y = targetY_;

        if (transitionTimer_ > 0.0f) return;
        attackCooldown_ -= deltaTime;
        moveTimer_ -= deltaTime;
        if (animationState_ == BossAnimationState::Idle && !attackRequested_ && !attackQueued_)
        {
            if (attackCooldown_ <= 0.0f) QueueNextAttack();
            else if (moveTimer_ <= 0.0f && phase_ != BossPhase::Rage && phase_ != BossPhase::Ascend)
            {
                SelectOriginalTeleportDestination();
                teleportPending_ = true;
                PlayAnimation(BossAnimationState::TeleOut, teleOutAnimation_.Duration());
                moveTimer_ = RandomFloat(3.0f, 4.2f);
            }
        }
    }

    void RadianceBoss::SelectOriginalTeleportDestination()
    {
        if (phase_ == BossPhase::ArenaTwo)
        {
            // The original FSM selects from these ten named Tele states. Cycle
            // from a random starting point so every destination remains reachable.
            if (arenaTwoTeleportIndex_ >= ArenaTwoTeleportWorld.size())
                arenaTwoTeleportIndex_ = static_cast<unsigned int>(RandomFloat(0.0f, 9.999f));
            else
                arenaTwoTeleportIndex_ = (arenaTwoTeleportIndex_ + 3u) % ArenaTwoTeleportWorld.size();
            const Vec2 world = ArenaTwoTeleportWorld[arenaTwoTeleportIndex_];
            const Vec2 screen = ArenaTwoToScreen(world.x, world.y);
            targetX_ = screen.x;
            targetY_ = screen.y;
            return;
        }

        if (phase_ == BossPhase::Rage)
        {
            const Vec2 screen = ArenaOneToScreen(60.63f, 28.30f);
            targetX_ = screen.x;
            targetY_ = screen.y;
            return;
        }

        // level407 Set Dest: x [49.82, 71.78], y [27, 29.17], reject a
        // destination whose horizontal difference from Self X is within +/-5.
        float worldX = ArenaOneCenterX;
        for (int attempt = 0; attempt < 16; ++attempt)
        {
            worldX = RandomFloat(49.82f, 71.78f);
            const float selfWorldX = ArenaOneCenterX + (position_.x - 640.0f) / ArenaOnePixelsPerUnit;
            if (std::abs(worldX - selfWorldX) > 5.0f) break;
        }
        const Vec2 screen = ArenaOneToScreen(worldX, RandomFloat(27.0f, 29.17f));
        targetX_ = screen.x;
        targetY_ = screen.y;
    }

    void RadianceBoss::QueueNextAttack()
    {
        nextPattern_ = phase_ == BossPhase::Rage ? AttackPattern::NailSweepTop :
            (phase_ == BossPhase::Ascend ? AttackPattern::AscendBeam : PickWeightedAttack());
        previousPattern_ = nextPattern_;
        attackQueued_ = true;
        PlayAnimation(BossAnimationState::Antic, anticAnimation_.Duration());
        attackCooldown_ = PatternDuration(nextPattern_) +
            (phase_ == BossPhase::ArenaTwo ? 1.0f : (phase_ == BossPhase::Ascend ? 0.3f : 0.5f));
    }

    AttackPattern RadianceBoss::PickWeightedAttack() const
    {
        const bool arenaTwo = phase_ == BossPhase::ArenaTwo;
        float total = 0.0f;
        if (arenaTwo)
        {
            for (const auto& candidate : ArenaTwoPool) if (candidate.pattern != previousPattern_) total += candidate.weight;
        }
        else
        {
            for (const auto& candidate : ArenaOnePool) if (candidate.pattern != previousPattern_) total += candidate.weight;
        }
        float pick = RandomFloat(0.0f, total);
        if (arenaTwo)
        {
            for (const auto& item : ArenaTwoPool)
                if (item.pattern != previousPattern_ && (pick -= item.weight) <= 0.0f) return item.pattern;
        }
        else
        {
            for (const auto& item : ArenaOnePool)
                if (item.pattern != previousPattern_ && (pick -= item.weight) <= 0.0f) return item.pattern;
        }
        return AttackPattern::EyeBeams;
    }

    float RadianceBoss::PatternDuration(AttackPattern pattern) const
    {
        switch (pattern)
        {
        case AttackPattern::NailSweepTop:
            if (phase_ == BossPhase::Rage) return 0.45f;
            return phase_ == BossPhase::ArenaTwo ? 3.0f : 6.0f;
        case AttackPattern::NailSweepLeft:
        case AttackPattern::NailSweepRight: return phase_ == BossPhase::ArenaTwo ? 4.0f : 7.0f;
        case AttackPattern::EyeBeams: return phase_ == BossPhase::ArenaTwo ? 3.5f : 4.0f;
        case AttackPattern::BeamSweepLeft:
        case AttackPattern::BeamSweepRight: return 3.2f;
        case AttackPattern::NailFan: return 2.5f;
        case AttackPattern::Orbs: return 5.25f;
        case AttackPattern::AscendBeam: return 1.75f;
        default: return 2.0f;
        }
    }

    void RadianceBoss::UpdatePhase()
    {
        BossPhase newPhase = BossPhase::ArenaOne;
        if (health_ <= 1300) newPhase = BossPhase::Ascend;
        else if (health_ <= 2000) newPhase = BossPhase::ArenaTwo;
        else if (health_ <= 2250) newPhase = BossPhase::Rage;
        else if (health_ <= 2650) newPhase = BossPhase::SpikeWaves;
        if (newPhase == phase_) return;

        phase_ = newPhase;
        attackRequested_ = attackQueued_ = teleportPending_ = false;
        if (phase_ == BossPhase::ArenaTwo)
        {
            const Vec2 arenaTwoEntry = ArenaTwoToScreen(60.0f, 37.0f);
            targetX_ = arenaTwoEntry.x;
            targetY_ = arenaTwoEntry.y;
            position_.x = targetX_;
            transitionTimer_ = 2.0f;
            PlayAnimation(BossAnimationState::Stun, stunAnimation_.Duration());
        }
        else if (phase_ == BossPhase::Ascend)
        {
            // The level teleports to (71.9, 142.7), outside the current camera,
            // before the vertical climb. The fixed EasyX viewport enters at top.
            targetX_ = 640.0f;
            targetY_ = 150.0f;
            transitionTimer_ = 1.2f;
            PlayAnimation(BossAnimationState::TeleOut, teleOutAnimation_.Duration());
            teleportPending_ = true;
        }
        else
        {
            transitionTimer_ = 0.55f;
            attackCooldown_ = 0.2f;
        }
    }

#ifdef _DEBUG
    void RadianceBoss::DebugAdvancePhase()
    {
        int targetHealth = health_;
        switch (phase_)
        {
        case BossPhase::ArenaOne: targetHealth = 2600; break;
        case BossPhase::SpikeWaves: targetHealth = 2200; break;
        case BossPhase::Rage: targetHealth = 1900; break;
        case BossPhase::ArenaTwo: targetHealth = 1200; break;
        default: return;
        }
        TakeDamage(std::max(1, health_ - targetHealth), ++debugDamageSerial_, position_);
    }
#endif

    bool RadianceBoss::TakeDamage(int amount, unsigned int attackSerial, const Vec2& source)
    {
        if (!alive_ || IsTransitioning() || attackSerial == 0 || attackSerial == lastHitAttackSerial_) return false;
        lastHitAttackSerial_ = attackSerial;
        health_ = phase_ == BossPhase::Ascend ? 0 : std::max(0, health_ - amount);
        hitFlashTimer_ = 0.10f;
        hitRecoil_ = (position_ - source).Normalized() * 14.0f;
        if (health_ <= 0)
        {
            alive_ = false;
            animationState_ = BossAnimationState::Death;
            deathAnimation_.Reset();
            deathTimer_ = 0.0f;
        }
        else UpdatePhase();
        return true;
    }

    AttackPattern RadianceBoss::ConsumeAttackRequest()
    {
        attackRequested_ = false;
        return nextPattern_;
    }

    void RadianceBoss::PlayAnimation(BossAnimationState state, float duration)
    {
        animationState_ = state;
        animationTimer_ = std::max(0.05f, duration);
        if (AnimationClip* clip = CurrentClip()) clip->Reset();
    }

    void RadianceBoss::AdvanceAnimationState()
    {
        switch (animationState_)
        {
        case BossAnimationState::SunAntic:
            animationState_ = BossAnimationState::Idle;
            idleAnimation_.Reset();
            break;
        case BossAnimationState::Antic:
            attackQueued_ = false;
            attackRequested_ = true;
            PlayAnimation(BossAnimationState::Cast, castAnimation_.Duration());
            break;
        case BossAnimationState::Cast:
            PlayAnimation(BossAnimationState::Recover, recoverAnimation_.Duration());
            break;
        case BossAnimationState::TeleOut:
            if (teleportPending_)
            {
                position_.x = targetX_;
                position_.y = targetY_;
                teleportPending_ = false;
            }
            PlayAnimation(BossAnimationState::TeleIn, teleInAnimation_.Duration());
            break;
        case BossAnimationState::Stun:
            PlayAnimation(BossAnimationState::StunRise, stunRiseAnimation_.Duration());
            break;
        default:
            animationState_ = BossAnimationState::Idle;
            animationTimer_ = 0.0f;
            idleAnimation_.Reset();
            break;
        }
    }

    AnimationClip* RadianceBoss::CurrentClip()
    {
        switch (animationState_)
        {
        case BossAnimationState::SunAntic: return &sunAnticAnimation_;
        case BossAnimationState::Antic: return &anticAnimation_;
        case BossAnimationState::Cast: return &castAnimation_;
        case BossAnimationState::Recover: return &recoverAnimation_;
        case BossAnimationState::TeleOut: return &teleOutAnimation_;
        case BossAnimationState::TeleIn: return &teleInAnimation_;
        case BossAnimationState::Stun: return &stunAnimation_;
        case BossAnimationState::StunRise: return &stunRiseAnimation_;
        case BossAnimationState::Death: return &deathAnimation_;
        default: return &idleAnimation_;
        }
    }

    const AnimationClip* RadianceBoss::CurrentClip() const
    {
        return const_cast<RadianceBoss*>(this)->CurrentClip();
    }

    Vec2 RadianceBoss::CurrentDrawOffset() const
    {
        // (canvas centre - tk2d origin_pixels) * render scale. These values
        // come directly from assets/boss/animations/metadata.json.
        switch (animationState_)
        {
        case BossAnimationState::SunAntic: return { 0.0f, 4.0f * RadianceSpriteScale };
        case BossAnimationState::Idle:
        case BossAnimationState::Recover: return { -11.5f * RadianceSpriteScale, -186.5f * RadianceSpriteScale };
        case BossAnimationState::Antic: return { -11.5f * RadianceSpriteScale, -178.5f * RadianceSpriteScale };
        case BossAnimationState::Cast: return { -13.5f * RadianceSpriteScale, -123.5f * RadianceSpriteScale };
        case BossAnimationState::TeleOut:
        case BossAnimationState::TeleIn: return {};
        case BossAnimationState::Stun:
        case BossAnimationState::StunRise: return { 11.5f * RadianceSpriteScale, 65.5f * RadianceSpriteScale };
        case BossAnimationState::Death: return { -14.5f * RadianceSpriteScale, 46.0f * RadianceSpriteScale };
        default: return {};
        }
    }

    RectF RadianceBoss::Bounds() const
    {
        // level407 PolygonCollider2D path 1471, converted with the same
        // 64 px/unit and render scale as the extracted tk2d animation.
        constexpr float worldToScreen = 64.0f * RadianceSpriteScale;
        return { position_.x - 2.7019768f * worldToScreen,
            position_.y - 3.4444180f * worldToScreen,
            position_.x + 2.4501190f * worldToScreen,
            position_.y + 0.9131470f * worldToScreen };
    }

    bool RadianceBoss::AttackIntersects(const RectF& attackBounds) const
    {
        constexpr float worldToScreen = 64.0f * RadianceSpriteScale;
        std::array<Vec2, RadianceColliderWorld.size()> polygon{};
        for (size_t i = 0; i < polygon.size(); ++i)
        {
            polygon[i] = { position_.x + RadianceColliderWorld[i].x * worldToScreen,
                position_.y - RadianceColliderWorld[i].y * worldToScreen };
        }
        const std::array<Vec2, 4> rectangle = { {
            { attackBounds.left, attackBounds.top }, { attackBounds.right, attackBounds.top },
            { attackBounds.right, attackBounds.bottom }, { attackBounds.left, attackBounds.bottom }
        } };
        if (!OverlapsOnAxis(polygon, rectangle, { 1.0f, 0.0f }) ||
            !OverlapsOnAxis(polygon, rectangle, { 0.0f, 1.0f })) return false;
        for (size_t i = 0; i < polygon.size(); ++i)
        {
            const Vec2 edge = polygon[(i + 1) % polygon.size()] - polygon[i];
            if (!OverlapsOnAxis(polygon, rectangle, { -edge.y, edge.x })) return false;
        }
        return true;
    }

    void RadianceBoss::Draw() const
    {
        if (!alive_ && deathTimer_ > deathAnimation_.Duration() + 0.25f) return;
        const AnimationClip* clip = CurrentClip();
        if (clip && clip->IsLoaded())
        {
            const Vec2 offset = CurrentDrawOffset();
            clip->DrawCentered(position_.x + offset.x + hitRecoil_.x,
                position_.y + offset.y + hitRecoil_.y,
                hitFlashTimer_ > 0.0f ? 150 : 255);
        }
    }
}
