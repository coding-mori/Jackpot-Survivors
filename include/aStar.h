#ifndef ASTAR_H
#define ASTAR_H

#include "vector"
#include "vec2.h"

struct nodeRecord {
    int id;    // unique node ID
    vec2 s;    // grid position
    int g;     // cost from start
    int h;     // heuristic to goal
    int f;     // total cost g + h
    int p;     // parent node ID (-1 for start)
    bool c;    // closed flag

    // Constructor ensures all members are initialized
    nodeRecord(int id_, const vec2& pos, int g_, int h_, int f_, int parent, bool closed)
        : id(id_), s(pos), g(g_), h(h_), f(f_), p(parent), c(closed) {}
};

std::vector<vec2> pathFind(const vec2 &startPoint, const vec2 &endPoint,
                           const std::vector<vec2> &obstacleLocations);

#endif // ASTAR_H
