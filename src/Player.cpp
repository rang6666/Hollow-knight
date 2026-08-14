#include "Player.h"

#include <graphics.h>

namespace radiance
{
    namespace
    {
        constexpr float PlayerWidth = 48.0f;
        constexpr float PlayerHeight = 86.0f;
        constexpr float WalkSpeed = 340.0f;
        constexpr float GroundAcceleration = 2400.0f;
        constexpr float AirAcceleration = 1350.0f;
        constexpr float Gravity = 1900.0f;
        constexpr float JumpSpeed = 720.0f;
        constexpr float DashSpeed = 900.0f;
    }

    Player::Player()
    {
        idleAnimation_.LoadSequence(L"assets/player/animations/idle", 9, 68, 145, 12.0f);
        runAnimation_.LoadSequence(L"assets/player/animations/run", 13, 95, 145, 12.0f);
        airborneAnimation_.LoadSequence(L"assets/player/animations/airborne", 12, 105, 150, 16.0f, false);
        fallAnimation_.LoadSequence(L"assets/player/animations/fall", 6, 98, 145, 12.0f);
        dashAnimation_.LoadSequence(L"assets/player/animations/dash", 12, 170, 105, 25.0f, false);
        attackAnimation_.LoadSequence(L"assets/player/animations/slash", 15, 125, 147, 20.0f, false);
        alternateAttackAnimation_.LoadSequence(L"assets/player/animations/slashalt", 15, 145, 143, 20.0f, false);
        upAttackAnimation_.LoadSequence(L"assets/player/animations/upslash", 15, 116, 131, 20.0f, false);
        downAttackAnimation_.LoadSequence(L"assets/player/animations/downslash", 15, 142, 130, 20.0f, false);
        attackEffectAnimation_.LoadSequence(L"assets/player/animations/slasheffect", 6, 157, 114, 40.0f, false);
        alternateAttackEffectAnimation_.LoadSequence(L"assets/player/animations/slasheffectalt", 6, 220, 110, 40.0f, false);
        upAttackEffectAnimation_.LoadSequence(L"assets/player/animations/upslasheffect", 6, 169, 188, 40.0f, false);
        downAttackEffectAnimation_.LoadSequence(L"assets/player/animations/downslasheffect", 6, 182, 209, 40.0f, false);
        dashEffectAnimation_.LoadSequence(L"assets/player/animations/dash_effect", 8, 200, 94, 25.0f, false);
        landAnimation_.LoadSequence(L"assets/player/animations/land", 3, 89, 133, 12.0f, false);
        wallJumpPuffAnimation_.LoadSequence(L"assets/player/animations/walljump_puff", 6, 104, 82, 20.0f, false);
        doubleJumpAnimation_.LoadSequence(L"assets/player/animations/double_jump", 8, 137, 150, 16.0f, false);
        wallSlideAnimation_.LoadSequence(L"assets/player/animations/wall_slide", 4, 80, 132, 12.0f);
        wallJumpAnimation_.LoadSequence(L"assets/player/animations/walljump", 9, 117, 142, 24.0f, false);
        recoilAnimation_.LoadSequence(L"assets/player/animations/recoil", 8, 132, 145, 24.2424f, false);
        deathAnimation_.LoadSequence(L"assets/player/animations/death", 18, 128, 145, 10.0f, false);
        shadowDashAnimation_.LoadSequence(L"assets/player/animations/shadow_dash", 11, 190, 90, 25.0f, false);
        shadowDashBurstAnimation_.LoadSequence(L"assets/player/animations/shadow_dash_burst", 13, 210, 108, 20.0f, false);
        doubleJumpWingsAnimation_.LoadSequence(L"assets/player/animations/double_jump_wings_2", 6, 103, 135, 16.0f, false);
        superDashChargeAnimation_.LoadSequence(L"assets/player/animations/sd_charge_ground", 8, 87, 127, 20.0f);
        superDashAnimation_.LoadSequence(L"assets/player/animations/sd_dash", 4, 171, 99, 20.0f);
        superDashTrailAnimation_.LoadSequence(L"assets/player/animations/sd_trail", 7, 250, 167, 20.0f);
        spellCastAnimation_.LoadSequence(L"assets/player/animations/fireball2_cast", 6, 175, 144, 20.0f, false);
        screamAnimation_.LoadSequence(L"assets/player/animations/scream_2", 7, 205, 98, 20.0f, false);
        quakeFallAnimation_.LoadSequence(L"assets/player/animations/quake_fall_2", 3, 104, 186, 20.0f, false);
        greatSlashAnimation_.LoadSequence(L"assets/player/animations/na_big_slash", 8, 166, 129, 20.0f, false);
        cycloneAnimation_.LoadSequence(L"assets/player/animations/na_cyclone", 5, 207, 129, 20.0f);
        dashSlashAnimation_.LoadSequence(L"assets/player/animations/na_dash_slash", 5, 245, 127, 20.0f, false);
        focusGlowTexture_.Load(L"assets/effects/soul_orb_glow.png", 130, 125);
        Reset();
    }

    void Player::Reset()
    {
        position_ = { 250.0f, GroundY - PlayerHeight * 0.5f };
        lastSafePosition_ = position_;
        velocity_ = {};
        health_ = maxHealth_;
        soul_ = maxSoul_;
        facing_ = 1;
        moveAxis_ = 0.0f;
        grounded_ = true;
        doubleJumpAvailable_ = true;
        wallSliding_ = false;
        wallSide_ = 0;
        attackDirection_ = AttackDirection::Horizontal;
        jumpRequested_ = dashRequested_ = attackRequested_ = spellRequested_ = false;
        attackHeld_ = attackReleased_ = superDashHeld_ = superDashReleased_ = false;
        focusHeld_ = focusChanneling_ = false;
        dashTimer_ = dashCooldown_ = attackTimer_ = attackCooldown_ = 0.0f;
        invincibleTimer_ = hurtFlashTimer_ = deathTimer_ = 0.0f;
        landEffectTimer_ = wallPuffTimer_ = 0.0f;
        focusTimer_ = focusPulseTimer_ = 0.0f;
        attackSerial_ = 0;
        nailChargeTimer_ = abilityAnimationTimer_ = shadowDashCooldown_ = 0.0f;
        superDashChargeTimer_ = superDashTimer_ = dashSlashWindowTimer_ = spellInvincibleTimer_ = 0.0f;
        abilitySerial_ = 0x10000u;
        shadowDashActive_ = false;
        activeAbility_ = HeroAbilityType::None;
        pendingAbility_ = {};
        alive_ = true;
    }

    void Player::PlaceOnPlatform(const RectF& platform, float protectionSeconds)
    {
        position_ = { platform.Center().x, platform.top - PlayerHeight * 0.5f };
        lastSafePosition_ = position_;
        velocity_ = {};
        grounded_ = true;
        doubleJumpAvailable_ = true;
        wallSliding_ = false;
        wallSide_ = 0;
        dashTimer_ = 0.0f;
        superDashTimer_ = 0.0f;
        superDashChargeTimer_ = 0.0f;
        shadowDashActive_ = false;
        focusChanneling_ = false;
        focusTimer_ = 0.0f;
        invincibleTimer_ = std::max(invincibleTimer_, protectionSeconds);
        airborneAnimation_.Reset();
        landAnimation_.Reset();
        landEffectTimer_ = 0.25f;
    }

    void Player::HandleInput(const Input& input)
    {
        if (input.Pressed(VK_F1)) debugInvincible_ = !debugInvincible_;
        moveAxis_ = 0.0f;
        if (input.Down('A') || input.Down(VK_LEFT)) moveAxis_ -= 1.0f;
        if (input.Down('D') || input.Down(VK_RIGHT)) moveAxis_ += 1.0f;
        if (moveAxis_ != 0.0f) facing_ = moveAxis_ > 0.0f ? 1 : -1;

        jumpRequested_ = input.Pressed(VK_SPACE) || input.Pressed('K') || input.Pressed('W') || input.Pressed(VK_UP);
        dashRequested_ = input.Pressed(VK_SHIFT) || input.Pressed('L');
        attackRequested_ = input.Pressed('J') || input.Pressed('Z');
        attackHeld_ = input.Down('J') || input.Down('Z');
        attackReleased_ = input.Released('J') || input.Released('Z');
        spellRequested_ = input.Pressed('F') || input.Pressed('X');
        superDashHeld_ = input.Down('C');
        superDashReleased_ = input.Released('C');
        focusHeld_ = input.Down('Q');
        upHeld_ = input.Down('W') || input.Down(VK_UP);
        downHeld_ = input.Down('S') || input.Down(VK_DOWN);
    }

    void Player::Update(float deltaTime)
    {
        if (!alive_)
        {
            deathAnimation_.Update(deltaTime);
            deathTimer_ += deltaTime;
            return;
        }
        dashCooldown_ = std::max(0.0f, dashCooldown_ - deltaTime);
        attackCooldown_ = std::max(0.0f, attackCooldown_ - deltaTime);
        attackTimer_ = std::max(0.0f, attackTimer_ - deltaTime);
        invincibleTimer_ = std::max(0.0f, invincibleTimer_ - deltaTime);
        hurtFlashTimer_ = std::max(0.0f, hurtFlashTimer_ - deltaTime);
        shadowDashCooldown_ = std::max(0.0f, shadowDashCooldown_ - deltaTime);
        dashSlashWindowTimer_ = std::max(0.0f, dashSlashWindowTimer_ - deltaTime);
        spellInvincibleTimer_ = std::max(0.0f, spellInvincibleTimer_ - deltaTime);
        abilityAnimationTimer_ = std::max(0.0f, abilityAnimationTimer_ - deltaTime);
        if (abilityAnimationTimer_ <= 0.0f) activeAbility_ = HeroAbilityType::None;
        landEffectTimer_ = std::max(0.0f, landEffectTimer_ - deltaTime);
        wallPuffTimer_ = std::max(0.0f, wallPuffTimer_ - deltaTime);
        focusPulseTimer_ = std::max(0.0f, focusPulseTimer_ - deltaTime);

        const bool focusInterrupted = moveAxis_ != 0.0f || jumpRequested_ || dashRequested_ ||
            attackRequested_ || spellRequested_ || superDashHeld_ || superDashReleased_;
        const bool canFocus = focusHeld_ && !focusInterrupted && health_ < maxHealth_ && soul_ >= 33 &&
            abilityAnimationTimer_ <= 0.0f && attackTimer_ <= 0.0f && dashTimer_ <= 0.0f &&
            superDashTimer_ <= 0.0f;
        if (canFocus)
        {
            if (!focusChanneling_) spellCastAnimation_.Reset();
            focusChanneling_ = true;
            focusTimer_ += deltaTime;
            velocity_.x = MoveTowards(velocity_.x, 0.0f, GroundAcceleration * deltaTime);
            nailChargeTimer_ = 0.0f;
            attackHeld_ = false;
            if (focusTimer_ >= 1.0f)
            {
                focusTimer_ = 0.0f;
                soul_ -= 33;
                health_ = std::min(maxHealth_, health_ + 1);
                focusPulseTimer_ = 0.38f;
                spellCastAnimation_.Reset();
            }
        }
        else
        {
            focusChanneling_ = false;
            focusTimer_ = 0.0f;
        }

        if (attackHeld_ && dashTimer_ <= 0.0f && superDashTimer_ <= 0.0f)
            nailChargeTimer_ = std::min(1.5f, nailChargeTimer_ + deltaTime);
        if (attackReleased_)
        {
            if (nailChargeTimer_ >= 0.65f)
            {
                const HeroAbilityType art = upHeld_ ? HeroAbilityType::CycloneSlash :
                    (dashSlashWindowTimer_ > 0.0f ? HeroAbilityType::DashSlash : HeroAbilityType::GreatSlash);
                QueueAbility(art, art == HeroAbilityType::CycloneSlash ? 0.62f : 0.40f);
            }
            nailChargeTimer_ = 0.0f;
        }

        if (spellRequested_ && soul_ >= 33 && abilityAnimationTimer_ <= 0.0f)
        {
            const HeroAbilityType spell = upHeld_ ? HeroAbilityType::AbyssShriek :
                (downHeld_ && !grounded_ ? HeroAbilityType::DescendingDark : HeroAbilityType::ShadeSoul);
            soul_ -= 33;
            QueueAbility(spell, spell == HeroAbilityType::AbyssShriek ? 0.55f : 0.38f);
            if (spell == HeroAbilityType::DescendingDark)
            {
                velocity_.y = 1050.0f;
                spellInvincibleTimer_ = 0.45f;
            }
        }

        if (attackRequested_ && attackCooldown_ <= 0.0f)
        {
            attackTimer_ = 0.36f;
            attackCooldown_ = 0.32f;
            ++attackSerial_;
            attackDirection_ = upHeld_ ? AttackDirection::Up :
                (downHeld_ && !grounded_ ? AttackDirection::Down : AttackDirection::Horizontal);
            if (attackDirection_ == AttackDirection::Up)
            {
                upAttackAnimation_.Reset();
                upAttackEffectAnimation_.Reset();
            }
            else if (attackDirection_ == AttackDirection::Down)
            {
                downAttackAnimation_.Reset();
                downAttackEffectAnimation_.Reset();
            }
            else if (attackSerial_ % 2 == 0)
            {
                alternateAttackAnimation_.Reset();
                alternateAttackEffectAnimation_.Reset();
            }
            else
            {
                attackAnimation_.Reset();
                attackEffectAnimation_.Reset();
            }
        }

        if (dashRequested_ && dashCooldown_ <= 0.0f)
        {
            dashTimer_ = 0.16f;
            dashCooldown_ = 0.52f;
            velocity_.x = static_cast<float>(facing_) * DashSpeed;
            velocity_.y = 0.0f;
            dashAnimation_.Reset();
            dashEffectAnimation_.Reset();
            dashSlashWindowTimer_ = 0.35f;
            shadowDashActive_ = shadowDashCooldown_ <= 0.0f;
            if (shadowDashActive_)
            {
                shadowDashCooldown_ = 1.5f;
                shadowDashAnimation_.Reset();
                shadowDashBurstAnimation_.Reset();
            }
        }

        if (superDashHeld_ && grounded_ && dashTimer_ <= 0.0f && superDashTimer_ <= 0.0f)
        {
            superDashChargeTimer_ = std::min(1.0f, superDashChargeTimer_ + deltaTime);
            velocity_.x = 0.0f;
            superDashChargeAnimation_.Update(deltaTime);
        }
        if (superDashReleased_)
        {
            if (superDashChargeTimer_ >= 0.75f)
            {
                superDashTimer_ = 1.35f;
                velocity_ = { static_cast<float>(facing_) * 1180.0f, 0.0f };
                superDashAnimation_.Reset();
                superDashTrailAnimation_.Reset();
            }
            superDashChargeTimer_ = 0.0f;
        }

        if (jumpRequested_ && dashTimer_ <= 0.0f)
        {
            if (grounded_)
            {
                grounded_ = false;
                velocity_.y = -JumpSpeed;
                airborneAnimation_.Reset();
            }
            else if (wallSliding_)
            {
                velocity_ = { static_cast<float>(-wallSide_) * 520.0f, -JumpSpeed * 0.92f };
                facing_ = -wallSide_;
                wallSliding_ = false;
                wallJumpAnimation_.Reset();
                wallJumpPuffAnimation_.Reset();
                wallPuffTimer_ = 0.30f;
            }
            else if (doubleJumpAvailable_)
            {
                doubleJumpAvailable_ = false;
                velocity_.y = -JumpSpeed * 0.92f;
                doubleJumpAnimation_.Reset();
                doubleJumpWingsAnimation_.Reset();
            }
        }

        if (superDashTimer_ > 0.0f)
        {
            superDashTimer_ = std::max(0.0f, superDashTimer_ - deltaTime);
            velocity_ = { static_cast<float>(facing_) * 1180.0f, 0.0f };
        }
        else if (superDashChargeTimer_ > 0.0f)
        {
            velocity_.x = 0.0f;
            velocity_.y = std::min(velocity_.y, 0.0f);
        }
        else if (dashTimer_ > 0.0f)
        {
            dashTimer_ = std::max(0.0f, dashTimer_ - deltaTime);
            velocity_.x = static_cast<float>(facing_) * DashSpeed;
            velocity_.y = 0.0f;
            if (dashTimer_ <= 0.0f) shadowDashActive_ = false;
        }
        else
        {
            const float acceleration = grounded_ ? GroundAcceleration : AirAcceleration;
            velocity_.x = MoveTowards(velocity_.x, moveAxis_ * WalkSpeed, acceleration * deltaTime);
            velocity_.y = std::min(1000.0f, velocity_.y + Gravity * deltaTime);
        }

        const bool wasGrounded = grounded_;
        const Vec2 previous = position_;
        position_ += velocity_ * deltaTime;
        grounded_ = false;
        ResolvePlatforms(previous);
        if (!wasGrounded && grounded_ && previous.y < position_.y)
        {
            landAnimation_.Reset();
            landEffectTimer_ = 0.25f;
        }

        const float halfWidth = PlayerWidth * 0.5f;
        if (position_.x - halfWidth < worldLeft_)
        {
            position_.x = worldLeft_ + halfWidth;
            velocity_.x = std::max(0.0f, velocity_.x);
            superDashTimer_ = 0.0f;
        }
        if (position_.x + halfWidth > worldRight_)
        {
            position_.x = worldRight_ - halfWidth;
            velocity_.x = std::min(0.0f, velocity_.x);
            superDashTimer_ = 0.0f;
        }

        wallSide_ = position_.x - halfWidth <= worldLeft_ + 0.5f ? -1 :
            (position_.x + halfWidth >= worldRight_ - 0.5f ? 1 : 0);
        wallSliding_ = !grounded_ && wallSide_ != 0 && velocity_.y > 0.0f &&
            ((wallSide_ < 0 && moveAxis_ < 0.0f) || (wallSide_ > 0 && moveAxis_ > 0.0f));
        if (wallSliding_) velocity_.y = std::min(velocity_.y, 180.0f);
        if (grounded_)
        {
            doubleJumpAvailable_ = true;
            lastSafePosition_ = position_;
        }

        if (position_.y > WindowHeight + 100.0f)
        {
            // Falling is a one-mask hazard in Hollow Knight, not an instant kill.
            // Always return to the last platform, including while F1 invincibility is active.
            const Vec2 checkpoint = lastSafePosition_;
            TakeDamage(1, { position_.x, 0.0f });
            if (alive_)
            {
                position_ = checkpoint;
                velocity_ = {};
                grounded_ = true;
                doubleJumpAvailable_ = true;
                wallSliding_ = false;
                invincibleTimer_ = std::max(invincibleTimer_, 1.3f);
            }
        }

        idleAnimation_.Update(deltaTime);
        runAnimation_.Update(deltaTime);
        airborneAnimation_.Update(deltaTime);
        fallAnimation_.Update(deltaTime);
        dashAnimation_.Update(deltaTime);
        attackAnimation_.Update(deltaTime);
        alternateAttackAnimation_.Update(deltaTime);
        upAttackAnimation_.Update(deltaTime);
        downAttackAnimation_.Update(deltaTime);
        attackEffectAnimation_.Update(deltaTime);
        alternateAttackEffectAnimation_.Update(deltaTime);
        upAttackEffectAnimation_.Update(deltaTime);
        downAttackEffectAnimation_.Update(deltaTime);
        dashEffectAnimation_.Update(deltaTime);
        landAnimation_.Update(deltaTime);
        wallJumpPuffAnimation_.Update(deltaTime);
        doubleJumpAnimation_.Update(deltaTime);
        wallSlideAnimation_.Update(deltaTime);
        wallJumpAnimation_.Update(deltaTime);
        recoilAnimation_.Update(deltaTime);
        shadowDashAnimation_.Update(deltaTime);
        shadowDashBurstAnimation_.Update(deltaTime);
        doubleJumpWingsAnimation_.Update(deltaTime);
        superDashAnimation_.Update(deltaTime);
        superDashTrailAnimation_.Update(deltaTime);
        spellCastAnimation_.Update(deltaTime);
        screamAnimation_.Update(deltaTime);
        quakeFallAnimation_.Update(deltaTime);
        greatSlashAnimation_.Update(deltaTime);
        cycloneAnimation_.Update(deltaTime);
        dashSlashAnimation_.Update(deltaTime);
        jumpRequested_ = dashRequested_ = attackRequested_ = spellRequested_ = false;
        attackReleased_ = superDashReleased_ = false;
    }

    void Player::QueueAbility(HeroAbilityType type, float animationDuration)
    {
        activeAbility_ = type;
        abilityAnimationTimer_ = animationDuration;
        pendingAbility_ = { type, position_, facing_, ++abilitySerial_ };
        switch (type)
        {
        case HeroAbilityType::ShadeSoul: spellCastAnimation_.Reset(); break;
        case HeroAbilityType::AbyssShriek: screamAnimation_.Reset(); break;
        case HeroAbilityType::DescendingDark: quakeFallAnimation_.Reset(); break;
        case HeroAbilityType::GreatSlash: greatSlashAnimation_.Reset(); break;
        case HeroAbilityType::CycloneSlash: cycloneAnimation_.Reset(); break;
        case HeroAbilityType::DashSlash: dashSlashAnimation_.Reset(); break;
        default: break;
        }
    }

    HeroAbilityRequest Player::ConsumeAbilityRequest()
    {
        const HeroAbilityRequest request = pendingAbility_;
        pendingAbility_ = {};
        return request;
    }

    void Player::ResolvePlatforms(const Vec2& previousPosition)
    {
        if (!platforms_) return;
        const float halfWidth = PlayerWidth * 0.5f;
        const float halfHeight = PlayerHeight * 0.5f;
        const float previousBottom = previousPosition.y + halfHeight;
        const float currentBottom = position_.y + halfHeight;

        if (velocity_.y < 0.0f) return;
        for (const RectF& platform : *platforms_)
        {
            const bool horizontalOverlap = position_.x + halfWidth > platform.left && position_.x - halfWidth < platform.right;
            if (horizontalOverlap && previousBottom <= platform.top + 4.0f && currentBottom >= platform.top)
            {
                position_.y = platform.top - halfHeight;
                velocity_.y = 0.0f;
                grounded_ = true;
                return;
            }
        }
    }

    RectF Player::Bounds() const
    {
        return { position_.x - PlayerWidth * 0.5f, position_.y - PlayerHeight * 0.5f,
            position_.x + PlayerWidth * 0.5f, position_.y + PlayerHeight * 0.5f };
    }

    RectF Player::AttackBounds() const
    {
        if (attackDirection_ == AttackDirection::Up)
            return { position_.x - 43.0f, position_.y - 112.0f, position_.x + 43.0f, position_.y - 18.0f };
        if (attackDirection_ == AttackDirection::Down)
            return { position_.x - 43.0f, position_.y + 18.0f, position_.x + 43.0f, position_.y + 112.0f };
        const float reach = 82.0f;
        const float centerX = position_.x + static_cast<float>(facing_) * 62.0f;
        return { centerX - reach * 0.5f, position_.y - 46.0f, centerX + reach * 0.5f, position_.y + 40.0f };
    }

    bool Player::TakeDamage(int amount, const Vec2& source)
    {
        if (!alive_ || debugInvincible_ || invincibleTimer_ > 0.0f || spellInvincibleTimer_ > 0.0f ||
            (shadowDashActive_ && dashTimer_ > 0.0f)) return false;
        health_ = std::max(0, health_ - amount);
        focusChanneling_ = false;
        focusTimer_ = 0.0f;
        invincibleTimer_ = 1.3f;
        hurtFlashTimer_ = 0.22f;
        recoilAnimation_.Reset();
        const float knockDirection = position_.x >= source.x ? 1.0f : -1.0f;
        velocity_ = { knockDirection * 330.0f, -320.0f };
        grounded_ = false;
        alive_ = health_ > 0;
        if (!alive_)
        {
            deathAnimation_.Reset();
            deathTimer_ = 0.0f;
        }
        return true;
    }

    void Player::BounceFromDownStrike()
    {
        velocity_.y = -520.0f;
        grounded_ = false;
        doubleJumpAvailable_ = true;
        dashCooldown_ = 0.0f;
        airborneAnimation_.Reset();
    }

    void Player::RecoilFromNailHit()
    {
        if (attackDirection_ == AttackDirection::Horizontal)
            velocity_.x = -static_cast<float>(facing_) * 185.0f;
        else if (attackDirection_ == AttackDirection::Up)
            velocity_.y = std::max(velocity_.y, 135.0f);
    }

    void Player::Draw() const
    {
        const bool blinkHidden = alive_ && invincibleTimer_ > 0.0f && (static_cast<int>(invincibleTimer_ * 18.0f) % 2 == 0);
        if (blinkHidden) return;

        const unsigned char alpha = hurtFlashTimer_ > 0.0f ? 165 : 255;

        if (landEffectTimer_ > 0.0f)
            landAnimation_.DrawCentered(position_.x, position_.y + 17.0f, 220, facing_ > 0);
        if (wallPuffTimer_ > 0.0f)
            wallJumpPuffAnimation_.DrawCentered(position_.x - facing_ * 32.0f, position_.y + 12.0f, 220, facing_ < 0);
        if (!doubleJumpAvailable_ && !grounded_ && !doubleJumpWingsAnimation_.IsFinished())
            doubleJumpWingsAnimation_.DrawCentered(position_.x, position_.y + 10.0f, 245, facing_ > 0);
        if (superDashChargeTimer_ > 0.0f)
            superDashChargeAnimation_.DrawCentered(position_.x, position_.y - 22.0f, 245, facing_ > 0);
        if (superDashTimer_ > 0.0f)
            superDashTrailAnimation_.DrawCentered(position_.x - facing_ * 105.0f, position_.y - 20.0f, 230, facing_ > 0);
        else if (shadowDashActive_ && dashTimer_ > 0.0f)
            shadowDashBurstAnimation_.DrawCentered(position_.x - facing_ * 42.0f, position_.y - 20.0f, 240, facing_ > 0);
        else if (dashTimer_ > 0.0f)
            dashEffectAnimation_.DrawCentered(position_.x - facing_ * 58.0f, position_.y - 15.0f, 230, facing_ > 0);
        if ((focusChanneling_ || focusPulseTimer_ > 0.0f) && focusGlowTexture_.IsLoaded())
        {
            const unsigned char focusAlpha = focusPulseTimer_ > 0.0f ? 245 :
                static_cast<unsigned char>(120.0f + 110.0f * std::min(1.0f, focusTimer_));
            focusGlowTexture_.DrawCentered(position_.x, position_.y - 18.0f, focusAlpha);
        }
        const AnimationClip* animation = &idleAnimation_;
        if (!alive_) animation = &deathAnimation_;
        else if (hurtFlashTimer_ > 0.0f) animation = &recoilAnimation_;
        else if (superDashTimer_ > 0.0f) animation = &superDashAnimation_;
        else if (shadowDashActive_ && dashTimer_ > 0.0f) animation = &shadowDashAnimation_;
        else if (dashTimer_ > 0.0f) animation = &dashAnimation_;
        else if (focusChanneling_) animation = &spellCastAnimation_;
        else if (abilityAnimationTimer_ > 0.0f)
        {
            switch (activeAbility_)
            {
            case HeroAbilityType::ShadeSoul: animation = &spellCastAnimation_; break;
            case HeroAbilityType::AbyssShriek: animation = &screamAnimation_; break;
            case HeroAbilityType::DescendingDark: animation = &quakeFallAnimation_; break;
            case HeroAbilityType::GreatSlash: animation = &greatSlashAnimation_; break;
            case HeroAbilityType::CycloneSlash: animation = &cycloneAnimation_; break;
            case HeroAbilityType::DashSlash: animation = &dashSlashAnimation_; break;
            default: break;
            }
        }
        else if (attackTimer_ > 0.0f)
        {
            if (attackDirection_ == AttackDirection::Up) animation = &upAttackAnimation_;
            else if (attackDirection_ == AttackDirection::Down) animation = &downAttackAnimation_;
            else animation = attackSerial_ % 2 == 0 ? &alternateAttackAnimation_ : &attackAnimation_;
        }
        else if (wallSliding_) animation = &wallSlideAnimation_;
        else if (!doubleJumpAvailable_ && !grounded_ && doubleJumpAnimation_.IsFinished() == false)
            animation = &doubleJumpAnimation_;
        else if (!grounded_) animation = velocity_.y < 140.0f ? &airborneAnimation_ : &fallAnimation_;
        else if (std::abs(velocity_.x) > 35.0f) animation = &runAnimation_;

        if (animation->IsLoaded())
            animation->DrawCentered(position_.x, position_.y - 24.0f, alpha, facing_ > 0);

        if (alive_ && attackTimer_ > 0.12f)
        {
            if (attackDirection_ == AttackDirection::Up)
                upAttackEffectAnimation_.DrawCentered(position_.x, position_.y - 78.0f, 245, facing_ > 0);
            else if (attackDirection_ == AttackDirection::Down)
                downAttackEffectAnimation_.DrawCentered(position_.x, position_.y + 54.0f, 245, facing_ > 0);
            else if (attackSerial_ % 2 == 0)
                alternateAttackEffectAnimation_.DrawCentered(position_.x + facing_ * 58.0f, position_.y - 22.0f, 245, facing_ > 0);
            else
                attackEffectAnimation_.DrawCentered(position_.x + facing_ * 55.0f, position_.y - 22.0f, 245, facing_ > 0);
        }
    }
}
