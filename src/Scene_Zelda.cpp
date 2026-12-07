#include "../include/Scene_Zelda.h"
#include "../include/Action.h"
#include "../include/Components.h"
#include "../include/GameEngine.h"
#include "../include/Physics.h"
#include "../include/Random.h"
#include "../include/Scene_Menu.h"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iostream>

constexpr double s_tickSeconds = 1.0 / 60.0;
constexpr float s_movementTickSeconds = static_cast<float>(s_tickSeconds);

static void setHitbox(const std::shared_ptr<Entity>& entity, vec2 size, bool blocks) {
    entity->add<CBoundingBox>(entity->get<CTransform>().pos, size, blocks, false);
}

static void setPosition(const std::shared_ptr<Entity>& entity, vec2 center) {
    entity->add<CTransform>(center);
    entity->get<CTransform>().prevPos = center;
}

static void syncHitbox(const std::shared_ptr<Entity>& entity) {
    auto& box = entity->get<CBoundingBox>();
    const auto& transform = entity->get<CTransform>();
    box.prevCenter = transform.prevPos;
    box.center = transform.pos;
}

Scene_Zelda::Scene_Zelda(GameEngine *game, const std::string &levelPath)
    : Scene(game), m_levelPath(levelPath) {
  init(m_levelPath);
}

void Scene_Zelda::init(const std::string &levelPath) {
  loadLevel(levelPath);
  if (!isReady()) return;
  initPauseMenu();

  registerAction(sf::Keyboard::Escape, eActionNames::PAUSE);
  registerAction(sf::Keyboard::P, eActionNames::PAUSE);
  registerAction(sf::Keyboard::Return, eActionNames::PLAY);
  registerAction(sf::Keyboard::T, eActionNames::TOGGLE_TEXTURE);
  registerAction(sf::Keyboard::C, eActionNames::TOGGLE_COLLISION);
  registerAction(sf::Keyboard::Up, eActionNames::MENU_PREVIOUS);
  registerAction(sf::Keyboard::Left, eActionNames::MENU_PREVIOUS);
  registerAction(sf::Keyboard::Down, eActionNames::MENU_NEXT);
  registerAction(sf::Keyboard::Right, eActionNames::MENU_NEXT);
  registerAction(sf::Keyboard::W, eActionNames::UP);
  registerAction(sf::Keyboard::A, eActionNames::LEFT);
  registerAction(sf::Keyboard::D, eActionNames::RIGHT);
  registerAction(sf::Keyboard::S, eActionNames::DOWN);
  registerAction(sf::Keyboard::Space, eActionNames::ATTACK);

  playerAttackSound = m_game->assets().getSound("SSwordSlash");
  playerHitSound = m_game->assets().getSound("SLinkDamaged");
  playerDieSound = m_game->assets().getSound("SLinkDied");
  playerLowHPSound = m_game->assets().getSound("SLinkLowHP");
  npcHitSound = m_game->assets().getSound("SEnemyDamaged");
  npcDieSound = m_game->assets().getSound("SEnemyDied");
  npcShootSound = m_game->assets().getSound("SSwordSlashEnemy");
  modSpinningSound = m_game->assets().getSound("SModSpinning");
  modRevealSound = m_game->assets().getSound("SModReveal");
  modJackpotSound = m_game->assets().getSound("SModJackpot");
  m_gameMusic = m_game->assets().getSound("SGameTheme");
  m_gameMusic.setLoop(true);
  m_gameMusic.play();
  const auto viewSize = m_game->window().getDefaultView().getSize();
  m_upgradeMenu.set(m_game->assets().getFont("determination"), 22, {viewSize.x * 0.26f, 90},
                    {viewSize.x / 2, viewSize.y / 2 + 45}, viewSize.x * 0.29f, ButtonLayout::Horizontal);
  m_deathMenu.set(m_game->assets().getFont("determination"), 26, {300,56}, {viewSize.x/2,viewSize.y/2+60}, 76);
  m_deathMenu.addButton("TRY AGAIN", [this]() {
      m_game->changeScene("PLAY", std::make_shared<Scene_Zelda>(m_game, m_levelPath));
  });
  m_deathMenu.addButton("QUIT", [this]() { m_game->quit(); });
  sCamera();
  auto mousePos = sf::Mouse::getPosition(m_game->window());
  m_mousePos = vec2(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));
  if (m_playerConfig.XP >= levelUpXP(m_playerConfig.LEVEL)) {
    m_player->get<CExperience>().xp = 0;
    gainXP(m_playerConfig.XP);
  }
  m_sceneSounds = {
    &playerAttackSound, &playerHitSound, &playerDieSound,
    &playerLowHPSound, &playerLevelUpSound,
    &npcHitSound, &npcDieSound,
    &modSpinningSound, &modRevealSound, &modJackpotSound, &m_gameMusic
  };
  m_frameClock.restart();
}

void Scene_Zelda::loadLevel(const std::string &fileName) {
  m_entityManager = EntityManager();

  std::ifstream fileInput(fileName);
  if (!fileInput.is_open()) {
    std::cerr << "Could not open config file: " << fileName << std::endl;
    exit(1);
    }
    if (!readGameConfig(fileInput, m_gameConfig)) {
        std::cerr << "Could not load game config: " << fileName << '\n';
        return;
    }
    m_playerConfig.X = m_gameConfig.spawn.x;
    m_playerConfig.Y = m_gameConfig.spawn.y;
    m_playerConfig.CX = m_gameConfig.playerSize.x;
    m_playerConfig.CY = m_gameConfig.playerSize.y;
    m_playerConfig.HEALTH = static_cast<int>(m_gameConfig.stats[MaxHP]);
    m_playerConfig.DAMAGE = static_cast<int>(m_gameConfig.stats[Damage]);
    m_playerConfig.ATTACK_SPEED = m_gameConfig.stats[AttackSpeed];
    m_playerConfig.SPEED = m_gameConfig.stats[MoveSpeed];
    m_playerConfig.ARMOR = static_cast<int>(m_gameConfig.stats[Armor]);
    m_playerConfig.CRIT = m_gameConfig.stats[Crit];
    m_playerConfig.LUCK = static_cast<int>(m_gameConfig.stats[Luck]);
    m_playerConfig.LEVEL = m_gameConfig.level;
    m_playerConfig.XP = m_gameConfig.xp;
    m_playerConfig.ATTACK_COOLDOWN = m_gameConfig.initialCooldown * 60.0f;
    m_directorCredits = m_gameConfig.director.startingCredits;
    m_nextSpawnTime = m_gameConfig.director.waveDelay;
    updateBoundary();
    spawnPlayer();
    m_entityManager.update();
}

void Scene_Zelda::spawnPlayer() {
  auto p = m_entityManager.addEntity("player");
  m_player = p;
  p->add<CTransform>(vec2(m_playerConfig.X, m_playerConfig.Y));
  p->get<CTransform>().prevPos = p->get<CTransform>().pos;
  p->add<CAnimation>(m_game->assets().getAnimation("LinkStandDown"), true);
  p->add<CInput>();
  p->add<CBoundingBox>(p->get<CTransform>().pos,
                     vec2(m_playerConfig.CX, m_playerConfig.CY), true, false);
  p->add<CHealth>(m_playerConfig.HEALTH, m_playerConfig.HEALTH);
  p->add<CInvincibility>(0);
  p->add<CExperience>(m_playerConfig.XP, m_playerConfig.LEVEL);
  // TODO:
  // Implement this function so that it uses the parameters input from the
  // level file Those parameters should be stored in the m_playerConfig
  // variable
}

void Scene_Zelda::spawnBullet(std::shared_ptr<Entity> entity) {
    const float BULLET_SPEED = 20.0f;
    auto bulletNode = m_entityManager.addEntity("bullet");

    vec2 playerPos = entity->get<CTransform>().pos;
    vec2 targetPos = windowToWorld(m_mousePos);
    vec2 directionNorm = playerPos.normalizeToTarget(targetPos);

    bulletNode->add<CTransform>(playerPos);
    bulletNode->get<CTransform>().velocity = vec2(directionNorm.x * BULLET_SPEED, directionNorm.y * BULLET_SPEED);
    bulletNode->get<CTransform>().prevPos = playerPos;

    bulletNode->add<CBoundingBox>(playerPos, vec2(16, 16), false, false);
    bulletNode->add<CLifespan>(120, 0);
    bulletNode->add<CAnimation>(m_game->assets().getAnimation("Bullet"), true);

    playerAttackSound.play();
}

int Scene_Zelda::levelUpXP(int currentLevel) const {
	if (currentLevel <= 1) return 10;
    return static_cast<int>(std::ceil(10.0f * static_cast<float>(currentLevel/2)));
}

void Scene_Zelda::gainXP(int amount) {
    if (amount <= 0 || !m_player->has<CExperience>()) {
        return;
    }

    auto& exp = m_player->get<CExperience>();
    bool wasChoosing = m_pendingOffers > 0;
    exp.xp += amount;

    int requiredXP = levelUpXP(exp.level);
    while (exp.xp >= requiredXP) {
        exp.xp -= requiredXP;
        exp.level += 1;
        ++m_pendingOffers;
        auto& hp = m_player->get<CHealth>();
        hp.current = std::min(hp.max, hp.current + 1);

        m_playerConfig.LEVEL = exp.level;

        requiredXP = levelUpXP(exp.level);
    }

    m_playerConfig.XP = exp.xp;
    if (!wasChoosing && m_pendingOffers > 0) beginOffer();
}

void Scene_Zelda::update() {
    if (!isReady()) return;
    const double frameTime = m_frameClock.restart().asSeconds();
    if (m_gameOver) m_deathMenu.update();
    else if (m_paused) m_pauseMenu.update();
    else if (m_pendingOffers) updateOffer(frameTime);
    else {
        m_accumulatedTime += std::min(frameTime, 0.25);
        while (m_accumulatedTime >= s_tickSeconds && m_pendingOffers == 0 && !m_gameOver) {
            m_accumulatedTime -= s_tickSeconds;
            tick();
        }
    }
    if (m_paused || m_pendingOffers || m_gameOver) m_accumulatedTime = 0;
    sCamera();
    sRender();
}

void Scene_Zelda::tick() {
    m_entityManager.update();
    m_directorCredits += m_gameConfig.director.creditsPerSecond(static_cast<float>(m_elapsedSeconds + s_tickSeconds * 0.5), playerLevel()) * s_tickSeconds;
    m_elapsedSeconds += s_tickSeconds;
    updateObstacles();
    sDirector();
    sAI();
    sMovement();
    sStatus();
    sCollision();
    if (m_gameOver) return;
    sAnimation();
        // Play low hp sound of player
        if (m_player->get<CHealth>().current <
            (m_player->get<CHealth>().max / 2.0f) / 2.0f) {
            if (playerLowHPSound.getStatus() != sf::Sound::Playing) {
                playerLowHPSound.play();
            }
        }
        
        m_currentFrame++;
}

void Scene_Zelda::sMovement() {
    // TODO:
    // Implement all player movement functionality here based on
    // the player's input component variables
    auto& playerTransform = m_player->get<CTransform>();
    auto& playerInput = m_player->get<CInput>();
    auto& playerAnimation = m_player->get<CAnimation>().animation;

    vec2 moveDirection(0.0f, 0.0f);
    if (playerInput.up)    moveDirection.y -= 1.0f;
    if (playerInput.down)  moveDirection.y += 1.0f;
    if (playerInput.left)  moveDirection.x -= 1.0f;
    if (playerInput.right) moveDirection.x += 1.0f;

    float length = std::sqrt(moveDirection.x * moveDirection.x + moveDirection.y * moveDirection.y);
    if (length > 0.0f) {
        moveDirection.x /= length;
        moveDirection.y /= length;
        m_isMoving = true;

        if (moveDirection.x < 0.0f) {
            if (playerAnimation.getName() != "LinkMoveRight") {
                m_player->add<CAnimation>(m_game->assets().getAnimation("LinkMoveRight"), true);
            }
            m_playerLookAt = "LEFT";
            m_animationIsFlipped = true;
            m_player->get<CAnimation>().animation.setFlipped(true);
        }
        else if (moveDirection.x > 0.0f) {
            if (playerAnimation.getName() != "LinkMoveRight") {
                m_player->add<CAnimation>(m_game->assets().getAnimation("LinkMoveRight"), true);
            }
            m_playerLookAt = "RIGHT";
            m_animationIsFlipped = false;
            m_player->get<CAnimation>().animation.setFlipped(false);
        }
        else if (moveDirection.y < 0.0f) {
            if (playerAnimation.getName() != "LinkMoveUp") {
                m_player->add<CAnimation>(m_game->assets().getAnimation("LinkMoveUp"), true);
            }
            m_playerLookAt = "UP";
            m_animationIsFlipped = false;
            m_player->get<CAnimation>().animation.setFlipped(false);
        }
        else if (moveDirection.y > 0.0f) {
            if (playerAnimation.getName() != "LinkMoveDown") {
                m_player->add<CAnimation>(m_game->assets().getAnimation("LinkMoveDown"), true);
            }
            m_playerLookAt = "DOWN";
            m_animationIsFlipped = false;
            m_player->get<CAnimation>().animation.setFlipped(false);
        }
    }
    else {
        m_isMoving = false;
    }

    playerTransform.velocity = moveDirection * (m_playerConfig.SPEED * s_movementTickSeconds);
    playerTransform.prevPos = playerTransform.pos;
    playerTransform.pos = navigation(m_player->get<CBoundingBox>().halfSize).slide(playerTransform.pos, playerTransform.velocity);
    syncHitbox(m_player);

    for (const auto& bulletNode : m_entityManager.getEntities("bullet")) {
        auto& transform = bulletNode->get<CTransform>();
        transform.prevPos = transform.pos;
        const vec2 end = transform.pos + transform.velocity;
        if (!navigation({ 8,8 }).clearSegment(transform.pos, end)) {
            bulletNode->destroy();
        }
        else {
            transform.pos = end;
            syncHitbox(bulletNode);
        }

    }
}

void Scene_Zelda::sStatus() {
  // TODO:
  // Implement Lifespan here
  // Implement Invincibility Frames here
  if (m_playerConfig.ATTACK_COOLDOWN > 0.0f) {
    m_playerConfig.ATTACK_COOLDOWN -= 1.0f;
  }

  while (m_player->get<CInput>().attack && m_playerConfig.ATTACK_COOLDOWN <= 0.0f) {
    spawnBullet(m_player);
    m_playerConfig.ATTACK_COOLDOWN += (m_playerConfig.ATTACK_SPEED > 0.0f)
                                         ? (60.0f / m_playerConfig.ATTACK_SPEED)
                                         : 60.0f;
  }

  for (auto &entityNode : m_entityManager.getEntities("bullet")) {
    auto &lifeData = entityNode->get<CLifespan>();
    if (lifeData.lifespan == lifeData.frameCreated) {
      entityNode->destroy();
    } else {
      lifeData.frameCreated++;
    }
  }
}

void Scene_Zelda::sCollision() {
  // NPC collision
  auto &playerInvinc = m_player->get<CInvincibility>().iframes;
  if (playerInvinc > 0) --playerInvinc;

  for (auto &npcNode : m_entityManager.getEntities("NPC")) {
    if (!npcNode->isActive()) continue;
    int &npcInvinc = npcNode->get<CInvincibility>().iframes;

    // Bullet vs. NPC
    for (auto &bulletNode : m_entityManager.getEntities("bullet")) {
      if (!bulletNode->isActive()) continue;
      vec2 overlap = m_worldPhysics.GetOverlap(bulletNode, npcNode);
      if (overlap.x > 0 && overlap.y > 0) {
        if (npcInvinc == 0) {
          int finalDamage = m_playerConfig.DAMAGE;
          float critChance = m_playerConfig.CRIT * m_playerConfig.LUCK / 100.0f;
          if (critChance > 1.0f) {
            finalDamage *= 1 + critChance;
		  }
          if (Random::chance(critChance)) {
            finalDamage *= 2;
          }

          npcNode->get<CHealth>().current =
              std::max(0, npcNode->get<CHealth>().current - finalDamage);
          npcHitSound.play();
        }
        bulletNode->destroy();
      }
    }

    // Tick NPC invincibility & check death
    if (npcInvinc > 0) {
      npcInvinc -= 1;
    }
    if (npcNode->get<CHealth>().current <= 0) {
      if (npcNode->get<CEnemyAttack>().behavior == "Exploder") explode(npcNode);
      if (npcNode->has<CExperience>()) {
        gainXP(npcNode->get<CExperience>().xp);
      }
      destroyAnimationCreate(npcNode->get<CTransform>().pos);
      npcDieSound.play();
      npcNode->destroy();
      continue;
    }

    // NPC vs Player
    vec2 overlap = m_worldPhysics.GetOverlap(m_player, npcNode);
    if (overlap.x > 0 && overlap.y > 0) {
      if (playerInvinc == 0) {
          damagePlayer(npcNode->get<CDamage>().damage);
          auto& transform = m_player->get<CTransform>();
          vec2 away = transform.pos - npcNode->get<CTransform>().pos;
          if (away.length() == 0) away = {1,0};
          transform.pos = navigation(m_player->get<CBoundingBox>().halfSize).slide(
              transform.pos, away * (48.f / away.length()));
          syncHitbox(m_player);
      }
      if (npcNode->get<CEnemyAttack>().behavior == "Exploder") {
          explode(npcNode);
          destroyAnimationCreate(npcNode->get<CTransform>().pos);
          npcNode->destroy();
      }
      if (m_gameOver) return;
    }
  }
  for (auto& shot : m_entityManager.getEntities("enemyBullet")) {
      if (!shot->isActive()) continue;
      auto overlap = m_worldPhysics.GetOverlap(shot, m_player);
      if (overlap.x > 0 && overlap.y > 0) {
          shot->destroy();
          if (playerInvinc == 0) damagePlayer(shot->get<CDamage>().damage);
          if (m_gameOver) return;
      }
  }
}

void Scene_Zelda::damagePlayer(int damage) {
    auto& health = m_player->get<CHealth>();
    health.current = std::max(0, health.current - std::max(1, damage - m_playerConfig.ARMOR));
    m_player->get<CInvincibility>().iframes = 18;
    if (health.current == 0) {
        m_gameOver = true;
        m_gameMusic.stop();
        playerDieSound.play();
        m_deathMenu.resetSelection();
    } else {
        playerHitSound.play();
    }
}

void Scene_Zelda::destroyAnimationCreate(vec2 position) {
  auto explodeNode = m_entityManager.addEntity("Explosion");
  explodeNode->add<CAnimation>(m_game->assets().getAnimation("Explosion"),
                               true);
  explodeNode->add<CTransform>(position);
}

void Scene_Zelda::sAnimation() {
  auto &playerAnimation = m_player->get<CAnimation>().animation;
  playerAnimation.update(m_animationIsFlipped);
  if (!m_isMoving) {
    swapPlayerAnimationToStand();
  }

  for (auto &entityNode : m_entityManager.getEntities("NPC")) {
    entityNode->get<CAnimation>().animation.update(false);
  }
  for (auto &entityNode : m_entityManager.getEntities("Explosion")) {
    entityNode->get<CAnimation>().animation.update(false);
    if (entityNode->get<CAnimation>().animation.hasEnded()) {
      entityNode->destroy();
    }
  }
}

void Scene_Zelda::swapPlayerAnimationToStand() {
  auto &playerAnimation = m_player->get<CAnimation>().animation;
  if (m_playerLookAt == "UP") {
    if (playerAnimation.getName() != "LinkStandUp") {
      m_player->add<CAnimation>(m_game->assets().getAnimation("LinkStandUp"),
                                true);
      playerAnimation.setFlipped(false);
      m_animationIsFlipped = false;
    }
  } else if (m_playerLookAt == "DOWN") {
    if (playerAnimation.getName() != "LinkStandDown") {
      m_player->add<CAnimation>(m_game->assets().getAnimation("LinkStandDown"),
                                true);
      playerAnimation.setFlipped(false);
      m_animationIsFlipped = false;
    }
  } else if (m_playerLookAt == "RIGHT") {
    if (playerAnimation.getName() != "LinkStandRight") {
      m_player->add<CAnimation>(m_game->assets().getAnimation("LinkStandRight"),
                                true);
      playerAnimation.setFlipped(false);
      m_animationIsFlipped = false;
    }
  } else if (m_playerLookAt == "LEFT") {
    if (playerAnimation.getName() != "LinkStandRight") {
      m_player->add<CAnimation>(m_game->assets().getAnimation("LinkStandRight"),
                                true);
      playerAnimation.setFlipped(true);
      m_animationIsFlipped = true;
    }
  }
}

void Scene_Zelda::sCamera() {
  // TODO:
  // Implement camera view logic

  // get the current view, which we will modify in the if-statement below
  sf::View view = m_game->window().getView();
  sf::Vector2f viewCenter = view.getCenter();
  auto windowSize = m_game->window().getSize();
  auto& playerPos = m_player->get<CTransform>().pos;

  // Convert the custom vec2 to sf::Vector2f inline
  view.setCenter(sf::Vector2f(playerPos.x, playerPos.y));

  // then set the window view
  m_game->window().setView(view);
}

void Scene_Zelda::updateBoundary() {
    const auto viewSize = m_game->window().getView().getSize();
    // Extend the map by half a view for each playable edge.
    m_boundary.setPosition(-viewSize.x / 2, -viewSize.y / 2);
    m_boundary.setSize({m_gameConfig.size.x + viewSize.x, m_gameConfig.size.y + viewSize.y});
    m_boundary.setFillColor(sf::Color(64, 42, 37));
}

void Scene_Zelda::sRender() {
    if (!isReady()) return;
    auto& window = m_game->window();
    const auto worldView = window.getView();
    window.clear(sf::Color(50,44,45));
    window.draw(m_boundary);
    sf::RectangleShape floor({m_gameConfig.size.x,m_gameConfig.size.y});
    floor.setFillColor(sf::Color(53, 101, 77));
    window.draw(floor);
  sf::RectangleShape tick({1.0f, 6.0f});
  tick.setFillColor(sf::Color::Black);

  // draw all Entity textures / animations
  if (m_drawTextures) {
    for (const auto &entity : m_entityManager.getEntities()) {
      auto &transform = entity->get<CTransform>();
      sf::Color c = sf::Color::White;
      if (entity->has<CAnimation>()) {
        auto &animation = entity->get<CAnimation>().animation;
        animation.getSprite().setRotation(transform.angle);
        animation.getSprite().setPosition(transform.pos.x, transform.pos.y);
        animation.getSprite().setScale(transform.scale.x, transform.scale.y);
        animation.getSprite().setColor(c);
        m_game->window().draw(animation.getSprite());
      }
    }

    for (const auto &entity : m_entityManager.getEntities()) {
      auto &transform = entity->get<CTransform>();
      if (entity->has<CHealth>()) {
        auto &h = entity->get<CHealth>();
        vec2 size(64, 6);
        sf::RectangleShape rect({size.x, size.y});
        rect.setPosition(transform.pos.x - 32, transform.pos.y - 48);
        rect.setFillColor(sf::Color(96, 96, 96));
        rect.setOutlineColor(sf::Color::Black);
        rect.setOutlineThickness(2);
        m_game->window().draw(rect);

        float ratio = (float)(h.current) / h.max;
        size.x *= ratio;
        rect.setSize({size.x, size.y});
        rect.setFillColor(sf::Color(255, 0, 0));
        rect.setOutlineThickness(0);
        m_game->window().draw(rect);

        for (int i = 0; i < h.max; i++) {
          tick.setPosition(rect.getPosition() +
                           sf::Vector2f(i * 64 * 1.0 / h.max, 0));
          m_game->window().draw(tick);
        }
      }
    }
  }

  // draw all Entity collision bounding boxes with a rectangle shape
  if (m_drawCollision) {
    // draw bounding box
    sf::CircleShape dot(4);
    for (const auto &entity : m_entityManager.getEntities()) {
      if (entity->has<CBoundingBox>()) {
        auto &box = entity->get<CBoundingBox>();
        auto &entityPosition = entity->get<CTransform>().pos;
        sf::RectangleShape rect;
        rect.setSize(sf::Vector2f(box.size.x - 1, box.size.y - 1));
        rect.setOrigin(sf::Vector2f(box.halfSize.x, box.halfSize.y));
        rect.setPosition(entityPosition.x, entityPosition.y);
        rect.setFillColor(sf::Color(0, 0, 0, 0));
        if (box.blockMove && box.blockVision) {
          rect.setOutlineColor(sf::Color::Black);
        }
        if (box.blockMove && !box.blockVision) {
          rect.setOutlineColor(sf::Color::Blue);
        }
        if (!box.blockMove && box.blockVision) {
          rect.setOutlineColor(sf::Color::Red);
        }
        if (!box.blockMove && !box.blockVision) {
          rect.setOutlineColor(sf::Color::White);
        }
        rect.setOutlineThickness(1);
        m_game->window().draw(rect);

        // draw line between player and npc
        if (!player())
          continue;
        if (entity->tag() == "NPC") {
          auto &ePos = entity->get<CTransform>().pos;
          auto view = m_game->window().getView().getCenter();
          if (ePos.x >= view.x - (float)width() / 2.0 &&
              ePos.x <= view.x + (float)width() / 2.0 &&
              ePos.y >= view.y - (float)height() / 2.0 &&
              ePos.y <= view.y + (float)height() / 2.0) {
            drawLine(player()->get<CTransform>().pos,
                     entity->get<CTransform>().pos);
          }
        }
      }
    }
  }

    const auto view = window.getDefaultView();
    window.setView(view);
    drawStats();
    if (m_gameOver) drawDeathMenu();
    else if (m_pendingOffers && !m_paused) drawUpgradeMenu();
    window.setView(worldView);
  if (m_paused) {
      sf::View view = m_game->window().getView();
      sf::View uiView = m_game->window().getDefaultView();
      sf::Vector2f viewCenter = uiView.getCenter();
      sf::Vector2f viewSize = uiView.getSize();
      m_game->window().setView(uiView);

      // Semi-transparent dark backdrop covering the current camera view
      sf::RectangleShape overlay(viewSize);
      overlay.setOrigin(viewSize.x / 2.0f, viewSize.y / 2.0f);
      overlay.setPosition(viewCenter);
      overlay.setFillColor(sf::Color(0, 0, 0, 150));
      m_game->window().draw(overlay);

      // Centered "PAUSED" label
      sf::Text pauseText("PAUSED", m_game->assets().getFont("determination"), 48);
      pauseText.setFillColor(sf::Color::White);
      sf::FloatRect textBounds = pauseText.getLocalBounds();
      pauseText.setOrigin(textBounds.left + textBounds.width / 2.0f,
                            textBounds.top + textBounds.height / 2.0f);
      pauseText.setPosition(viewCenter.x, viewCenter.y - 90.0f);
      m_game->window().draw(pauseText);

      m_pauseMenu.draw(m_game->window());

      m_game->window().setView(view);
  }
}

std::shared_ptr<Entity> Scene_Zelda::player() {
  for (auto e : m_entityManager.getEntities("player")) {
    return e;
  }
  return nullptr;
}

vec2 Scene_Zelda::windowToWorld(const vec2 &pos) {
  auto view = m_game->window().getView();
  float wx = view.getCenter().x - width() / 2.0f;
  float wy = view.getCenter().y - height() / 2.0f;
  return {pos.x + wx, pos.y + wy};
}

void Scene_Zelda::onEnd() {
  m_gameMusic.stop();
  m_game->changeScene("MENU", std::make_shared<Scene_Menu>(m_game));
}

int Scene_Zelda::playerLevel() const { return isReady() ? m_player->get<CExperience>().level : 0; }

void Scene_Zelda::updateObstacles() {
    std::vector<ObstacleBounds> obstacles;
    for (const auto& entity : m_entityManager.getEntities()) {
        if (entity == m_player || entity->tag() == "NPC" || !entity->isActive() ||
            !entity->has<CBoundingBox>() || !entity->has<CTransform>()) continue;
        const auto& box = entity->get<CBoundingBox>();
        if (!box.blockMove || box.size.x <= 0 || box.size.y <= 0) continue;
        const auto& pos = entity->get<CTransform>().pos;
        obstacles.push_back({pos.x - box.halfSize.x, pos.y - box.halfSize.y,
                             pos.x + box.halfSize.x, pos.y + box.halfSize.y});
    }
    if (obstacles == m_obstacles) return;
    m_obstacles = obstacles;
    m_navigationMaps.clear();
    for (auto& npc : m_entityManager.getEntities("NPC")) {
        npc->get<CFollowPlayer>().playerPath.clear();
    }
}

GameNavigation& Scene_Zelda::navigation(vec2 halfSize) {
    for (auto& map : m_navigationMaps) {
        if (map.m_halfSize == halfSize) return map;
    }
    m_navigationMaps.emplace_back(m_gameConfig.size, halfSize, m_obstacles);
    return m_navigationMaps.back();
}

bool Scene_Zelda::tryBuyEnemy(const std::string& id, vec2 center) {
    if (!isReady() || m_gameOver || m_paused || m_pendingOffers > 0) return false;
    const EnemyType* enemy = nullptr;
    for (const EnemyType& entry : m_gameConfig.enemies) {
        if (entry.id == id) {
            enemy = &entry;
            break;
        }
    }
    if (enemy == nullptr || m_directorCredits < enemy->cost) return false;

    const auto& animation = m_game->assets().getAnimation(enemy->animation);
    const vec2 size = animation.getSize();
    if (size.x > m_gameConfig.size.x || size.y > m_gameConfig.size.y) return false;

    const vec2 half = size * 0.5f;
    if (!navigation(half).canStand(center)) return false;

    const vec2 apart = center - m_player->get<CTransform>().pos;
    const vec2 clearance = half + m_player->get<CBoundingBox>().halfSize;
    if (std::abs(apart.x) < clearance.x && std::abs(apart.y) < clearance.y) return false;

    auto npcNode = m_entityManager.addEntity("NPC");
    setPosition(npcNode, center);
    setHitbox(npcNode, size, false);
    npcNode->add<CAnimation>(animation, true);
    npcNode->add<CHealth>(enemy->hp, enemy->hp);
    npcNode->add<CInvincibility>(0);
    npcNode->add<CDamage>(enemy->damage);
    npcNode->add<CExperience>(enemy->xp);
    npcNode->add<CEnemyAttack>(enemy->behavior, enemy->shotInterval);
    npcNode->add<CFollowPlayer>(center, enemy->speed);
    m_directorCredits -= enemy->cost;
    return true;
}
