#pragma once
#include "Actor.h"
#include <cmath>
#include <algorithm>
#include <vector>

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

// One placement list supplies both rendered trees and ground-level trunk collision.
struct WorldTree
{
    Vector2 position;
    float sx, sy, sz, yaw;
};
inline const std::vector<WorldTree> &WorldTrees()
{
    static const std::vector<WorldTree> trees = [] {
        std::vector<WorldTree> result;
        for (int map=0; map<5; ++map)
        {
            const auto o=RegionOrigin(map);
            for(int side : {-1,1})
            {
                for(int k=0;k<4;++k)
                {
                    result.push_back({{o.x+side*(586.f+(k%2)*12),o.y-350+k*240},
                                      .85f,.85f,.85f+(k%3)*.08f,k*.73f+side});
                    result.push_back({{o.x+side*(80.f+k*135),o.y+465},
                                      .75f,.8f,.85f+(k%2)*.12f,0});
                }
            }
            if(map==3) for(int x=-1;x<=1;++x)
                result.push_back({{o.x+x*150.f,o.y+355},.73f,.73f,.75f,0});
        }
        for(int side : {-1,1}) for(int n=-8;n<=8;++n)
        {
            result.push_back({{side*2250.f,n*210.f},.85f,.9f,1,0});
            result.push_back({{n*250.f,side*1950.f},.9f,.85f,1.05f,0});
            result.push_back({{side*2450.f,n*210.f+80},1,1,1.1f,0});
            result.push_back({{n*250.f+80,side*2150.f},1,1,1.1f,0});
        }
        return result;
    }();
    return trees;
}
inline bool TreeBlocks(Vector2 point,float bodyRadius)
{
    for(const auto &tree:WorldTrees())
    {
        // Source mesh trunk radius is .13 metres; leaves and branches are passable.
        const float rx=13*tree.sx+bodyRadius,ry=13*tree.sy+bodyRadius;
        const float dx=point.x-tree.position.x,dy=point.y-tree.position.y;
        if(std::fabs(dx)<rx && std::fabs(dy)<ry && dx*dx/(rx*rx)+dy*dy/(ry*ry)<1) return true;
    }
    return false;
}
constexpr float PersonBodyRadius=14;
inline bool ApproachesPerson(Vector2 from,Vector2 to,Vector2 center,float clearance=2*PersonBodyRadius)
{
    const float dx=to.x-from.x,dy=to.y-from.y;
    const float ox=from.x-center.x,oy=from.y-center.y;
    const float travel=dx*dx+dy*dy,initial=ox*ox+oy*oy;
    if(travel<.000001f) return initial<clearance*clearance;
    // A legacy save or an interaction fixture may start overlapped: allow stepping out.
    if(initial<clearance*clearance && ox*dx+oy*dy>=0) return false;
    const float t=(std::max)(0.f,(std::min)(1.f,-(ox*dx+oy*dy)/travel));
    const float x=ox+dx*t,y=oy+dy*t;
    return x*x+y*y<clearance*clearance;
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

struct MinimapPoint { Vector2 offset;bool edge=false; };
// North-up, player-relative coordinates; distant icons stay at the edge in their direction.
inline MinimapPoint ProjectMinimap(Vector2 player,Vector2 target,float halfWidth=68,float halfHeight=46)
{
    MinimapPoint result;
    result.offset={(target.x-player.x)*.04f,-(target.y-player.y)*.04f};
    const float overflow=(std::max)(std::fabs(result.offset.x)/halfWidth,std::fabs(result.offset.y)/halfHeight);
    if(overflow>1) { result.offset.x/=overflow;result.offset.y/=overflow;result.edge=true; }
    return result;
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
