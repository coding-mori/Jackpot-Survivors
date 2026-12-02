#include "../include/aStar.h"
#include <iostream>
#include <cmath>
#include <algorithm>

int heuristic(const vec2& a, const vec2& b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

std::vector<vec2> getNeighbors(const vec2& pos) {
    return { {pos.x-1, pos.y}, {pos.x+1, pos.y}, {pos.x, pos.y-1}, {pos.x, pos.y+1} };
}

nodeRecord* findByCoord(std::vector<nodeRecord>& table, const vec2& pos) {
    for (auto& n : table)
        if (n.s == pos) return &n;
    return nullptr;
}

nodeRecord* findById(std::vector<nodeRecord>& table, int id) {
    for (auto& n : table)
        if (n.id == id) return &n;
    return nullptr;
}

nodeRecord* findMinF(std::vector<nodeRecord>& table) {
    nodeRecord* best = nullptr;
    for (auto& n : table)
        if (!n.c && (!best || n.f < best->f)) best = &n;
    return best;
}

bool isObstacleByCoordinate(vec2 coordinate, std::vector<vec2> obstacleList) {
    for (auto obstacle : obstacleList) {
        if (coordinate == obstacle) {
          return true;
        }
    }
    return false;
}

std::vector<vec2> pathFind(const vec2 &start, const vec2 &goal,
                           const std::vector<vec2> &obstacleLocations) {
    std::vector<nodeRecord> table;
    int nextId = 0;

    table.push_back(nodeRecord(nextId++, start, 0, heuristic(start, goal),
                               heuristic(start, goal), -1, false));

    while (true) {
        nodeRecord *current = findMinF(table);
        int currentId = current->id;
	int currentG = current->g;
        if (!current) break;

        current->c = true;

        if (current->s == goal) {
            std::vector<vec2> path;
            nodeRecord* node = current;
            while (node) {
                path.push_back(node->s);
                if (node->p == -1) break;
                node = findById(table, node->p);
            }
            std::reverse(path.begin(), path.end());

            // std::cout << "Final path: [";
            // for (size_t i = 0; i < path.size(); ++i) {
            //     std::cout << "(" << path[i].x << "," << path[i].y << ")";
            //     if (i+1 < path.size()) std::cout << " -> ";
            // }
            // std::cout << "]\n";

            return path;
        }

        for (const vec2 &n : getNeighbors(current->s)) {
            int g = currentG + 1;
            int h = heuristic(n, goal);
            int f = g + h;

            nodeRecord *exist = findByCoord(table, n);
	    bool checkObstacle = isObstacleByCoordinate(n, obstacleLocations);
            if (exist && exist->c || checkObstacle) continue;

            if (!exist) {
                table.push_back(nodeRecord(nextId, n, g, h, f, current->id, false));
                // std::cout << "Insert id=" << nextId << " coord=(" << n.x << "," << n.y << ")"
                //           << " parent=" << currentId << " g=" << g << " h=" << h << "\n";
                nextId++;
            } else if (g < exist->g) {
                exist->g = g;
                exist->h = h;
                exist->f = f;
                exist->p = current->id;
            }
        }
    }

    std::cerr << "No path found\n";
    return {};
}
