#include "../include/Scene_Zelda.h"
#include "../include/GameEngine.h"
#include <algorithm>

void Scene_Zelda::fireEnemyBullet(const std::shared_ptr<Entity>& npc, vec2 direction) {
    if (direction.length() == 0) direction = {1,0};
    vec2 origin = npc->get<CTransform>().pos;
    auto shot = m_entityManager.addEntity("enemyBullet");
    shot->add<CTransform>(origin);
    shot->get<CTransform>().prevPos = origin;
    shot->get<CTransform>().velocity = direction * (4.f / direction.length());
    shot->add<CBoundingBox>(origin, vec2(12,12), false, false);
    shot->add<CDamage>(npc->get<CDamage>().damage);
    shot->add<CAnimation>(m_game->assets().getAnimation("BulletEnemy"), true);
    npcShootSound.play();
}

void Scene_Zelda::explode(const std::shared_ptr<Entity>& npc) {
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            if (x != 0 || y != 0) fireEnemyBullet(npc, vec2(x,y));
        }
    }
}

void Scene_Zelda::sAI() {
    const vec2 playerPos = m_player->get<CTransform>().pos;
    for (auto& npc : m_entityManager.getEntities("NPC")) {
        auto& attack = npc->get<CEnemyAttack>();
        auto& transform = npc->get<CTransform>();
        transform.prevPos = transform.pos;
        if (attack.behavior != "Mage") {
            auto& map = navigation(npc->get<CBoundingBox>().halfSize);
            auto& follow = npc->get<CFollowPlayer>();
            vec2 goal = map.nearestGoal(playerPos);
            vec2 target = goal;
            if (!map.clearSegment(transform.pos, goal)) {
                auto& path = follow.playerPath;
                if (path.empty() || !map.clearSegment(transform.pos, path.back()) ||
                    ((m_currentFrame + npc->id()) % 12 == 0 && (path.front() - goal).length() > 8)) {
                    path = map.route(transform.pos, goal);
                }
                target = path.empty() ? transform.pos : path.back();
            } else {
                follow.playerPath.clear();
            }
            vec2 direction = target - transform.pos;
            float distance = direction.length();
            float step = follow.speed / 60.f;
            if (distance <= step) {
                transform.pos = target;
                if (!follow.playerPath.empty()) follow.playerPath.pop_back();
            } else {
                transform.pos += direction * (step / distance);
            }
        }
        transform.velocity = transform.pos - transform.prevPos;
        auto& box = npc->get<CBoundingBox>();
        box.prevCenter = transform.prevPos;
        box.center = transform.pos;
        if (attack.behavior == "Mage" || attack.behavior == "Elite") {
            attack.remaining -= 1.f / 60.f;
            if (attack.remaining <= 0) {
                if (attack.behavior == "Elite") explode(npc);
                else fireEnemyBullet(npc, playerPos - transform.pos);
                attack.remaining = attack.interval;
            }
        }
    }
    for (auto& shot : m_entityManager.getEntities("enemyBullet")) {
        auto& transform = shot->get<CTransform>();
        transform.prevPos = transform.pos;
        transform.pos += transform.velocity;
        auto& box = shot->get<CBoundingBox>();
        box.prevCenter = transform.prevPos;
        box.center = transform.pos;
        if (!navigation(box.halfSize).clearSegment(transform.prevPos, transform.pos)) shot->destroy();
    }
}
