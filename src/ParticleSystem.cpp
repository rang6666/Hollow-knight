#include "ParticleSystem.h"

#include <algorithm>
#include <string>

namespace radiance
{
    ParticleSystem::ParticleSystem()
    {
        dreamOneAnimation_.LoadSequence(L"assets/effects/particles/dream_particle_01", 3, 42, 42, 9.0f);
        dreamThreeAnimation_.LoadSequence(L"assets/effects/particles/dream_particle_03", 6, 34, 34, 12.0f);
        whiteHitAnimation_.LoadSequence(L"assets/effects/particles/white_hit_particle", 3, 22, 28, 24.0f);
        for (int i = 0; i < static_cast<int>(stunImpactTextures_.size()); ++i)
        {
            const std::wstring path = L"assets/effects/particles/stun_impact_0" + std::to_wstring(i) + L".png";
            stunImpactTextures_[i].Load(path, 86, 76);
        }
        radianceCastTexture_.Load(L"assets/stage/radiant_sun.png", 180, 180);
        radianceCastLargeTexture_.Load(L"assets/stage/radiant_sun.png", 260, 260);
        Reset();
    }

    void ParticleSystem::Reset()
    {
        particles_.clear();
        for (int i = 0; i < 30; ++i)
        {
            Particle particle;
            particle.kind = i % 3 == 0 ? Kind::DreamOne : Kind::DreamThree;
            particle.position = { RandomFloat(20.0f, ExtendedWorldRight - 20.0f), RandomFloat(-180.0f, GroundY) };
            particle.velocity = { RandomFloat(-7.0f, 7.0f), RandomFloat(-22.0f, -8.0f) };
            particle.life = particle.maxLife = 9999.0f;
            particle.angle = RandomFloat(0.0f, 6.2831853f);
            particles_.push_back(particle);
        }
    }

    void ParticleSystem::Update(float deltaTime)
    {
        dreamOneAnimation_.Update(deltaTime);
        dreamThreeAnimation_.Update(deltaTime);
        whiteHitAnimation_.Update(deltaTime);
        for (Particle& particle : particles_)
        {
            particle.position += particle.velocity * deltaTime;
            if (particle.maxLife < 100.0f) particle.life -= deltaTime;
            if (particle.kind == Kind::DreamOne || particle.kind == Kind::DreamThree)
            {
                if (particle.position.y < -40.0f)
                {
                    particle.position.y = GroundY + RandomFloat(10.0f, 90.0f);
                    particle.position.x = RandomFloat(20.0f, ExtendedWorldRight - 20.0f);
                }
                if (particle.position.x < -40.0f) particle.position.x = ExtendedWorldRight + 35.0f;
                if (particle.position.x > ExtendedWorldRight + 40.0f) particle.position.x = -35.0f;
            }
        }
        particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
            [](const Particle& particle) { return particle.life <= 0.0f; }), particles_.end());
    }

    void ParticleSystem::SpawnBossHit(const Vec2& position)
    {
        Particle flash;
        flash.kind = Kind::StunImpact;
        flash.position = position;
        flash.life = flash.maxLife = 0.16f;
        flash.angle = RandomFloat(0.0f, 6.2831853f);
        flash.variant = RandomInt(0, 6);
        particles_.push_back(flash);

        whiteHitAnimation_.Reset();
        for (int i = 0; i < 9; ++i)
        {
            const float angle = RandomFloat(0.0f, 6.2831853f);
            const float speed = RandomFloat(120.0f, 310.0f);
            Particle spark;
            spark.kind = Kind::WhiteHit;
            spark.position = position + Vec2{ RandomFloat(-14.0f, 14.0f), RandomFloat(-14.0f, 14.0f) };
            spark.velocity = { std::cos(angle) * speed, std::sin(angle) * speed };
            spark.life = spark.maxLife = RandomFloat(0.14f, 0.24f);
            spark.angle = angle;
            particles_.push_back(spark);
        }
    }

    void ParticleSystem::SpawnPlayerHit(const Vec2& position)
    {
        whiteHitAnimation_.Reset();
        for (int i = 0; i < 12; ++i)
        {
            const float angle = RandomFloat(0.0f, 6.2831853f);
            const float speed = RandomFloat(150.0f, 360.0f);
            Particle spark;
            spark.kind = Kind::WhiteHit;
            spark.position = position;
            spark.velocity = { std::cos(angle) * speed, std::sin(angle) * speed };
            spark.life = spark.maxLife = RandomFloat(0.16f, 0.28f);
            spark.angle = angle;
            particles_.push_back(spark);
        }
    }

    void ParticleSystem::SpawnRadianceCast(const Vec2& position)
    {
        Particle cast;
        cast.kind = Kind::RadianceCast;
        cast.position = position;
        cast.life = cast.maxLife = 0.68f;
        cast.angle = RandomFloat(-0.20f, 0.20f);
        particles_.push_back(cast);
    }

    void ParticleSystem::DrawBackground() const
    {
        for (const Particle& particle : particles_)
        {
            if (particle.kind == Kind::DreamOne)
                dreamOneAnimation_.DrawRotatedCentered(particle.position.x, particle.position.y, particle.angle, 72);
            else if (particle.kind == Kind::DreamThree)
                dreamThreeAnimation_.DrawRotatedCentered(particle.position.x, particle.position.y, particle.angle, 62);
        }
    }

    void ParticleSystem::DrawForeground() const
    {
        for (const Particle& particle : particles_)
        {
            const float ratio = std::clamp(particle.life / particle.maxLife, 0.0f, 1.0f);
            const unsigned char alpha = static_cast<unsigned char>(255.0f * ratio);
            if (particle.kind == Kind::WhiteHit)
                whiteHitAnimation_.DrawRotatedCentered(particle.position.x, particle.position.y, particle.angle, alpha);
            else if (particle.kind == Kind::StunImpact)
                stunImpactTextures_[particle.variant].DrawRotatedCentered(
                    particle.position.x, particle.position.y, particle.angle, alpha);
            else if (particle.kind == Kind::RadianceCast)
            {
                const unsigned char outerAlpha = static_cast<unsigned char>(210.0f * ratio);
                radianceCastLargeTexture_.DrawRotatedCentered(
                    particle.position.x, particle.position.y, -particle.angle, outerAlpha);
                radianceCastTexture_.DrawRotatedCentered(
                    particle.position.x, particle.position.y, particle.angle, alpha);
            }
        }
    }
}
