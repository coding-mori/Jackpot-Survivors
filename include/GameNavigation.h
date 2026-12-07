#pragma once

#include "vec2.h"
#include <vector>

struct ObstacleBounds {
    float left, top, right, bottom;
    bool operator==(const ObstacleBounds&) const = default;
};



// One graph per collider size. A vertex is a world-space corner around a solid.
class GameNavigation {
public:
    vec2 m_halfSize;
    GameNavigation(vec2 worldSize, vec2 actorHalfSize, const std::vector<ObstacleBounds>& walls);
    bool canStand(vec2 point) const;
    bool clearSegment(vec2 from, vec2 to) const;
    vec2 nearestGoal(vec2 desired) const;
    vec2 slide(vec2 from, vec2 displacement) const;
    // Reverse order so that following an arrived waypoint only needs pop_back().
    std::vector<vec2> route(vec2 start, vec2 target) const;

private:
    bool m_fitsGame;
    ObstacleBounds m_bounds;
    std::vector<ObstacleBounds> m_solids;
    std::vector<vec2> m_corners;
    std::vector<std::vector<int>> m_connections;
};
