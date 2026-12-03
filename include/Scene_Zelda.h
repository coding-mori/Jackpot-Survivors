#pragma once

#include <memory>
#include "SFML/Graphics/Text.hpp"

// #include "Common.h"
#include "Components.h"
#include "Physics.h"
#include "Scene.h"
#include "ButtonPanel.h"
#include <vector>


class Scene_Zelda : public Scene {
    struct PlayerConfig {
        float X = 0.0f, Y = 0.0f, CX = 48.0f, CY = 48.0f;
        int HEALTH = 6;
        int DAMAGE = 1;
        float ATTACK_SPEED = 3.0f;
        float ATTACK_COOLDOWN = 0.0f;
        float SPEED = 5.0f;
        int ARMOR = 0;
        float CRIT = 0.0f;
        float LUCK = 0.0f;
        int LEVEL = 1;
        int XP = 0;
    };

protected:
    std::string m_levelPath;
    PlayerConfig m_playerConfig{};
    std::shared_ptr<Entity> m_player;
    Physics m_worldPhysics;
    bool m_drawTextures = true;
    bool m_drawCollision = false;
    bool m_drawGrid = false;
    std::string m_playerLookAt = "DOWN";
    bool m_animationIsFlipped = false;
    bool m_isMoving = false;
    bool m_isAttack = false;
    sf::Sound playerAttackSound;
    sf::Sound playerHitSound;
    sf::Sound playerDieSound;
    sf::Sound playerLowHPSound;
    sf::Sound playerLevelUpSound;
    sf::Sound npcHitSound;
    sf::Sound npcDieSound;

    const vec2 m_gridSize = {64, 64};
    sf::Text m_gridText;

    vec2 m_mousePos;

    void init(const std::string &levelPath);

    void loadLevel(const std::string &levelPath);

    void onEnd() override;

    void spawnPlayer();

    void spawnBullet(std::shared_ptr<Entity> entity);

    void gainXP(int amount);

    int levelUpXP(int currentLevel) const;

    vec2 getPosition(int rx, int ry, int tx, int ty) const;

    std::shared_ptr<Entity> player();

    void sDoAction(const Action &action) override;

    void sMovement();

    void sAI();

    void sStatus();

    void sAnimation();

    void sCollision();

    void sCamera();

    void sRender() override;

    // void changePlayerStateTo(std::string s);

    void changePlayerStateTo(const std::string &state, const vec2 &facing);

    vec2 windowToWorld(const vec2 &pos);

    vec2 getRoomXY(const vec2 &pos);

    vec2 gridToMidPixel(float gridX, float gridY,
                        std::shared_ptr<Entity> entity);

    ButtonPanel m_pauseMenu;
    int m_selectedPauseIndex = 0;

    void initPauseMenu();

    std::string playerMovingToRoomDirection();

    void swapPlayerAnimationToStand();

    void destroyAnimationCreate(vec2 position);
    vec2 worldPositionRoom(vec2 roomCoordinates);
    vec2 getCell(vec2 position, int cellSize);
    void npcPathFindProcess(std::shared_ptr<Entity> &npcNode);
    void npcFollowProcess(std::shared_ptr<Entity> &npcNode);
    void npcPathFindToHomeProcess(std::shared_ptr<Entity> &npcNode);

  public:
    Scene_Zelda(GameEngine *gameEngine, std::string &levelPath);

    void update() override;
};
