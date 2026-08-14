#include "HeroAbility.h"

namespace radiance
{
    HeroAbilityEffect::HeroAbilityEffect(HeroAbilityType type, const Vec2& origin,
        int facing, unsigned int serial)
        : type_(type), facing_(facing >= 0 ? 1 : -1), serial_(serial)
    {
        position_ = origin;
        switch (type_)
        {
        case HeroAbilityType::ShadeSoul:
            mainAnimation_.LoadSequence(L"assets/player/abilities/23263_ball_lv2", 6, 260, 82, 20.0f);
            secondaryAnimation_.LoadSequence(L"assets/player/abilities/23263_blast_lv2", 10, 120, 120, 24.0f, false);
            velocity_.x = facing_ * 720.0f;
            damage_ = 30; lifetime_ = 1.65f; damageStart_ = 0.06f; damageEnd_ = 1.55f;
            break;
        case HeroAbilityType::AbyssShriek:
            mainAnimation_.LoadSequence(L"assets/player/abilities/23263_scream2", 13, 196, 178, 20.0f, false);
            secondaryAnimation_.LoadSequence(L"assets/player/abilities/23263_scream2_base", 10, 262, 92, 15.0f, false);
            position_.y -= 105.0f;
            damage_ = 80; lifetime_ = 0.70f; damageStart_ = 0.10f; damageEnd_ = 0.62f;
            break;
        case HeroAbilityType::DescendingDark:
            mainAnimation_.LoadSequence(L"assets/player/abilities/23263_shade_quake", 8, 216, 201, 20.0f, false);
            secondaryAnimation_.LoadSequence(L"assets/player/abilities/23263_quake_2_blast", 6, 229, 57, 20.0f, false);
            position_.y += 62.0f;
            damage_ = 60; lifetime_ = 0.52f; damageStart_ = 0.08f; damageEnd_ = 0.46f;
            break;
        case HeroAbilityType::GreatSlash:
            mainAnimation_.LoadSequence(L"assets/player/animations/na_big_slash_effect", 16, 300, 186, 40.0f, false);
            position_.x += facing_ * 92.0f;
            damage_ = 52; lifetime_ = 0.40f; damageStart_ = 0.07f; damageEnd_ = 0.31f;
            break;
        case HeroAbilityType::CycloneSlash:
            mainAnimation_.LoadSequence(L"assets/player/animations/cyclone_effect", 5, 320, 58, 20.0f);
            damage_ = 32; lifetime_ = 0.62f; damageStart_ = 0.05f; damageEnd_ = 0.57f;
            break;
        case HeroAbilityType::DashSlash:
            mainAnimation_.LoadSequence(L"assets/player/animations/na_dash_slash_effect", 7, 360, 71, 20.0f, false);
            position_.x += facing_ * 126.0f;
            damage_ = 52; lifetime_ = 0.35f; damageStart_ = 0.04f; damageEnd_ = 0.27f;
            break;
        default:
            alive_ = false;
            break;
        }
    }

    void HeroAbilityEffect::Update(float deltaTime)
    {
        if (!alive_) return;
        elapsed_ += deltaTime;
        position_ += velocity_ * deltaTime;
        mainAnimation_.Update(deltaTime);
        secondaryAnimation_.Update(deltaTime);
        if (elapsed_ >= lifetime_ || position_.x < -260.0f || position_.x > WindowWidth + 260.0f)
            alive_ = false;
    }

    bool HeroAbilityEffect::CanDamage() const
    {
        // Damage is impossible until the exact visible effect has loaded and
        // entered its authored active interval.
        return alive_ && !hasHit_ && mainAnimation_.IsLoaded() &&
            elapsed_ >= damageStart_ && elapsed_ <= damageEnd_;
    }

    RectF HeroAbilityEffect::Bounds() const
    {
        switch (type_)
        {
        case HeroAbilityType::ShadeSoul:
            return { position_.x - 112.0f, position_.y - 35.0f, position_.x + 112.0f, position_.y + 35.0f };
        case HeroAbilityType::AbyssShriek:
            return { position_.x - 94.0f, position_.y - 82.0f, position_.x + 94.0f, position_.y + 88.0f };
        case HeroAbilityType::DescendingDark:
            return { position_.x - 112.0f, position_.y - 88.0f, position_.x + 112.0f, position_.y + 92.0f };
        case HeroAbilityType::GreatSlash:
            return { position_.x - 142.0f, position_.y - 82.0f, position_.x + 142.0f, position_.y + 76.0f };
        case HeroAbilityType::CycloneSlash:
            return { position_.x - 150.0f, position_.y - 58.0f, position_.x + 150.0f, position_.y + 58.0f };
        case HeroAbilityType::DashSlash:
            return { position_.x - 170.0f, position_.y - 42.0f, position_.x + 170.0f, position_.y + 42.0f };
        default: return {};
        }
    }

    void HeroAbilityEffect::Draw() const
    {
        if (!alive_ || !mainAnimation_.IsLoaded()) return;
        mainAnimation_.DrawCentered(position_.x, position_.y, 250, facing_ < 0);
        if (secondaryAnimation_.IsLoaded())
        {
            if (type_ == HeroAbilityType::AbyssShriek)
                secondaryAnimation_.DrawCentered(position_.x, position_.y + 106.0f, 245, facing_ < 0);
            else if (type_ == HeroAbilityType::DescendingDark)
                secondaryAnimation_.DrawCentered(position_.x, position_.y + 70.0f, 245, facing_ < 0);
        }
    }
}
