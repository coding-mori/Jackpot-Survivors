#include "../include/Scene_Zelda.h"
#include "../include/GameEngine.h"
#include "../include/Random.h"

#include <algorithm>
#include <cmath>

const EnemyType* Scene_Zelda::chooseAffordableEnemy() const {
    double totalWeight = 0;
    for (const auto& enemy : m_gameConfig.enemies) {
        if (enemy.cost <= m_directorCredits) totalWeight += enemy.weight;
    }
    double roll = Random::roll() * totalWeight;
    for (const auto& enemy : m_gameConfig.enemies) {
        if (enemy.cost > m_directorCredits) continue;
        roll -= enemy.weight;
        if (roll < 0) return &enemy;
    }
    return nullptr;
}

bool Scene_Zelda::findSpawnPosition(const EnemyType& enemy, vec2& spawnPos) {
    const vec2 gameSize = m_gameConfig.size;
    const vec2 enemySize = m_game->assets().getAnimation(enemy.animation).getSize();
    if (enemySize.x > gameSize.x || enemySize.y > gameSize.y) return false;

    const vec2 halfSize = enemySize * 0.5f;
    const vec2 playerPos = m_player->get<CTransform>().pos;
    const float minDistance = std::min(240.f, std::min(gameSize.x, gameSize.y) / 3.f);

    auto& map = navigation(halfSize);
    const int firstEdge = static_cast<int>(Random::roll() * 4);
    for (int attempt = 0; attempt < 24; ++attempt) {
        vec2 position(halfSize.x + Random::roll() * (gameSize.x - enemySize.x),
                      halfSize.y + Random::roll() * (gameSize.y - enemySize.y));
        // Try each edge before looking for open areas in the game.
        if (attempt < 12) {
            switch ((firstEdge + attempt) % 4) {
                case 0: position.x = halfSize.x; break;
                case 1: position.x = gameSize.x - halfSize.x; break;
                case 2: position.y = halfSize.y; break;
                case 3: position.y = gameSize.y - halfSize.y; break;
            }
        }
        if ((position - playerPos).length() < minDistance) continue;

        bool occupied = false;
        for (const auto& npcNode : m_entityManager.getEntities("NPC")) {
            vec2 distance = position - npcNode->get<CTransform>().pos;
            vec2 clearance = halfSize + npcNode->get<CBoundingBox>().halfSize;
            if (std::abs(distance.x) < clearance.x && std::abs(distance.y) < clearance.y) {
                occupied = true;
                break;
            }
        }
        if (occupied || !map.canStand(position) || map.route(position, playerPos).empty()) continue;
        spawnPos = position;
        return true;
    }
    return false;
}

void Scene_Zelda::sDirector() {
    if (m_elapsedSeconds < m_nextSpawnTime) return;
    const auto& director = m_gameConfig.director;
    m_nextSpawnTime = m_elapsedSeconds + director.waveDelay;
    if (m_entityManager.getEntities("NPC").size() >= static_cast<std::size_t>(director.enemyLimit)) return;

    const EnemyType* enemy = chooseAffordableEnemy();
    vec2 spawnPos;
    if (enemy && findSpawnPosition(*enemy, spawnPos) && tryBuyEnemy(enemy->id, spawnPos)) {
        m_nextSpawnTime = m_elapsedSeconds + director.spawnSpacing;
    }
}
