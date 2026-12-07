#include "../include/GameNavigation.h"

#include <algorithm>
#include <cmath>
#include <limits>


static bool inside(vec2 point, const ObstacleBounds& bounds) {
    return point.x > bounds.left && point.x < bounds.right && point.y > bounds.top && point.y < bounds.bottom;
}

static vec2 clampTo(vec2 point, const ObstacleBounds& bounds) {
    return {std::clamp(point.x, bounds.left, bounds.right), std::clamp(point.y, bounds.top, bounds.bottom)};
}

static bool intersectAxis(double pos, double end, double low, double high, double& enter, double& leave) {
    const double delta = end - pos;
    if (delta == 0) return pos > low && pos < high;
    double first = (low-pos) / delta;
    double last = (high-pos) / delta;
    if (first > last) std::swap(first, last);
    enter = std::max(enter, first);
    leave = std::min(leave, last);
    return enter < leave;
}

// Intersect the segment with the OPEN interior. Sliding along a face is legal.
static bool crosses(vec2 start, vec2 end, const ObstacleBounds& wall) {
    double enter = 0, leave = 1;
    return intersectAxis(start.x, end.x, wall.left, wall.right, enter, leave) &&
           intersectAxis(start.y, end.y, wall.top, wall.bottom, enter, leave);
}
static float pointDistance(vec2 start, vec2 end) { return (start-end).length(); }

GameNavigation::GameNavigation(vec2 size, vec2 half, const std::vector<ObstacleBounds>& walls)
    : m_halfSize(half), m_bounds{half.x, half.y, size.x-half.x, size.y-half.y} {
    m_fitsGame = half.x > 0 && half.y > 0 && m_bounds.right >= m_bounds.left && m_bounds.bottom >= m_bounds.top;
    if (!m_fitsGame) return;
    for (const ObstacleBounds& wall : walls) {
        m_solids.push_back({wall.left-half.x, wall.top-half.y, wall.right+half.x, wall.bottom+half.y});
    }
    for (const auto& bounds : m_solids) {
        for (vec2 point : {vec2(bounds.left,bounds.top), vec2(bounds.right,bounds.top), vec2(bounds.right,bounds.bottom), vec2(bounds.left,bounds.bottom)}) {
            if (canStand(point) && std::find(m_corners.begin(), m_corners.end(), point) == m_corners.end())
                m_corners.push_back(point);
        }
    }
    m_connections.resize(m_corners.size());
    for (std::size_t cornerIndex = 0; cornerIndex < m_corners.size(); ++cornerIndex) {
        for (std::size_t neighborIndex = 0; neighborIndex < cornerIndex; ++neighborIndex) {
            if (clearSegment(m_corners[cornerIndex], m_corners[neighborIndex])) {
                m_connections[cornerIndex].push_back(static_cast<int>(neighborIndex));
                m_connections[neighborIndex].push_back(static_cast<int>(cornerIndex));
            }
        }
    }
}

bool GameNavigation::canStand(vec2 point) const {
    if (!m_fitsGame) return false;
    if (point.x < m_bounds.left || point.x > m_bounds.right || point.y < m_bounds.top || point.y > m_bounds.bottom) return false;
    for (const ObstacleBounds& wall : m_solids) {
        if (inside(point, wall)) return false;
    }
    return true;
}

bool GameNavigation::clearSegment(vec2 from, vec2 to) const {
    if (!canStand(from) || !canStand(to)) return false;
    for (const ObstacleBounds& wall : m_solids) {
        if (crosses(from, to, wall)) return false;
    }
    return true;
}

vec2 GameNavigation::nearestGoal(vec2 desired) const {
    if (!m_fitsGame) return desired;
    vec2 goal = clampTo(desired, m_bounds);
    if (canStand(goal)) return goal;
    // A larger enemy may need to stop beside the player at a wall.
    std::vector<vec2> candidates = m_corners;
    for (const ObstacleBounds& wall : m_solids) {
        vec2 near = clampTo(goal, wall);
        candidates.push_back({wall.left, near.y});
        candidates.push_back({wall.right, near.y});
        candidates.push_back({near.x, wall.top});
        candidates.push_back({near.x, wall.bottom});
    }
    float bestDistance = std::numeric_limits<float>::max();
    for (vec2 point : candidates) {
        point = clampTo(point, m_bounds);
        float distance = pointDistance(point, desired);
        if (canStand(point) && distance < bestDistance) {
            goal = point;
            bestDistance = distance;
        }
    }
    return goal;
}

vec2 GameNavigation::slide(vec2 from, vec2 delta) const {
    if (!m_fitsGame) return from;
    vec2 end = clampTo(from+delta, m_bounds);
    for (const auto& wall : m_solids) {
        if (from.y <= wall.top || from.y >= wall.bottom) continue;
        if (from.x <= wall.left && end.x > wall.left) end.x = wall.left;
        if (from.x >= wall.right && end.x < wall.right) end.x = wall.right;
    }
    for (const auto& wall : m_solids) {
        if (end.x <= wall.left || end.x >= wall.right) continue;
        if (from.y <= wall.top && end.y > wall.top) end.y = wall.top;
        if (from.y >= wall.bottom && end.y < wall.bottom) end.y = wall.bottom;
    }
    return end;
}

std::vector<vec2> GameNavigation::route(vec2 start, vec2 target) const {
    target = nearestGoal(target);
    if (!canStand(start) || !canStand(target)) return {};
    if (clearSegment(start, target)) return {target};
    // A* on wall corners. A simple loop picks the next corner to visit.
    const int goal = static_cast<int>(m_corners.size());
    std::vector<vec2> points = m_corners;
    points.push_back(target);
    const float unvisited = std::numeric_limits<float>::max();
    std::vector<float> cost(points.size(), unvisited);
    std::vector<int> parent(points.size(), -1);
    std::vector<bool> visited(points.size(), false);
    for (int i = 0; i < goal; ++i) {
        if (clearSegment(start, points[i])) cost[i] = pointDistance(start, points[i]);
    }

    while (true) {
        int current = -1;
        float best = unvisited;
        for (int i = 0; i <= goal; ++i) {
            if (visited[i] || cost[i] == unvisited) continue;
            float estimate = cost[i] + pointDistance(points[i], target);
            if (estimate < best) {
                best = estimate;
                current = i;
            }
        }
        if (current == -1) return {};
        if (current == goal) {
            std::vector<vec2> path;
            for (int i = goal; i != -1; i = parent[i]) path.push_back(points[i]);
            return path;
        }
        visited[current] = true;
        std::vector<int> neighbors = m_connections[current];
        if (clearSegment(points[current], target)) neighbors.push_back(goal);
        for (int next : neighbors) {
            float newCost = cost[current] + pointDistance(points[current], points[next]);
            if (newCost < cost[next]) {
                cost[next] = newCost;
                parent[next] = current;
            }
        }
    }
}
