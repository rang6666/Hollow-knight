#pragma once

#include "CoreTypes.h"

namespace radiance
{
    class Entity
    {
    public:
        virtual ~Entity() = default;
        virtual void Update(float deltaTime) = 0;
        virtual void Draw() const = 0;
        virtual RectF Bounds() const = 0;

        const Vec2& Position() const { return position_; }
        bool IsAlive() const { return alive_; }

    protected:
        Vec2 position_{};
        bool alive_ = true;
    };
}
