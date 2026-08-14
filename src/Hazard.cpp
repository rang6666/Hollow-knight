#include "Hazard.h"

#include <graphics.h>

namespace radiance
{
    RangeAttackVisual::RangeAttackVisual(RangeVisualType type, const Vec2& origin, float duration)
        : type_(type), life_(duration), totalLife_(duration)
    {
        position_ = origin;
        shade1_.LoadSequence(L"assets/boss/animations/bg_shade_1", 6, 86, 128, 12.0f, false);
        shade2_.LoadSequence(L"assets/boss/animations/bg_shade_2", 6, 83, 138, 12.0f, false);
        shade3_.LoadSequence(L"assets/boss/animations/bg_shade_3", 6, 86, 125, 12.0f, false);
        shade4_.LoadSequence(L"assets/boss/animations/bg_shade_4", 6, 86, 117, 12.0f, false);
        beamAntic_.LoadSequence(L"assets/boss/animations/beam_antic", 4, 146, 44, 20.0f, false);
        orbAntic_.LoadSequence(L"assets/boss/animations/orb_appear", 10, 82, 84, 20.0f, false);
        nailAntic_.LoadSequence(L"assets/boss/animations/nail_antic", 8, 44, 112, 30.0f, false);
        floorAntic_.LoadSequence(L"assets/boss/animations/spike_floor_antic", 4, 39, 29, 12.0f, false);
        castRing_.Load(L"assets/stage/radiant_sun.png", 230, 230);
    }

    void RangeAttackVisual::Update(float deltaTime)
    {
        life_ -= deltaTime;
        shade1_.Update(deltaTime); shade2_.Update(deltaTime);
        shade3_.Update(deltaTime); shade4_.Update(deltaTime);
        beamAntic_.Update(deltaTime); orbAntic_.Update(deltaTime);
        nailAntic_.Update(deltaTime); floorAntic_.Update(deltaTime);
        if (life_ <= 0.0f) alive_ = false;
    }

    void RangeAttackVisual::Draw() const
    {
        const unsigned char alpha = static_cast<unsigned char>(150 + 95 * Clamp01(life_ / totalLife_));
        if (castRing_.IsLoaded()) castRing_.DrawRotatedCentered(position_.x, position_.y,
            (totalLife_ - life_) * 1.8f, static_cast<unsigned char>(alpha * 0.82f));
        // These are the game's extracted Radiance cast/shade frames. Four copies
        // produce the characteristic expanding corona without procedural artwork.
        shade1_.DrawCentered(position_.x - 72.0f, position_.y - 6.0f, alpha);
        shade2_.DrawCentered(position_.x + 70.0f, position_.y - 10.0f, alpha, true);
        shade3_.DrawCentered(position_.x, position_.y - 82.0f, alpha);
        shade4_.DrawCentered(position_.x, position_.y + 72.0f, alpha, true);
        if (type_ == RangeVisualType::EyeBeam)
            for (int i = 0; i < 8; ++i) beamAntic_.DrawRotatedCentered(position_.x, position_.y, i * 0.785398163f, 235);
        else if (type_ == RangeVisualType::Orb)
            orbAntic_.DrawCentered(position_.x, position_.y, 245);
        else if (type_ == RangeVisualType::Nail)
            for (int i = 0; i < 8; ++i) nailAntic_.DrawRotatedCentered(position_.x, position_.y, i * 0.785398163f, 225);
        else if (type_ == RangeVisualType::LightWall)
            for (int i = -2; i <= 2; ++i) beamAntic_.DrawCentered(position_.x + i * 105.0f, position_.y, 225);
        else
            for (int i = -5; i <= 5; ++i) floorAntic_.DrawCentered(position_.x + i * 38.0f, GroundY - 12.0f, 230);
    }

    MovingNailHazard::MovingNailHazard(const Vec2& start, const Vec2& velocity,
        float warningDelay, const Texture* texture, bool horizontal)
        : texture_(texture), velocity_(velocity), warningTimer_(warningDelay)
    {
        (void)horizontal;
        position_ = start;
        angle_ = std::atan2(velocity_.y, velocity_.x);
        anticAnimation_.LoadSequence(L"assets/boss/animations/nail_antic", 8, 44, 112, 30.0f, false);
        flyAnimation_.LoadSequence(L"assets/boss/animations/nail_fly", 1, 44, 112, 30.0f);
        endAnimation_.LoadSequence(L"assets/boss/animations/nail_end", 5, 44, 112, 30.0f, false);
    }

    void MovingNailHazard::Update(float deltaTime, const Vec2&)
    {
        elapsed_ += deltaTime;
        if (endTimer_ > 0.0f)
        {
            endTimer_ -= deltaTime;
            endAnimation_.Update(deltaTime);
            if (endTimer_ <= 0.0f) alive_ = false;
            return;
        }
        if (warningTimer_ > 0.0f)
        {
            warningTimer_ -= deltaTime;
            anticAnimation_.Update(deltaTime);
        }
        else { visibleActiveTime_ += deltaTime; position_ += velocity_ * deltaTime; }
        if (position_.x < -150.0f || position_.x > WindowWidth + 150.0f ||
            position_.y < -150.0f || position_.y > WindowHeight + 150.0f) alive_ = false;
    }

    RectF MovingNailHazard::Bounds() const
    {
        const float c = std::fabs(std::cos(angle_));
        const float s = std::fabs(std::sin(angle_));
        const float halfW = c * 52.0f + s * 12.0f;
        const float halfH = s * 52.0f + c * 12.0f;
        return { position_.x - halfW, position_.y - halfH, position_.x + halfW, position_.y + halfH };
    }

    bool MovingNailHazard::Hits(const RectF& playerBounds) const
    {
        return DamageVisualReady() && Bounds().Intersects(playerBounds);
    }

    bool MovingNailHazard::DamageVisualReady() const
    {
        return flyAnimation_.IsLoaded() && warningTimer_ <= 0.0f &&
            visibleActiveTime_ >= 0.09f && endTimer_ <= 0.0f;
    }

    void MovingNailHazard::OnHitPlayer()
    {
        endTimer_ = 5.0f / 30.0f;
        endAnimation_.Reset();
    }

    void MovingNailHazard::Draw() const
    {
        constexpr float VerticalToDirection = 1.5707963268f;
        if (endTimer_ > 0.0f)
            endAnimation_.DrawRotatedCentered(position_.x, position_.y, angle_ + VerticalToDirection);
        else if (warningTimer_ > 0.0f)
            anticAnimation_.DrawRotatedCentered(position_.x, position_.y, angle_ + VerticalToDirection, 230);
        else
            flyAnimation_.DrawRotatedCentered(position_.x, position_.y, angle_ + VerticalToDirection);
    }

    LightWallHazard::LightWallHazard(bool fromLeft, const Texture* texture, float warningDelay)
        : fromLeft_(fromLeft), warningTimer_(warningDelay), texture_(texture)
    {
        position_ = { fromLeft ? ArenaLeft - 70.0f : ArenaRight + 70.0f, WindowHeight * 0.5f };
        anticAnimation_.LoadSequence(L"assets/boss/animations/beam_antic", 4, 146, 44, 20.0f, false);
        beamAnimation_.LoadSequence(L"assets/boss/animations/beam", 4, 146, 44, 20.0f);
    }

    void LightWallHazard::Update(float deltaTime, const Vec2&)
    {
        if (warningTimer_ > 0.0f)
        {
            warningTimer_ -= deltaTime;
            anticAnimation_.Update(deltaTime);
            return;
        }
        activeTimer_ -= deltaTime;
        visibleActiveTime_ += deltaTime;
        beamAnimation_.Update(deltaTime);
        position_.x += (fromLeft_ ? 1.0f : -1.0f) * 335.0f * deltaTime;
        if (activeTimer_ <= 0.0f || position_.x < ArenaLeft - 100.0f || position_.x > ArenaRight + 100.0f)
            alive_ = false;
    }

    RectF LightWallHazard::Bounds() const
    {
        return { position_.x - width_ * 0.5f, 60.0f, position_.x + width_ * 0.5f, GroundY };
    }

    bool LightWallHazard::Hits(const RectF& playerBounds) const
    {
        return DamageVisualReady() && Bounds().Intersects(playerBounds);
    }

    bool LightWallHazard::DamageVisualReady() const
    {
        return beamAnimation_.IsLoaded() && warningTimer_ <= 0.0f &&
            visibleActiveTime_ >= 0.10f && activeTimer_ > 0.0f;
    }

    void LightWallHazard::Draw() const
    {
        const float x = warningTimer_ > 0.0f ? (fromLeft_ ? ArenaLeft + 8.0f : ArenaRight - 8.0f) : position_.x;
        for (float y = 110.0f; y < GroundY; y += 126.0f)
        {
            if (warningTimer_ > 0.0f)
                anticAnimation_.DrawRotatedCentered(x, y, 1.5707963268f, 210);
            else
                beamAnimation_.DrawRotatedCentered(x, y, 1.5707963268f);
        }
    }

    RadialBeamHazard::RadialBeamHazard(const Vec2& origin, float angleRadians, float warningDelay,
        const Texture* texture)
        : direction_{ std::cos(angleRadians), std::sin(angleRadians) }, texture_(texture),
          angle_(angleRadians), warningTimer_(warningDelay)
    {
        position_ = origin;
        anticAnimation_.LoadSequence(L"assets/boss/animations/beam_antic", 4, 146, 44, 20.0f, false);
        beamAnimation_.LoadSequence(L"assets/boss/animations/beam", 4, 146, 44, 20.0f);
        endAnimation_.LoadSequence(L"assets/boss/animations/beam_end", 6, 146, 44, 20.0f, false);
    }

    void RadialBeamHazard::Update(float deltaTime, const Vec2&)
    {
        if (warningTimer_ > 0.0f) { warningTimer_ -= deltaTime; anticAnimation_.Update(deltaTime); }
        else if (activeTimer_ > 0.0f) { activeTimer_ -= deltaTime; visibleActiveTime_ += deltaTime; beamAnimation_.Update(deltaTime); }
        else if (afterTimer_ > 0.0f) { afterTimer_ -= deltaTime; endAnimation_.Update(deltaTime); }
        else alive_ = false;
    }

    bool RadialBeamHazard::Hits(const RectF& playerBounds) const
    {
        if (!DamageVisualReady()) return false;
        const Vec2 center = playerBounds.Center();
        const Vec2 relative = center - position_;
        const float along = relative.x * direction_.x + relative.y * direction_.y;
        if (along < 0.0f || along > 1500.0f) return false;
        const float perpendicular = std::fabs(relative.x * direction_.y - relative.y * direction_.x);
        return perpendicular < 20.0f + std::max(playerBounds.Width(), playerBounds.Height()) * 0.25f;
    }

    bool RadialBeamHazard::DamageVisualReady() const
    {
        return beamAnimation_.IsLoaded() && warningTimer_ <= 0.0f &&
            activeTimer_ > 0.0f && visibleActiveTime_ >= 0.10f;
    }

    void RadialBeamHazard::Draw() const
    {
        for (float distance = 65.0f; distance < 1500.0f; distance += 126.0f)
        {
            const Vec2 center = position_ + direction_ * distance;
            if (warningTimer_ > 0.0f)
                anticAnimation_.DrawRotatedCentered(center.x, center.y, angle_, 210);
            else if (activeTimer_ > 0.0f)
                beamAnimation_.DrawRotatedCentered(center.x, center.y, angle_);
            else
                endAnimation_.DrawRotatedCentered(center.x, center.y, angle_, 220);
        }
    }

    HomingOrbHazard::HomingOrbHazard(const Vec2& start, const Vec2& initialVelocity, const Texture* texture)
        : texture_(texture), velocity_(initialVelocity)
    {
        position_ = start;
        appearAnimation_.LoadSequence(L"assets/boss/animations/orb_appear", 10, 82, 84, 20.0f, false);
        endAnimation_.LoadSequence(L"assets/boss/animations/orb_end", 4, 96, 96, 20.0f, false);
    }

    void HomingOrbHazard::Update(float deltaTime, const Vec2& playerPosition)
    {
        lifeTimer_ -= deltaTime;
        elapsed_ += deltaTime;
        if (endTimer_ > 0.0f)
        {
            endTimer_ -= deltaTime;
            endAnimation_.Update(deltaTime);
            if (endTimer_ <= 0.0f) alive_ = false;
            return;
        }
        if (lifeTimer_ <= 0.0f) { OnHitPlayer(); return; }
        if (chargeTimer_ > 0.0f) { chargeTimer_ -= deltaTime; appearAnimation_.Update(deltaTime); return; }
        const Vec2 desired = (playerPosition - position_).Normalized() * 260.0f;
        velocity_ += (desired - velocity_) * std::min(1.0f, deltaTime * 1.9f);
        if (velocity_.Length() > 300.0f) velocity_ *= 300.0f / velocity_.Length();
        visibleActiveTime_ += deltaTime;
        position_ += velocity_ * deltaTime;
        if (position_.x < -100.0f || position_.x > WindowWidth + 100.0f ||
            position_.y < -100.0f || position_.y > WindowHeight + 100.0f) alive_ = false;
    }

    RectF HomingOrbHazard::Bounds() const
    {
        return { position_.x - radius_, position_.y - radius_, position_.x + radius_, position_.y + radius_ };
    }

    bool HomingOrbHazard::Hits(const RectF& playerBounds) const
    {
        return DamageVisualReady() && playerBounds.IntersectsCircle(position_, radius_);
    }

    bool HomingOrbHazard::DamageVisualReady() const
    {
        return texture_ && texture_->IsLoaded() && chargeTimer_ <= 0.0f &&
            visibleActiveTime_ >= 0.12f && endTimer_ <= 0.0f;
    }

    void HomingOrbHazard::OnHitPlayer()
    {
        if (endTimer_ > 0.0f) return;
        endTimer_ = 0.20f;
        endAnimation_.Reset();
    }

    void HomingOrbHazard::Draw() const
    {
        if (endTimer_ > 0.0f)
            endAnimation_.DrawCentered(position_.x, position_.y, 245);
        else if (chargeTimer_ > 0.0f)
            appearAnimation_.DrawCentered(position_.x, position_.y, 235);
        else if (texture_ && texture_->IsLoaded())
            texture_->DrawCentered(position_.x, position_.y, 250);
    }

    SpikeWaveHazard::SpikeWaveHazard(bool fromLeft, float warningDelay, const Texture* texture,
        float widthFraction, float activeDuration)
        : fromLeft_(fromLeft), texture_(texture), warningTimer_(warningDelay),
          activeTimer_(activeDuration), widthFraction_(widthFraction)
    {
        const float width = (ArenaRight - ArenaLeft) * widthFraction_;
        position_ = { fromLeft ? ArenaLeft + width * 0.5f : ArenaRight - width * 0.5f, GroundY - 32.0f };
        floorAnticAnimation_.LoadSequence(L"assets/boss/animations/spike_floor_antic", 4, 39, 29, 12.0f, false);
        spikeUpAnimation_.LoadSequence(L"assets/boss/animations/spike_up", 7, 34, 110, 30.0f, false);
        spikeDownAnimation_.LoadSequence(L"assets/boss/animations/spike_down", 4, 34, 110, 30.0f, false);
    }

    void SpikeWaveHazard::Update(float deltaTime, const Vec2&)
    {
        if (endTimer_ > 0.0f)
        {
            endTimer_ -= deltaTime;
            spikeDownAnimation_.Update(deltaTime);
            if (endTimer_ <= 0.0f) alive_ = false;
            return;
        }
        if (warningTimer_ > 0.0f)
        {
            warningTimer_ -= deltaTime;
            floorAnticAnimation_.Update(deltaTime);
            return;
        }
        spikeUpAnimation_.Update(deltaTime);
        visibleActiveTime_ += deltaTime;
        activeTimer_ -= deltaTime;
        if (activeTimer_ <= 0.0f)
        {
            endTimer_ = 4.0f / 30.0f;
            spikeDownAnimation_.Reset();
        }
    }

    RectF SpikeWaveHazard::Bounds() const
    {
        const float halfWidth = (ArenaRight - ArenaLeft) * widthFraction_ * 0.5f;
        return { position_.x - halfWidth, GroundY - 78.0f, position_.x + halfWidth, GroundY };
    }

    bool SpikeWaveHazard::Hits(const RectF& playerBounds) const
    {
        return DamageVisualReady() && Bounds().Intersects(playerBounds);
    }

    bool SpikeWaveHazard::DamageVisualReady() const
    {
        return spikeUpAnimation_.IsLoaded() && warningTimer_ <= 0.0f &&
            visibleActiveTime_ >= 0.14f && activeTimer_ > 0.0f && endTimer_ <= 0.0f;
    }

    void SpikeWaveHazard::Draw() const
    {
        const RectF area = Bounds();
        const int count = std::max(1, static_cast<int>(area.Width() / 30.0f));
        for (int i = 0; i < count; ++i)
        {
            const int x = static_cast<int>(area.left + (i + 0.5f) * area.Width() / count);
            if (warningTimer_ > 0.0f)
                floorAnticAnimation_.DrawCentered(static_cast<float>(x), GroundY - 13.0f, 210);
            else if (endTimer_ > 0.0f)
                spikeDownAnimation_.DrawCentered(static_cast<float>(x), GroundY - 55.0f);
            else
                spikeUpAnimation_.DrawCentered(static_cast<float>(x), GroundY - 55.0f);
        }
    }
}
