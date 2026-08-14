#pragma once

#include "Assets.h"
#include "Entity.h"

namespace radiance
{
    enum class HeroAbilityType
    {
        None,
        ShadeSoul,
        AbyssShriek,
        DescendingDark,
        GreatSlash,
        CycloneSlash,
        DashSlash
    };

    struct HeroAbilityRequest
    {
        HeroAbilityType type = HeroAbilityType::None;
        Vec2 origin{};
        int facing = 1;
        unsigned int serial = 0;
    };

    class HeroAbilityEffect final : public Entity
    {
    public:
        HeroAbilityEffect(HeroAbilityType type, const Vec2& origin, int facing, unsigned int serial);

        void Update(float deltaTime) override;
        void Draw() const override;
        RectF Bounds() const override;

        HeroAbilityType Type() const { return type_; }
        unsigned int Serial() const { return serial_; }
        int Damage() const { return damage_; }
        bool CanDamage() const;
        bool HasHit() const { return hasHit_; }
        void MarkHit() { hasHit_ = true; }

    private:
        HeroAbilityType type_ = HeroAbilityType::None;
        AnimationClip mainAnimation_;
        AnimationClip secondaryAnimation_;
        Vec2 velocity_{};
        int facing_ = 1;
        int damage_ = 0;
        unsigned int serial_ = 0;
        float elapsed_ = 0.0f;
        float lifetime_ = 0.0f;
        float damageStart_ = 0.0f;
        float damageEnd_ = 0.0f;
        bool hasHit_ = false;
    };
}
