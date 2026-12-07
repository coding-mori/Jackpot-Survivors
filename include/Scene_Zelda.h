#pragma once

#include <memory>
#include "SFML/Graphics/Text.hpp"

// #include "Common.h"
#include "Components.h"
#include "Physics.h"
#include "Scene.h"
#include "ButtonPanel.h"
#include <vector>
#include "GameRules.h"
#include "GameNavigation.h"
#include <SFML/System/Clock.hpp>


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
		int LUCK = 1;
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
    sf::Sound npcShootSound;
    sf::Sound modSpinningSound;
    sf::Sound modRevealSound;
    sf::Sound modJackpotSound;
    sf::Sound m_gameMusic;

    GameConfig m_gameConfig;
    ButtonPanel m_deathMenu;
    bool m_gameOver = false;
    int m_revealed = 0;
    double m_offerTime = 0;
    std::string m_tripleMessage;
    void updateOffer(double seconds);
    void finishOffer();
    void applyUpgrade(const UpgradeMod& mod);
    void drawStats();
    void drawDeathMenu();
    void fireEnemyBullet(const std::shared_ptr<Entity>& npc, vec2 direction);
    void explode(const std::shared_ptr<Entity>& npc);
    void damagePlayer(int damage);
    sf::RectangleShape m_boundary;
    sf::Clock m_frameClock;
    double m_directorCredits{}, m_elapsedSeconds{}, m_accumulatedTime{};
    ButtonPanel m_pauseMenu, m_upgradeMenu;
    std::array<std::size_t, 3> m_upgradeOptions{};
    int m_pendingOffers{}, m_selectedUpgradeIndex{-1};
    vec2 m_mousePos;

    void init(const std::string &levelPath);
    void loadLevel(const std::string &levelPath);
    void spawnPlayer();
    void spawnBullet(std::shared_ptr<Entity> entity);
    int levelUpXP(int currentLevel) const;
    void sDoAction(const Action &action) override;
    void sMovement();
    void sAI();
    void sStatus();
    void sAnimation();
    void sCollision();
    void sCamera();
    void sRender() override;
    void onEnd() override;
    std::shared_ptr<Entity> player();
    vec2 windowToWorld(const vec2 &pos);
    void initPauseMenu();
    void swapPlayerAnimationToStand();
    void destroyAnimationCreate(vec2 position);

    double m_nextSpawnTime{};
    void sDirector();
    const EnemyType* chooseAffordableEnemy() const;
    bool findSpawnPosition(const EnemyType& enemy, vec2& spawnPos);
    void tick();
    void updateBoundary();
    std::vector<ObstacleBounds> m_obstacles;
    std::vector<GameNavigation> m_navigationMaps;
    void updateObstacles();
    GameNavigation& navigation(vec2 halfSize);
    void drawUpgradeMenu();
    void beginOffer();
    void acceptChoice();
    void resumeGame();

public:
    Scene_Zelda(GameEngine *gameEngine, const std::string &levelPath);
    void update() override;
    void gainXP(int amount);
    bool isReady() const { return m_player != nullptr; }
    const GameConfig& config() const { return m_gameConfig; }
    double credits() const { return m_directorCredits; }
    double elapsedSeconds() const { return m_elapsedSeconds; }
    int playerLevel() const;
    bool tryBuyEnemy(const std::string& enemyID, vec2 worldCenter);
};
