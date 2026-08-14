#pragma once

#include "Assets.h"
#include "CoreTypes.h"

#include <array>
#include <vector>

namespace radiance
{
    class ParticleSystem final
    {
    public:
        ParticleSystem();
        void Reset();
        void Update(float deltaTime);
        void SpawnBossHit(const Vec2& position);
        void SpawnPlayerHit(const Vec2& position);
        void SpawnRadianceCast(const Vec2& position);
        void DrawBackground() const;
        void DrawForeground() const;

    private:
        enum class Kind { DreamOne, DreamThree, WhiteHit, StunImpact, RadianceCast };
        struct Particle
        {
            Kind kind = Kind::DreamOne;
            Vec2 position{};
            Vec2 velocity{};
            float life = 1.0f;
            float maxLife = 1.0f;
            float angle = 0.0f;
            int variant = 0;
        };

        AnimationClip dreamOneAnimation_;
        AnimationClip dreamThreeAnimation_;
        AnimationClip whiteHitAnimation_;
        std::array<Texture, 7> stunImpactTextures_;
        Texture radianceCastTexture_;
        Texture radianceCastLargeTexture_;
        std::vector<Particle> particles_;
    };
}
