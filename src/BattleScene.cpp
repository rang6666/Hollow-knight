#include "BattleScene.h"
#include "CrashDiagnostics.h"

#include <graphics.h>

#include <algorithm>
#include <cmath>
#include <cwchar>

namespace radiance
{
    namespace
    {
        constexpr float Pi = 3.14159265358979323846f;
    }

    BattleScene::BattleScene()
    {
        player_.SetPlatforms(&platforms_);
        swordTexture_.Load(L"assets/effects/sword.png", 112, 44);
        beamTexture_.Load(L"assets/stage/radiant_beam.png", 146, 44);
        orbTexture_.Load(L"assets/stage/radiant_orb.png", 62, 62);
        // Halo source is 356 px, with original child scale 2.6906557. Apply
        // the same 1/3 render scale used by Radiance: 356 * 2.6906557 / 3.
        sunDialTexture_.Load(L"assets/stage/radiant_halo.png", 354, 354);
        maskTexture_.Load(L"assets/player/knight_icon.png", 34, 40);
        platformWideTexture_.Load(L"assets/stage/platform_wide.png", 294, 116);
        platformSmallTexture_.Load(L"assets/stage/platform_small.png", 186, 116);
        platformThickTexture_.Load(L"assets/stage/platform_thick.png", 195, 197);
        spikeTexture_.Load(L"assets/stage/radiant_spike.png", 34, 110);
        cloudTexture_.Load(L"assets/stage/cloud.png", 256, 132);
        arenaTopTexture_.Load(L"assets/stage/arena_top.png", 1280, 267);
        arenaLeftTexture_.Load(L"assets/stage/arena_left.png", 330, 710);
        arenaRightTexture_.Load(L"assets/stage/arena_right.png", 500, 690);
        screenFlashTexture_.Load(L"assets/effects/particles/white_light.png", WindowWidth, WindowHeight);
        resultDimTexture_.CreateSolid(0xD8000000u);
        resultGlowTexture_.Load(L"assets/effects/soul_orb_glow.png", 182, 175);
        resultDeathBurstTexture_.Load(L"assets/boss/components/death_explode.png", 181, 250);
        Reset();
    }

    void BattleScene::Reset()
    {
        player_.Reset();
        boss_.Reset();
        hazards_.clear();
        rangeVisuals_.clear();
        heroAbilities_.clear();
        pendingAttacks_.clear();
        particles_.Reset();
        configuredPhase_ = BossPhase::ArenaOne;
        ConfigurePlatforms(configuredPhase_);
        state_ = BattleState::Playing;
        elapsed_ = 0.0f;
        spikeWaveTimer_ = 1.8f;
        hitStopTimer_ = 0.0f;
        cameraShakeTimer_ = cameraShakeIntensity_ = 0.0f;
        screenFlashTimer_ = 0.0f;
        resultTimer_ = 0.0f;
        cameraOffset_ = {};
        cameraShakeOffset_ = {};
        cameraCenter_ = { WindowWidth * 0.5f, WindowHeight * 0.5f };
        lastAttackSoundSerial_ = 0;
        spikeFromLeft_ = true;
        audio_.PlayMusic();
    }

    void BattleScene::ConfigurePlatforms(BossPhase phase)
    {
        platforms_.clear();
        if (phase == BossPhase::ArenaOne || phase == BossPhase::SpikeWaves || phase == BossPhase::Rage)
        {
            player_.SetHorizontalBounds(ArenaLeft, ArenaRight);
            platforms_.push_back({ ArenaLeft, GroundY, ArenaRight, GroundY + 80.0f });
        }
        else if (phase == BossPhase::ArenaTwo)
        {
            player_.SetHorizontalBounds(ArenaLeft, ExtendedWorldRight);
            platforms_ = {
                { 146.0f, 570.0f, 356.0f, 590.0f }, { 425.0f, 495.0f, 625.0f, 515.0f },
                { 730.0f, 565.0f, 930.0f, 585.0f }, { 1000.0f, 460.0f, 1190.0f, 480.0f },
                { 250.0f, 360.0f, 440.0f, 380.0f }, { 550.0f, 300.0f, 735.0f, 320.0f },
                { 825.0f, 345.0f, 1020.0f, 365.0f },
                { 1120.0f, 555.0f, 1320.0f, 575.0f }, { 1390.0f, 465.0f, 1580.0f, 485.0f },
                { 1660.0f, 565.0f, 1855.0f, 585.0f }, { 1930.0f, 395.0f, 2130.0f, 415.0f },
                { 1250.0f, 325.0f, 1440.0f, 345.0f }, { 1575.0f, 275.0f, 1765.0f, 295.0f }
            };
        }
        else
        {
            player_.SetHorizontalBounds(ArenaLeft, ExtendedWorldRight);
            platforms_ = {
                { 100.0f, 625.0f, 300.0f, 645.0f }, { 405.0f, 545.0f, 590.0f, 565.0f },
                { 710.0f, 470.0f, 900.0f, 490.0f }, { 980.0f, 385.0f, 1170.0f, 405.0f },
                { 690.0f, 295.0f, 875.0f, 315.0f }, { 390.0f, 220.0f, 580.0f, 240.0f },
                { 1030.0f, 140.0f, 1215.0f, 160.0f }, { 1320.0f, 55.0f, 1510.0f, 75.0f },
                { 1630.0f, -35.0f, 1820.0f, -15.0f }, { 1900.0f, -125.0f, 2090.0f, -105.0f }
            };
        }
    }

    void BattleScene::Update(float deltaTime, const Input& input)
    {
        CrashDiagnostics::SetBattleContext(static_cast<int>(configuredPhase_),
            static_cast<int>(lastExecutedPattern_));
        audio_.Update(deltaTime);
        if (state_ != BattleState::Playing)
        {
            resultTimer_ += deltaTime;
            particles_.Update(deltaTime);
            if (state_ == BattleState::Victory) boss_.Update(deltaTime); else player_.Update(deltaTime);
            if (input.Pressed('R') || input.Pressed(VK_RETURN)) Reset();
            return;
        }

        screenFlashTimer_ = std::max(0.0f, screenFlashTimer_ - deltaTime);

        if (cameraShakeTimer_ > 0.0f)
        {
            cameraShakeTimer_ = std::max(0.0f, cameraShakeTimer_ - deltaTime);
            const float fade = cameraShakeTimer_ > 0.0f ? 1.0f : 0.0f;
            cameraShakeOffset_ = { RandomFloat(-cameraShakeIntensity_, cameraShakeIntensity_) * fade,
                RandomFloat(-cameraShakeIntensity_, cameraShakeIntensity_) * fade };
        }
        else
        {
            cameraShakeOffset_ = {};
            cameraShakeIntensity_ = 0.0f;
        }

        if (hitStopTimer_ > 0.0f)
        {
            hitStopTimer_ = std::max(0.0f, hitStopTimer_ - deltaTime);
            particles_.Update(deltaTime);
            UpdateCamera(deltaTime);
            return;
        }

        elapsed_ += deltaTime;
        particles_.Update(deltaTime);
        player_.HandleInput(input);
        player_.Update(deltaTime);
        UpdateCamera(deltaTime);
#ifdef _DEBUG
        if (input.Pressed(VK_F2)) boss_.DebugAdvancePhase();
        if (input.Pressed(VK_F3)) ExecuteAttack(AttackPattern::NailFan, 0);
        if (input.Pressed(VK_F4)) player_.TakeDamage(1, boss_.Position());
        if (input.Pressed(VK_F5)) EnterResult(BattleState::Victory);
        if (input.Pressed(VK_F6)) EnterResult(BattleState::Defeat);
#endif
        if (player_.HasAbilityRequest())
        {
            const HeroAbilityRequest request = player_.ConsumeAbilityRequest();
            heroAbilities_.push_back(std::make_unique<HeroAbilityEffect>(
                request.type, request.origin, request.facing, request.serial));
        }
        if (player_.AttackSerial() != 0 && player_.AttackSerial() != lastAttackSoundSerial_)
        {
            lastAttackSoundSerial_ = player_.AttackSerial();
            audio_.Play(AudioCue::PlayerSlash);
        }
        boss_.Update(deltaTime);

        if (boss_.Phase() != configuredPhase_)
        {
            configuredPhase_ = boss_.Phase();
            ConfigurePlatforms(configuredPhase_);
            if (configuredPhase_ == BossPhase::ArenaTwo && platforms_.size() > 1)
                player_.PlaceOnPlatform(platforms_[1], 1.25f);
            else if (configuredPhase_ == BossPhase::Ascend && !platforms_.empty())
                player_.PlaceOnPlatform(platforms_.front(), 1.25f);
            hazards_.clear();
            rangeVisuals_.clear();
            heroAbilities_.clear();
            pendingAttacks_.clear();
            if (configuredPhase_ == BossPhase::SpikeWaves) spikeWaveTimer_ = 0.7f;
            else if (configuredPhase_ == BossPhase::Rage)
            {
                audio_.Play(AudioCue::ScreamShort);
                hazards_.push_back(std::make_unique<SpikeWaveHazard>(true, 0.45f, &spikeTexture_, 0.25f, 9999.0f));
                hazards_.push_back(std::make_unique<SpikeWaveHazard>(false, 0.45f, &spikeTexture_, 0.25f, 9999.0f));
            }
            else if (configuredPhase_ == BossPhase::ArenaTwo) audio_.Play(AudioCue::ScreamLong);
            else if (configuredPhase_ == BossPhase::Ascend) audio_.Play(AudioCue::Teleport);
        }
        if (boss_.HasAttackRequest()) ScheduleAttack(boss_.ConsumeAttackRequest());

        for (auto& event : pendingAttacks_) event.delay -= deltaTime;
        for (auto& event : pendingAttacks_)
            if (event.delay <= 0.0f) { ExecuteAttack(event.pattern, event.variant); event.delay = 9999.0f; }
        pendingAttacks_.erase(std::remove_if(pendingAttacks_.begin(), pendingAttacks_.end(),
            [](const PendingAttack& event) { return event.delay > 9000.0f; }), pendingAttacks_.end());

        if (configuredPhase_ == BossPhase::SpikeWaves && !boss_.IsTransitioning())
        {
            spikeWaveTimer_ -= deltaTime;
            if (spikeWaveTimer_ <= 0.0f)
            {
                hazards_.push_back(std::make_unique<SpikeWaveHazard>(spikeFromLeft_, 0.48f, &spikeTexture_, 0.5f, 5.0f));
                spikeFromLeft_ = !spikeFromLeft_;
                spikeWaveTimer_ = 5.6f;
            }
        }

        for (auto& hazard : hazards_)
        {
            hazard->Update(deltaTime, player_.Position());
            if (hazard->DamageVisualReady() && hazard->Hits(player_.Bounds()) &&
                player_.TakeDamage(hazard->Damage(), hazard->Position()))
            {
                hazard->OnHitPlayer();
                particles_.SpawnPlayerHit(player_.Position());
                audio_.Play(AudioCue::PlayerHit);
                StartShake(0.18f, 11.0f);
                screenFlashTimer_ = 0.12f;
                hitStopTimer_ = 0.065f;
            }
        }
        for (auto& visual : rangeVisuals_) visual->Update(deltaTime);
        for (auto& ability : heroAbilities_)
        {
            ability->Update(deltaTime);
            if (ability->CanDamage() && boss_.AttackIntersects(ability->Bounds()))
            {
                if (boss_.TakeDamage(ability->Damage(), ability->Serial(), ability->Position()))
                {
                    ability->MarkHit();
                    particles_.SpawnBossHit(ability->Bounds().Center());
                    audio_.Play(AudioCue::BossHit);
                    StartShake(0.14f, ability->Damage() >= 50 ? 10.0f : 7.0f);
                    screenFlashTimer_ = 0.09f;
                    hitStopTimer_ = 0.05f;
                }
            }
        }
        UpdateCombat();
        hazards_.erase(std::remove_if(hazards_.begin(), hazards_.end(),
            [](const std::unique_ptr<Hazard>& hazard) { return hazard->IsExpired(); }), hazards_.end());
        heroAbilities_.erase(std::remove_if(heroAbilities_.begin(), heroAbilities_.end(),
            [](const std::unique_ptr<HeroAbilityEffect>& ability) { return !ability->IsAlive(); }), heroAbilities_.end());
        rangeVisuals_.erase(std::remove_if(rangeVisuals_.begin(), rangeVisuals_.end(),
            [](const std::unique_ptr<RangeAttackVisual>& visual) { return !visual->IsAlive(); }), rangeVisuals_.end());

        if (!boss_.IsAlive()) EnterResult(BattleState::Victory);
        else if (!player_.IsAlive()) EnterResult(BattleState::Defeat);
    }

    void BattleScene::EnterResult(BattleState result)
    {
        if (state_ != BattleState::Playing) return;
        state_ = result;
        resultTimer_ = 0.0f;
        hazards_.clear();
        rangeVisuals_.clear();
        heroAbilities_.clear();
        pendingAttacks_.clear();
        audio_.StopMusic();
    }

    void BattleScene::UpdateCombat()
    {
        if (player_.IsAttacking() && boss_.AttackIntersects(player_.AttackBounds()))
        {
            const bool hit = boss_.TakeDamage(21, player_.AttackSerial(), player_.Position());
            if (hit)
            {
                particles_.SpawnBossHit(boss_.Bounds().Center());
                player_.GainSoul(11);
                audio_.Play(AudioCue::BossHit);
                StartShake(0.12f, 7.0f);
                screenFlashTimer_ = 0.085f;
                hitStopTimer_ = 0.045f;
                if (player_.CurrentAttackDirection() == AttackDirection::Down) player_.BounceFromDownStrike();
                else player_.RecoilFromNailHit();
            }
        }
    }

    void BattleScene::ScheduleAttack(AttackPattern pattern)
    {
        const bool arenaTwo = configuredPhase_ == BossPhase::ArenaTwo;
        auto add = [this, pattern](float delay, int variant = 0) { pendingAttacks_.push_back({ pattern, delay, variant }); };
        switch (pattern)
        {
        case AttackPattern::NailSweepTop:
            if (configuredPhase_ == BossPhase::Rage) add(0.0f);
            else if (arenaTwo) add(1.0f);
            else { add(0.0f); add(1.5f); add(2.5f); add(3.5f); }
            break;
        case AttackPattern::NailSweepLeft:
        case AttackPattern::NailSweepRight:
            if (arenaTwo) { add(0.0f); add(2.0f); } else { add(0.0f); add(2.0f); add(3.5f); add(5.0f); }
            break;
        case AttackPattern::EyeBeams: add(0.0f, 0); add(arenaTwo ? 1.0f : 1.1f, 1); add(arenaTwo ? 2.0f : 2.2f, 2); break;
        case AttackPattern::BeamSweepLeft:
        case AttackPattern::BeamSweepRight: add(2.0f); break;
        case AttackPattern::Orbs: add(0.2f, 0); add(1.85f, 1); add(3.5f, 2); break;
        default: add(0.0f); break;
        }
    }

    void BattleScene::ExecuteAttack(AttackPattern pattern, int variant)
    {
        lastExecutedPattern_ = pattern;
        CrashDiagnostics::SetBattleContext(static_cast<int>(configuredPhase_), static_cast<int>(pattern));
        particles_.SpawnRadianceCast(boss_.Position());
        screenFlashTimer_ = std::max(screenFlashTimer_, 0.055f);
        switch (pattern)
        {
        case AttackPattern::NailSweepTop:
        case AttackPattern::NailSweepLeft:
        case AttackPattern::NailSweepRight:
            rangeVisuals_.push_back(std::make_unique<RangeAttackVisual>(RangeVisualType::Nail, boss_.Position()));
            audio_.Play(AudioCue::SwordShoot);
            SpawnNailComb(pattern, configuredPhase_ == BossPhase::ArenaTwo);
            break;
        case AttackPattern::EyeBeams:
            rangeVisuals_.push_back(std::make_unique<RangeAttackVisual>(RangeVisualType::EyeBeam, boss_.Position(), 0.56f));
            audio_.Play(AudioCue::LaserPrepare);
            StartShake(0.10f, 4.0f);
            SpawnEyeBurst(variant);
            break;
        case AttackPattern::BeamSweepLeft:
            rangeVisuals_.push_back(std::make_unique<RangeAttackVisual>(RangeVisualType::LightWall, Vec2{ ArenaLeft + 75.0f, 345.0f }, 0.72f));
            audio_.Play(AudioCue::LightWall);
            hazards_.push_back(std::make_unique<LightWallHazard>(true, &beamTexture_, 0.65f));
            break;
        case AttackPattern::BeamSweepRight:
            rangeVisuals_.push_back(std::make_unique<RangeAttackVisual>(RangeVisualType::LightWall, Vec2{ ArenaRight - 75.0f, 345.0f }, 0.72f));
            audio_.Play(AudioCue::LightWall);
            hazards_.push_back(std::make_unique<LightWallHazard>(false, &beamTexture_, 0.65f));
            break;
        case AttackPattern::NailFan:
            rangeVisuals_.push_back(std::make_unique<RangeAttackVisual>(RangeVisualType::Nail, boss_.Position()));
            audio_.Play(AudioCue::SwordCircle);
            SpawnNailFan();
            break;
        case AttackPattern::Orbs:
        {
            rangeVisuals_.push_back(std::make_unique<RangeAttackVisual>(RangeVisualType::Orb, boss_.Position(), 0.90f));
            const float angle = -Pi * 0.5f + (variant - 1) * 0.42f;
            hazards_.push_back(std::make_unique<HomingOrbHazard>(boss_.Position(), Vec2{ std::cos(angle) * 120.0f, std::sin(angle) * 120.0f }, &orbTexture_));
            break;
        }
        case AttackPattern::SpikeWave:
            rangeVisuals_.push_back(std::make_unique<RangeAttackVisual>(RangeVisualType::Spike, player_.Position()));
            hazards_.push_back(std::make_unique<SpikeWaveHazard>(spikeFromLeft_, 0.5f, &spikeTexture_)); break;
        case AttackPattern::AscendBeam:
        {
            StartShake(0.12f, 5.0f);
            const Vec2 delta = player_.Position() - boss_.Position();
            const float aim = std::atan2(delta.y, delta.x) + RandomFloat(-5.0f, 5.0f) * Pi / 180.0f;
            hazards_.push_back(std::make_unique<RadialBeamHazard>(boss_.Position(), aim, 0.65f, &beamTexture_));
            break;
        }
        }
    }

    void BattleScene::SpawnNailComb(AttackPattern direction, bool arenaTwo)
    {
        const bool top = direction == AttackPattern::NailSweepTop;
        const int laneCount = top ? 18 : 9;
        const int nailCount = top ? 12 : 6;
        std::vector<int> lanes(laneCount);
        for (int i = 0; i < laneCount; ++i) lanes[i] = i;
        std::shuffle(lanes.begin(), lanes.end(), RandomEngine());
        lanes.resize(nailCount);
        std::sort(lanes.begin(), lanes.end());
        const float groupShift = top ? RandomFloat(-16.0f, 16.0f) : 0.0f;
        for (const int i : lanes)
        {
            if (top)
            {
                const float x = ArenaLeft + 42.0f + i * (ArenaRight - ArenaLeft - 84.0f) / (laneCount - 1) + groupShift;
                hazards_.push_back(std::make_unique<MovingNailHazard>(Vec2{ x, 20.0f }, Vec2{ 0.0f, 720.0f }, 0.48f + i * 0.018f, &swordTexture_));
            }
            else
            {
                const bool left = direction == AttackPattern::NailSweepLeft;
                const float y = 120.0f + i * (GroundY - 165.0f) / (laneCount - 1);
                const float speed = arenaTwo ? 520.0f : 760.0f;
                hazards_.push_back(std::make_unique<MovingNailHazard>(Vec2{ left ? 12.0f : WindowWidth - 12.0f, y },
                    Vec2{ left ? speed : -speed, 0.0f }, 0.5f + i * 0.02f, &swordTexture_, true));
            }
        }
    }

    void BattleScene::SpawnEyeBurst(int burstIndex)
    {
        const float base = RandomFloat(0.0f, 2.0f * Pi) + burstIndex * RandomFloat(10.0f, 30.0f) * Pi / 180.0f;
        for (int i = 0; i < 8; ++i)
            hazards_.push_back(std::make_unique<RadialBeamHazard>(boss_.Position(), base + i * Pi / 4.0f, 0.52f, &beamTexture_));
    }

    void BattleScene::SpawnNailFan()
    {
        const float base = RandomFloat(0.0f, 2.0f * Pi);
        for (int i = 0; i < 12; ++i)
        {
            const float angle = base + i * 2.0f * Pi / 12.0f;
            hazards_.push_back(std::make_unique<MovingNailHazard>(boss_.Position(),
                Vec2{ std::cos(angle) * 560.0f, std::sin(angle) * 560.0f }, 0.5f, &swordTexture_, std::fabs(std::cos(angle)) > 0.7f));
        }
    }

    void BattleScene::SpawnOrbs() {}

    void BattleScene::Draw() const
    {
        setfillcolor(RGB(14, 14, 22));
        solidrectangle(0, 0, WindowWidth, WindowHeight);
        POINT previousOrigin{};
        SetViewportOrgEx(GetImageHDC(), static_cast<int>(cameraOffset_.x),
            static_cast<int>(cameraOffset_.y), &previousOrigin);
        DrawBackground();
        particles_.DrawBackground();
        DrawPlatforms();
        // level407 Radiance/Halo local transform (-0.15, 1.54), color alpha
        // 0.622. Unity Y points up, while EasyX Y points down.
        if (sunDialTexture_.IsLoaded())
            sunDialTexture_.DrawCentered(boss_.Position().x - 3.2f,
                boss_.Position().y - 32.85f, 159);
        for (const auto& visual : rangeVisuals_) visual->Draw();
        for (const auto& hazard : hazards_) hazard->Draw();
        boss_.Draw();
        for (const auto& ability : heroAbilities_) ability->Draw();
        player_.Draw();
        particles_.DrawForeground();
        SetViewportOrgEx(GetImageHDC(), previousOrigin.x, previousOrigin.y, nullptr);
        if (screenFlashTimer_ > 0.0f && screenFlashTexture_.IsLoaded())
        {
            const unsigned char alpha = static_cast<unsigned char>(
                std::min(72.0f, screenFlashTimer_ * 900.0f));
            screenFlashTexture_.DrawCentered(WindowWidth * 0.5f, WindowHeight * 0.5f, alpha);
        }
        if (state_ == BattleState::Playing) DrawHud();
        else DrawResultOverlay();
    }

    void BattleScene::StartShake(float duration, float intensity)
    {
        cameraShakeTimer_ = std::max(cameraShakeTimer_, duration);
        cameraShakeIntensity_ = std::max(cameraShakeIntensity_, intensity);
    }

    void BattleScene::UpdateCamera(float deltaTime)
    {
        // Even the sealed first arena has a restrained dead-zone follow, while
        // later wide/vertical phases unlock the full world camera.
        Vec2 target{ std::clamp(player_.Position().x, 560.0f, 720.0f),
            std::clamp(player_.Position().y, 330.0f, 390.0f) };
        if (configuredPhase_ == BossPhase::ArenaTwo || configuredPhase_ == BossPhase::Ascend)
        {
            target.x = std::clamp(player_.Position().x, WindowWidth * 0.5f,
                ExtendedWorldRight - WindowWidth * 0.5f);
            if (configuredPhase_ == BossPhase::Ascend)
                target.y = std::clamp(player_.Position().y, -180.0f, WindowHeight * 0.5f);
            else target.y = WindowHeight * 0.5f;
        }
        const float blend = 1.0f - std::exp(-deltaTime * 4.8f);
        cameraCenter_.x += (target.x - cameraCenter_.x) * blend;
        cameraCenter_.y += (target.y - cameraCenter_.y) * blend;
        cameraOffset_ = { WindowWidth * 0.5f - cameraCenter_.x + cameraShakeOffset_.x,
            WindowHeight * 0.5f - cameraCenter_.y + cameraShakeOffset_.y };
    }

    void BattleScene::DrawBackground() const
    {
        setfillcolor(RGB(22, 23, 34));
        solidrectangle(-400, -500, static_cast<int>(ExtendedWorldRight + 400.0f), WindowHeight + 300);
        for (float x = 640.0f; x < ExtendedWorldRight + 640.0f; x += 1280.0f)
            if (arenaTopTexture_.IsLoaded()) arenaTopTexture_.DrawCentered(x, 85.0f, 230);
        if (arenaLeftTexture_.IsLoaded()) arenaLeftTexture_.DrawCentered(105.0f, 370.0f, 215);
        if (arenaRightTexture_.IsLoaded())
        {
            arenaRightTexture_.DrawCentered(1160.0f, 365.0f, 190);
            arenaRightTexture_.DrawCentered(2050.0f, 260.0f, 215, true);
        }
        for (int i = 0; i < 22; ++i)
        {
            const float drift = std::fmod(elapsed_ * (8.0f + i % 3 * 3.0f) + i * 173.0f,
                ExtendedWorldRight + 400.0f) - 200.0f;
            if (cloudTexture_.IsLoaded()) cloudTexture_.DrawCentered(drift, 430.0f + (i % 6) * 47.0f,
                static_cast<unsigned char>(64 + i % 4 * 22), (i & 1) != 0);
        }
        setfillcolor(RGB(17, 18, 27));
        solidrectangle(-300, static_cast<int>(GroundY + 44), static_cast<int>(ExtendedWorldRight + 300.0f), WindowHeight + 300);
    }

    void BattleScene::DrawPlatforms() const
    {
        for (const RectF& platform : platforms_)
        {
            const Texture* image = platform.Width() > 260.0f ? &platformWideTexture_ :
                (platform.Width() < 195.0f ? &platformSmallTexture_ : &platformThickTexture_);
            if (!image->IsLoaded()) continue;
            // Collision uses platform.top as the walkable surface. Anchor the
            // first opaque row of each extracted sprite to that same Y instead
            // of applying one fixed offset to differently sized textures.
            const float transparentTop = image == &platformThickTexture_ ? 2.0f : 0.0f;
            const float drawY = platform.top + image->Height() * 0.5f - transparentTop;
            if (platform.Width() > 450.0f)
            {
                const int tiles = static_cast<int>(std::ceil(platform.Width() / 260.0f));
                for (int i = 0; i < tiles; ++i)
                    image->DrawCentered(platform.left + (i + 0.5f) * platform.Width() / tiles, drawY);
            }
            else image->DrawCentered(platform.Center().x, drawY);
        }
    }

    void BattleScene::DrawHud() const
    {
        setbkmode(TRANSPARENT);
        settextstyle(16, 0, L"Segoe UI");
        settextcolor(RGB(184, 184, 194));
        outtextxy(18, 654, L"Q: \u805a\u96c6 1 \u79d2\uff0c\u6d88\u8017 33 \u7075\u9b42\u6062\u590d 1 \u683c\u9762\u5177");
        for (int i = 0; i < player_.MaxHealth(); ++i)
            if (i < player_.Health() && maskTexture_.IsLoaded()) maskTexture_.DrawCentered(42.0f + i * 38.0f, 48.0f);
        setfillcolor(RGB(31, 31, 42));
        solidrectangle(24, 78, 164, 92);
        setfillcolor(RGB(238, 238, 244));
        solidrectangle(26, 80, 26 + static_cast<int>(136.0f * player_.Soul() / player_.MaxSoul()), 90);
        setbkmode(TRANSPARENT);
        settextstyle(16, 0, L"Segoe UI");
        settextcolor(RGB(184, 184, 194));
        outtextxy(18, 678, L"A/D 移动  Space/K 跳跃  Shift/L 黑冲  J/Z 攻击/蓄力  F/X 法术  C 超冲");
        settextstyle(18, 0, L"Segoe UI Semibold");
        settextcolor(player_.DebugInvincible() ? RGB(255, 224, 122) : RGB(138, 138, 150));
        outtextxy(1110, 22, player_.DebugInvincible() ? L"F1 无敌：开" : L"F1 无敌：关");
        return;
#if 0
        setbkmode(TRANSPARENT);
        settextstyle(16, 0, L"Segoe UI");
        settextcolor(RGB(184, 184, 194));
        outtextxy(24, 682, L"A/D 移动   Space/K 跳跃   Shift/L 冲刺   J/Z 攻击");
#endif
    }

    void BattleScene::DrawResultOverlay() const
    {
        const float reveal = Clamp01(resultTimer_ / 0.55f);
        const float lift = (1.0f - reveal) * 28.0f;
        const unsigned char fade = static_cast<unsigned char>(255.0f * reveal);
        const bool victory = state_ == BattleState::Victory;

        if (resultDimTexture_.IsLoaded())
            resultDimTexture_.DrawStretched(0, 0, WindowWidth, WindowHeight,
                static_cast<unsigned char>(220.0f * reveal));

        const float pulse = 0.5f + 0.5f * std::sin(resultTimer_ * 2.2f);
        if (victory)
        {
            if (sunDialTexture_.IsLoaded())
                sunDialTexture_.DrawCentered(640.0f, 272.0f + lift,
                    static_cast<unsigned char>((72.0f + pulse * 36.0f) * reveal));
            if (resultDeathBurstTexture_.IsLoaded())
                resultDeathBurstTexture_.DrawCentered(640.0f, 275.0f + lift,
                    static_cast<unsigned char>(105.0f * reveal));
        }
        else
        {
            if (resultGlowTexture_.IsLoaded())
                resultGlowTexture_.DrawCentered(640.0f, 265.0f + lift,
                    static_cast<unsigned char>((90.0f + pulse * 55.0f) * reveal));
            if (maskTexture_.IsLoaded())
                maskTexture_.DrawCentered(640.0f, 265.0f + lift, fade);
        }

        if (reveal < 0.18f) return;
        setbkmode(TRANSPARENT);
        const COLORREF accent = victory ? RGB(250, 235, 173) : RGB(196, 205, 225);
        setlinecolor(accent);
        line(372, static_cast<int>(345 + lift), 552, static_cast<int>(345 + lift));
        line(728, static_cast<int>(345 + lift), 908, static_cast<int>(345 + lift));
        setfillcolor(accent);
        solidrectangle(635, static_cast<int>(340 + lift), 645, static_cast<int>(350 + lift));

        auto drawCenteredText = [](int y, const wchar_t* text)
        {
            outtextxy((WindowWidth - textwidth(text)) / 2, y, text);
        };
        settextcolor(accent);
        settextstyle(52, 0, L"Microsoft YaHei UI Semibold");
        drawCenteredText(static_cast<int>(365 + lift), victory ? L"胜 利" : L"战 败");

        settextstyle(20, 0, L"Microsoft YaHei UI");
        settextcolor(victory ? RGB(224, 215, 181) : RGB(176, 184, 202));
        drawCenteredText(static_cast<int>(438 + lift),
            victory ? L"光芒消散，梦境归于寂静" : L"梦境尚未终结");

        wchar_t timeText[64]{};
        const int totalSeconds = static_cast<int>(elapsed_);
        swprintf_s(timeText, L"挑战时间  %02d:%02d", totalSeconds / 60, totalSeconds % 60);
        settextstyle(16, 0, L"Segoe UI");
        settextcolor(RGB(137, 140, 151));
        drawCenteredText(static_cast<int>(478 + lift), timeText);

        settextstyle(21, 0, L"Microsoft YaHei UI");
        settextcolor(RGB(236, 232, 214));
        drawCenteredText(static_cast<int>(548 + lift), L"R / Enter   重新挑战");
        settextstyle(17, 0, L"Microsoft YaHei UI");
        settextcolor(RGB(153, 155, 165));
        drawCenteredText(static_cast<int>(590 + lift), L"Esc   返回主菜单");
    }
}
