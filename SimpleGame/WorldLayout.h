#pragma once
#include "Actor.h"
#include <cmath>
#include <algorithm>

namespace game
{
// Existing neighbourhood layouts keep their local coordinates on one shared ground.
inline Vector2 RegionOrigin(int region)
{
    static const Vector2 origins[] = {{0, 0}, {-1400, 0}, {0, -1200}, {0, 1200}, {1400, 0}};
    return origins[(std::max)(0, (std::min)(4, region))];
}

inline Vector2 WorldPoint(int region, Vector2 local)
{
    const auto o = RegionOrigin(region);
    return {o.x + local.x, o.y + local.y};
}

constexpr float WorldLimitX = 2100, WorldLimitY = 1800;

inline bool InsideWorld(Vector2 p)
{
    return std::isfinite(p.x) && std::isfinite(p.y) && std::abs(p.x) <= WorldLimitX &&
           std::abs(p.y) <= WorldLimitY;
}

inline int NeighborhoodAt(Vector2 p)
{
    int best = 0;
    float distance = 1e30f;
    for (int i = 0; i < 5; ++i)
    {
        const auto o = RegionOrigin(i);
        const float d = (p.x - o.x) * (p.x - o.x) + (p.y - o.y) * (p.y - o.y);
        if (d < distance)
        {
            distance = d;
            best = i;
        }
    }
    return best;
}

class CameraZoom
{
  public:
    static constexpr float Default = 1.5f, Minimum = .65f, Maximum = 2.4f;
    float current = Default, target = Default;

    void Scroll(double steps)
    {
        if (!std::isfinite(steps))
        {
            return;
        }
        target =
            (std::max)(Minimum,
                       (std::min)(Maximum,
                                  target * static_cast<float>(std::pow(
                                               1.13, (std::max)(-20.0, (std::min)(20.0, steps))))));
    }

    void Update(float seconds)
    {
        if (!std::isfinite(seconds) || seconds <= 0)
        {
            return;
        }
        current += (target - current) * (1 - std::exp(-12 * seconds));
        current = (std::max)(Minimum, (std::min)(Maximum, current));
    }
};
} // namespace game
