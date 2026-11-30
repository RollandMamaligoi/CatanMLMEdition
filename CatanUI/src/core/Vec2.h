#pragma once

#include <cmath>

namespace catan::ui
{

struct Vec2
{
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2 operator+(Vec2 other) const
    {
        return {x + other.x, y + other.y};
    }
    constexpr Vec2 operator-(Vec2 other) const
    {
        return {x - other.x, y - other.y};
    }
    constexpr Vec2 operator*(float factor) const
    {
        return {x * factor, y * factor};
    }
    constexpr Vec2 operator/(float divisor) const
    {
        return {x / divisor, y / divisor};
    }
};

inline float Dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

inline float Length(Vec2 v)
{
    return std::sqrt(Dot(v, v));
}

inline Vec2 Normalized(Vec2 v)
{
    const float length = Length(v);
    return length > 0.0f ? v / length : Vec2{};
}

inline Vec2 Lerp(Vec2 from, Vec2 to, float t)
{
    return from + (to - from) * t;
}

inline Vec2 Perpendicular(Vec2 v)
{
    return {-v.y, v.x};
}

inline Vec2 DirectionFromAngle(float radians)
{
    return {std::cos(radians), std::sin(radians)};
}

inline float DistanceToSegment(Vec2 point, Vec2 from, Vec2 to)
{
    const Vec2 segment = to - from;
    const float lengthSquared = Dot(segment, segment);
    if (lengthSquared <= 0.0f)
    {
        return Length(point - from);
    }
    float t = Dot(point - from, segment) / lengthSquared;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return Length(point - (from + segment * t));
}

struct Rect
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    constexpr Vec2 Min() const
    {
        return {x, y};
    }
    constexpr Vec2 Max() const
    {
        return {x + width, y + height};
    }
    constexpr Vec2 Size() const
    {
        return {width, height};
    }
    constexpr Vec2 Center() const
    {
        return {x + width * 0.5f, y + height * 0.5f};
    }
    constexpr bool Contains(Vec2 point) const
    {
        return point.x >= x && point.x <= x + width && point.y >= y && point.y <= y + height;
    }
};

} // namespace catan::ui
