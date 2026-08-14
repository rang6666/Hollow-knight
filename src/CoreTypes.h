#pragma once

#include <algorithm>
#include <cmath>
#include <random>

namespace radiance
{
    constexpr int WindowWidth = 1280;
    constexpr int WindowHeight = 720;
    constexpr float ArenaLeft = 54.0f;
    constexpr float ArenaRight = 1226.0f;
    constexpr float ExtendedWorldRight = 2180.0f;
    constexpr float GroundY = 634.0f;

    struct Vec2
    {
        float x = 0.0f;
        float y = 0.0f;

        Vec2 operator+(const Vec2& rhs) const { return { x + rhs.x, y + rhs.y }; }
        Vec2 operator-(const Vec2& rhs) const { return { x - rhs.x, y - rhs.y }; }
        Vec2 operator*(float value) const { return { x * value, y * value }; }
        Vec2& operator+=(const Vec2& rhs) { x += rhs.x; y += rhs.y; return *this; }
        Vec2& operator*=(float value) { x *= value; y *= value; return *this; }

        float Length() const { return std::sqrt(x * x + y * y); }
        Vec2 Normalized() const
        {
            const float length = Length();
            return length > 0.0001f ? Vec2{ x / length, y / length } : Vec2{};
        }
    };

    struct RectF
    {
        float left = 0.0f;
        float top = 0.0f;
        float right = 0.0f;
        float bottom = 0.0f;

        float Width() const { return right - left; }
        float Height() const { return bottom - top; }
        Vec2 Center() const { return { (left + right) * 0.5f, (top + bottom) * 0.5f }; }

        bool Intersects(const RectF& rhs) const
        {
            return left < rhs.right && right > rhs.left && top < rhs.bottom && bottom > rhs.top;
        }

        bool IntersectsCircle(const Vec2& center, float radius) const
        {
            const float nearestX = std::clamp(center.x, left, right);
            const float nearestY = std::clamp(center.y, top, bottom);
            const float dx = center.x - nearestX;
            const float dy = center.y - nearestY;
            return dx * dx + dy * dy <= radius * radius;
        }
    };

    inline float MoveTowards(float current, float target, float maxDelta)
    {
        if (std::fabs(target - current) <= maxDelta) return target;
        return current + (target > current ? maxDelta : -maxDelta);
    }

    inline float Clamp01(float value)
    {
        return std::clamp(value, 0.0f, 1.0f);
    }

    inline std::mt19937& RandomEngine()
    {
        static std::mt19937 engine{ std::random_device{}() };
        return engine;
    }

    inline float RandomFloat(float minValue, float maxValue)
    {
        return std::uniform_real_distribution<float>(minValue, maxValue)(RandomEngine());
    }

    inline int RandomInt(int minValue, int maxValue)
    {
        return std::uniform_int_distribution<int>(minValue, maxValue)(RandomEngine());
    }
}
