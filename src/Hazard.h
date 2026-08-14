#pragma once

#include "Assets.h"
#include "Entity.h"

namespace radiance
{
    enum class RangeVisualType { Nail, EyeBeam, LightWall, Orb, Spike };

    // Purely visual, non-damaging anticipation/burst layer for large attacks.
    class RangeAttackVisual final : public Entity
    {
    public:
        RangeAttackVisual(RangeVisualType type, const Vec2& origin, float duration = 0.62f);
        void Update(float deltaTime) override;
        void Draw() const override;
        RectF Bounds() const override { return {}; }

    private:
        RangeVisualType type_ = RangeVisualType::EyeBeam;
        AnimationClip shade1_, shade2_, shade3_, shade4_;
        AnimationClip beamAntic_, orbAntic_, nailAntic_, floorAntic_;
        Texture castRing_;
        float life_ = 0.62f;
        float totalLife_ = 0.62f;
    };

    class Hazard : public Entity
    {
    public:
        virtual void Update(float deltaTime, const Vec2& playerPosition) = 0;
        void Update(float deltaTime) final { Update(deltaTime, {}); }
        virtual bool Hits(const RectF& playerBounds) const = 0;
        virtual bool DamageVisualReady() const = 0;
        virtual void OnHitPlayer() {}
        virtual int Damage() const { return 2; }
        bool IsExpired() const { return !alive_; }
    };

    class MovingNailHazard final : public Hazard
    {
    public:
        MovingNailHazard(const Vec2& start, const Vec2& velocity, float warningDelay,
            const Texture* texture, bool horizontal = false);

        void Update(float deltaTime, const Vec2& playerPosition) override;
        void Draw() const override;
        RectF Bounds() const override;
        bool Hits(const RectF& playerBounds) const override;
        bool DamageVisualReady() const override;
        void OnHitPlayer() override;

    private:
        const Texture* texture_ = nullptr;
        Vec2 velocity_{};
        float warningTimer_ = 0.0f;
        float elapsed_ = 0.0f;
        float angle_ = 0.0f;
        float endTimer_ = 0.0f;
        float visibleActiveTime_ = 0.0f;
        AnimationClip anticAnimation_;
        AnimationClip flyAnimation_;
        AnimationClip endAnimation_;
    };

    class LightWallHazard final : public Hazard
    {
    public:
        LightWallHazard(bool fromLeft, const Texture* texture, float warningDelay = 0.8f);
        void Update(float deltaTime, const Vec2& playerPosition) override;
        void Draw() const override;
        RectF Bounds() const override;
        bool Hits(const RectF& playerBounds) const override;
        bool DamageVisualReady() const override;

    private:
        bool fromLeft_ = true;
        float warningTimer_ = 0.8f;
        float activeTimer_ = 4.0f;
        float width_ = 42.0f;
        float visibleActiveTime_ = 0.0f;
        const Texture* texture_ = nullptr;
        AnimationClip anticAnimation_;
        AnimationClip beamAnimation_;
    };

    class RadialBeamHazard final : public Hazard
    {
    public:
        RadialBeamHazard(const Vec2& origin, float angleRadians, float warningDelay, const Texture* texture);
        void Update(float deltaTime, const Vec2& playerPosition) override;
        void Draw() const override;
        RectF Bounds() const override { return {}; }
        bool Hits(const RectF& playerBounds) const override;
        bool DamageVisualReady() const override;

    private:
        Vec2 direction_{};
        const Texture* texture_ = nullptr;
        float angle_ = 0.0f;
        float warningTimer_ = 0.0f;
        float activeTimer_ = 0.50f;
        float afterTimer_ = 0.16f;
        float visibleActiveTime_ = 0.0f;
        AnimationClip anticAnimation_;
        AnimationClip beamAnimation_;
        AnimationClip endAnimation_;
    };

    class HomingOrbHazard final : public Hazard
    {
    public:
        HomingOrbHazard(const Vec2& start, const Vec2& initialVelocity, const Texture* texture);
        void Update(float deltaTime, const Vec2& playerPosition) override;
        void Draw() const override;
        RectF Bounds() const override;
        bool Hits(const RectF& playerBounds) const override;
        bool DamageVisualReady() const override;
        void OnHitPlayer() override;

    private:
        const Texture* texture_ = nullptr;
        Vec2 velocity_{};
        float chargeTimer_ = 0.75f;
        float lifeTimer_ = 3.50f;
        float elapsed_ = 0.0f;
        float radius_ = 18.0f;
        float endTimer_ = 0.0f;
        float visibleActiveTime_ = 0.0f;
        AnimationClip appearAnimation_;
        AnimationClip endAnimation_;
    };

    class SpikeWaveHazard final : public Hazard
    {
    public:
        SpikeWaveHazard(bool fromLeft, float warningDelay, const Texture* texture,
            float widthFraction = 0.5f, float activeDuration = 5.0f);
        void Update(float deltaTime, const Vec2& playerPosition) override;
        void Draw() const override;
        RectF Bounds() const override;
        bool Hits(const RectF& playerBounds) const override;
        bool DamageVisualReady() const override;
        int Damage() const override { return 1; }

    private:
        bool fromLeft_ = true;
        const Texture* texture_ = nullptr;
        float warningTimer_ = 0.0f;
        float activeTimer_ = 5.0f;
        float widthFraction_ = 0.5f;
        float endTimer_ = 0.0f;
        float visibleActiveTime_ = 0.0f;
        AnimationClip floorAnticAnimation_;
        AnimationClip spikeUpAnimation_;
        AnimationClip spikeDownAnimation_;
    };
}
