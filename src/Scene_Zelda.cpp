#include "SFML/Graphics/CircleShape.hpp"
#include "SFML/Graphics/RectangleShape.hpp"
#include "SFML/System/Vector2.hpp"
#include "SFML/Window/Event.hpp"
#include <SFML/Window/Keyboard.hpp>
#include <Random.h>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <cmath>

#include "../libs/imgui/imgui-SFML.h"
#include "../libs/imgui/imgui.h"

#include "../include/Components.h"
#include "../include/GameEngine.h"
#include "../include/Scene_Zelda.h"
#include "../include/Scene_Menu.h"
#include "../include/aStar.h"

struct lineOfView {
  vec2 pointA; // start point
  vec2 pointB; // end point
};

struct rectangleLineSide {
  lineOfView left;
  lineOfView up;
  lineOfView right;
  lineOfView down;
};

Scene_Zelda::Scene_Zelda(GameEngine *game, std::string &levelPath)
    : Scene(game), m_levelPath(levelPath) {
  init(m_levelPath);
}

void Scene_Zelda::init(const std::string &levelPath) {
  loadLevel(levelPath);
  initPauseMenu();
  m_gridText.setCharacterSize(12);
  m_gridText.setFont(m_game->assets().getFont("Tech"));

  registerAction(sf::Keyboard::Escape, eActionNames::PAUSE);
  registerAction(sf::Keyboard::P, eActionNames::PAUSE);
  registerAction(sf::Keyboard::Return, eActionNames::PLAY);
  registerAction(sf::Keyboard::T, eActionNames::TOGGLE_TEXTURE);
  registerAction(sf::Keyboard::C, eActionNames::TOGGLE_COLLISION);
  registerAction(sf::Keyboard::G, eActionNames::TOGGLE_GRID);
  registerAction(sf::Keyboard::W, eActionNames::UP);
  registerAction(sf::Keyboard::A, eActionNames::LEFT);
  registerAction(sf::Keyboard::D, eActionNames::RIGHT);
  registerAction(sf::Keyboard::S, eActionNames::DOWN);
  registerAction(sf::Keyboard::Space, eActionNames::ATTACK);

  // TODO: Register the actions required to play the game
  playerAttackSound = m_game->assets().getSound("SSwordSlash");
  playerHitSound = m_game->assets().getSound("SLinkDamaged");
  playerDieSound = m_game->assets().getSound("SLinkDied");
  playerLowHPSound = m_game->assets().getSound("SLinkLowHP");
  playerLevelUpSound = m_game->assets().getSound("SLevelUp");
  npcHitSound = m_game->assets().getSound("SEnemyDamaged");
  npcDieSound = m_game->assets().getSound("SEnemyDied");
}

void Scene_Zelda::loadLevel(const std::string &fileName) {
  m_entityManager = EntityManager();

  // TODO:
  // Load the level file and put all entities in the manager
  // Use the getPosition() function below to convert room-tile coords to game
  // world coords
  // Reading data in level file here
  std::ifstream fileInput(fileName);
  if (!fileInput.is_open()) {
    std::cerr << "Could not open config file: " << fileName << std::endl;
    exit(1);
  }
  std::string configName;
  std::string entityName;
  vec2 roomPos;
  vec2 gridPos;
  int tileMovement;
  int tileBlockMovement;
  int maxHealth;
  int damage;
  int blockMovementNpc;
  int blockVisionNpc;
  while (fileInput >> configName) {
    if (configName == "Player") {
      fileInput >> m_playerConfig.X
          >> m_playerConfig.Y
          >> m_playerConfig.CX
          >> m_playerConfig.CY
          >> m_playerConfig.HEALTH
          >> m_playerConfig.DAMAGE
          >> m_playerConfig.ATTACK_SPEED
		  >> m_playerConfig.ATTACK_COOLDOWN
          >> m_playerConfig.SPEED
          >> m_playerConfig.ARMOR
          >> m_playerConfig.CRIT
          >> m_playerConfig.LUCK
          >> m_playerConfig.LEVEL
          >> m_playerConfig.XP
          ;
    } else if (configName == "Tile") {
      fileInput >> entityName >> roomPos.x >> roomPos.y >> gridPos.x >>
          gridPos.y >> tileMovement >> tileBlockMovement;
      auto tileNode = m_entityManager.addEntity("Tile");
      tileNode->add<CAnimation>(m_game->assets().getAnimation(entityName),
                                true);
      vec2 tilePosition = gridToMidPixel(gridPos.x, gridPos.y, tileNode);
      vec2 roomPosition = worldPositionRoom(roomPos);
      tileNode->add<CGridData>(roomPos, gridPos);
      Animation tileAnimation = tileNode->get<CAnimation>().animation;
      tileNode->add<CTransform>(roomPosition + tilePosition);
      tileNode->add<CBoundingBox>(tileAnimation.getSize(),
                                  tileAnimation.getSize(), tileMovement,
                                  tileBlockMovement);
    } else if (configName == "NPC") {
        int xpGiven = 0;
        fileInput >> entityName
            >> roomPos.x
            >> roomPos.y
            >> gridPos.x
            >> gridPos.y
            >> blockMovementNpc
            >> blockVisionNpc
            >> maxHealth
            >> damage
            >> xpGiven;
      auto NPCNode = m_entityManager.addEntity("NPC");
      NPCNode->add<CAnimation>(m_game->assets().getAnimation(entityName), true);
      NPCNode->add<CGridData>(roomPos, gridPos);
      vec2 NPCPosition = gridToMidPixel(gridPos.x, gridPos.y, NPCNode);
      vec2 roomPosition = worldPositionRoom(roomPos);
      Animation tileAnimation = NPCNode->get<CAnimation>().animation;
      NPCNode->add<CTransform>(roomPosition + NPCPosition);
      auto npcPositionTest = NPCNode->get<CTransform>().pos;
      NPCNode->add<CBoundingBox>(tileAnimation.getSize(),
                                 tileAnimation.getSize(), tileMovement,
                                 tileBlockMovement);
      NPCNode->add<CDamage>(damage);
      NPCNode->add<CExperience>(xpGiven);
      NPCNode->add<CHealth>(maxHealth, maxHealth);
      NPCNode->add<CInvincibility>(
          0); // 0 is how much at current moment npc can be invincible
      std::string behavior;
      if (fileInput >> behavior) {
        if (behavior == "Follow") {
          int speedFollow;
          fileInput >> speedFollow;
          NPCNode->add<CFollowPlayer>(NPCNode->get<CTransform>().pos,
                                      speedFollow);
        } else if (behavior == "Patrol") {
          NPCNode->add<CPatrol>();
          int speedNpc;
          int countOfPoints;
          fileInput >> speedNpc;
          fileInput >> countOfPoints;
          std::vector<vec2> &patrolPoints = NPCNode->get<CPatrol>().positions;
          NPCNode->get<CPatrol>().speed = speedNpc;
          int x, y;
          // Keep consuming pairs until line ends or file hits next keyword
          vec2 transformCoordinates;
          while (fileInput.peek() != '\n' && fileInput >> x >> y) {
            vec2 transformPosition = gridToMidPixel(x, y, NPCNode);
            transformCoordinates = roomPosition + transformPosition;
            patrolPoints.push_back(transformCoordinates);
          }
        }
      }
    } else if (configName == "Obstacle") {
      fileInput >> entityName >> roomPos.x >> roomPos.y;
      auto obstacleNode = m_entityManager.addEntity("Obstacle");
      obstacleNode->add<CObstacleData>();
      obstacleNode->get<CObstacleData>().name = entityName;
      obstacleNode->get<CObstacleData>().room = roomPos;
      std::vector<vec2> &obstaclePoints =
          obstacleNode->get<CObstacleData>().positions;
      std::string behavior;
      int x, y;
      if (fileInput >> behavior) {
        if (behavior == "Tiles") {
          while (fileInput.peek() != '\n' && fileInput >> x >> y) {
            obstaclePoints.push_back(vec2(x, y));
          }
        }
      }
    }
  }
  spawnPlayer();
}

vec2 Scene_Zelda::getPosition(int rx, int ry, int tx, int ty) const {
  // TODO:
  // Implement this function, which takes in the room (rx, ry)
  // as well as the tile (tx, ty), and return the vec2 game world
  // position of the center of the entity

  return vec2(0, 0);
}

void Scene_Zelda::spawnPlayer() {
  auto p = m_entityManager.addEntity("player");
  m_player = p;
  p->add<CTransform>(vec2(m_playerConfig.X, m_playerConfig.Y));
  p->get<CTransform>().prevPos = p->get<CTransform>().pos;
  p->add<CAnimation>(m_game->assets().getAnimation("LinkStandDown"), true);
  p->add<CBoundingBox>(vec2(m_playerConfig.CX, m_playerConfig.CY),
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

    bulletNode->add<CBoundingBox>(vec2(16, 16), vec2(16, 16), false, false);
    bulletNode->add<CLifespan>(120, 0);
    bulletNode->add<CAnimation>(m_game->assets().getAnimation("Bullet"), true);

    playerAttackSound.play();
}

int Scene_Zelda::levelUpXP(int currentLevel) const {
    if (currentLevel <= 1) {
        return 10;
    }
    float multiplier = 1.0f + (static_cast<float>(currentLevel) * 0.01f);
    return static_cast<int>(std::ceil(10.0f * multiplier));
}

void Scene_Zelda::gainXP(int amount) {
    if (amount <= 0 || !m_player->has<CExperience>()) {
        return;
    }

    auto& exp = m_player->get<CExperience>();
    exp.xp += amount;

    int requiredXP = levelUpXP(exp.level);
    while (exp.xp >= requiredXP) {
        exp.xp -= requiredXP;
        exp.level += 1;

        m_playerConfig.LEVEL = exp.level;

        requiredXP = levelUpXP(exp.level);
        playerLevelUpSound.play();
    }

    m_playerConfig.XP = exp.xp;
}

void Scene_Zelda::update() {
    if (!m_paused) {
        m_entityManager.update();

        sAI();
        sMovement();
        sStatus();
        sCollision();
        sAnimation();

        // Play low hp sound of player
        if (m_player->get<CHealth>().current <
            (m_player->get<CHealth>().max / 2.0f) / 2.0f) {
            if (playerLowHPSound.getStatus() != sf::Sound::Playing) {
                playerLowHPSound.play();
            }
        }
        
        m_currentFrame++;
    } else {
        m_pauseMenu.update();
    }
    sCamera();
    sRender();
}

void Scene_Zelda::sMovement() {
  // TODO:
  // Implement all player movement functionality here based on
  // the player's input component variables
  auto &playerTransform = m_player->get<CTransform>();
  auto &playerInput = m_player->get<CInput>();
  auto &playerAnimation = m_player->get<CAnimation>().animation;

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

  playerTransform.velocity = moveDirection * m_playerConfig.SPEED;
  playerTransform.prevPos = playerTransform.pos;
  playerTransform.pos += playerTransform.velocity;

  // Bullet movement
  for (auto& entity : m_entityManager.getEntities("bullet")) {
      auto& transform = entity->get<CTransform>();
      transform.prevPos = transform.pos;
      transform.pos += transform.velocity;
  }

  // NPC movement
  // Inside Scene_Zelda::sMovement()
  for (auto &entity : m_entityManager.getEntities("NPC")) {
    if (entity->has<CFollowPlayer>()) {
      auto &npcTransform = entity->get<CTransform>();
      if (npcTransform.pos.distance(m_player->get<CTransform>().pos) > 3) {
        npcPathFindProcess(entity);
        npcFollowProcess(entity);
      } else {
        npcTransform.velocity = vec2(0, 0);
      }
    }
  }
}

void Scene_Zelda::npcPathFindProcess(std::shared_ptr<Entity>& npcNode) {
    vec2 npcGridCoordinate = getCell(npcNode->get<CTransform>().pos, 64);
    vec2 playerGridCoordinate = getCell(m_player->get<CTransform>().pos, 64);
    vec2& npcRoom = npcNode->get<CGridData>().roomPosition;
    vec2& playerRoom = m_player->get<CGridData>().roomPosition;

    if (npcGridCoordinate == playerGridCoordinate) {
        return;
    }

    if (npcRoom == playerRoom && !npcNode->get<CFollowPlayer>().playerFollowing) {
        std::vector<vec2> obstacleCells;
        std::string roomNameNode = "Obstacle" + std::to_string((int)npcRoom.x) +
            std::to_string((int)npcRoom.y);
        for (auto& obstacleNode : m_entityManager.getEntities("Obstacle")) {
            if (obstacleNode->get<CObstacleData>().name == roomNameNode) {
                obstacleCells = obstacleNode->get<CObstacleData>().positions;
            }
        }

        std::vector<vec2> pathFindResult =
            pathFind(npcGridCoordinate, playerGridCoordinate, obstacleCells);

        if (!pathFindResult.empty()) {
            if (pathFindResult[0] == npcGridCoordinate) {
                if (pathFindResult.size() > 1) {
                    npcNode->get<CFollowPlayer>().playerPath = { pathFindResult[1] };
                    npcNode->get<CFollowPlayer>().playerFollowing = true;
                }
            }
            else {
                npcNode->get<CFollowPlayer>().playerPath = { pathFindResult[0] };
                npcNode->get<CFollowPlayer>().playerFollowing = true;
            }
        }
    }
}

void Scene_Zelda::npcPathFindToHomeProcess(std::shared_ptr<Entity> &npcNode) {
  vec2 npcGridCoordinate = getCell(npcNode->get<CTransform>().pos, 64);
  vec2 playerGridCoordinate = getCell(npcNode->get<CFollowPlayer>().home, 64);
  vec2 &npcRoom = npcNode->get<CGridData>().roomPosition;
  vec2 &playerRoom = m_player->get<CGridData>().roomPosition;

  if (npcRoom == playerRoom &&
      npcNode->get<CFollowPlayer>().playerFollowing == false) {
    std::vector<vec2> obstacleCells;
    std::string roomNameNode = "Obstacle" + std::to_string((int)npcRoom.x) +
                               std::to_string((int)npcRoom.y);
    for (auto &obstacleNode : m_entityManager.getEntities("Obstacle")) {
      if (obstacleNode->get<CObstacleData>().name == roomNameNode) {
        obstacleCells = obstacleNode->get<CObstacleData>().positions;
      }
    }
    std::vector<vec2> pathFindResult =
        pathFind(npcGridCoordinate, playerGridCoordinate, obstacleCells);
    if (pathFindResult.size() > 0) {
      auto pathNode = pathFindResult[0];
      if (pathNode == npcGridCoordinate) {
        if (pathFindResult.size() >= 1) {
          npcNode->get<CFollowPlayer>().playerPath = {pathFindResult[1]};
        }
      } else {
        npcNode->get<CFollowPlayer>().playerPath = {pathFindResult[0]};
      }
      npcNode->get<CFollowPlayer>().playerFollowing = true;
    }
  }
}

void Scene_Zelda::npcFollowProcess(std::shared_ptr<Entity>& npcNode) {
    auto& npcFollow = npcNode->get<CFollowPlayer>();
    auto& npcTransform = npcNode->get<CTransform>();
    npcTransform.velocity = vec2(0, 0);

    if (!npcFollow.playerFollowing || npcFollow.playerPath.empty()) {
        return;
    }

    auto pointPosition = npcFollow.playerPath[npcFollow.currentPosition];
    auto movementSpeed = npcFollow.speed;
    vec2 tilePosition = gridToMidPixel(pointPosition.x, pointPosition.y, npcNode);
    vec2 roomPosition = worldPositionRoom(npcNode->get<CGridData>().roomPosition);
    vec2 actualPosition = roomPosition + tilePosition;

    if (npcTransform.pos.distance(actualPosition) < 3) {
        if (npcFollow.currentPosition + 1 < npcFollow.playerPath.size()) {
            npcFollow.currentPosition += 1;
            pointPosition = npcFollow.playerPath[npcFollow.currentPosition];
            tilePosition = gridToMidPixel(pointPosition.x, pointPosition.y, npcNode);
            actualPosition = roomPosition + tilePosition;
        }
        else {
            npcFollow.playerFollowing = false;
            npcFollow.playerPath.clear();
            npcFollow.currentPosition = 0;
            return;
        }
    }

    vec2 npcNodeNormalize = npcTransform.pos.normalizeToTarget(actualPosition);
    npcTransform.velocity = vec2(npcNodeNormalize.x * movementSpeed,
        npcNodeNormalize.y * movementSpeed);
    npcTransform.pos += npcTransform.velocity * movementSpeed;
}

void Scene_Zelda::sDoAction(const Action& action) {
    // TODO:
    // Implement all actions described for the game here
    // Only the setting of the player's input component variables should be set
    // here Do minimal logic in this function

    if (action.name() == eActionNames::MOUSE_MOVE) {
        m_mousePos = action.pos();

        if (m_paused) {
            m_pauseMenu.handleAction(action, m_game->window(),
                m_game->window().getDefaultView());
        }
        return;
    }

    if (action.type() == eActionTypes::END) {
        switch (action.name()) {
        case eActionNames::UP:     m_player->get<CInput>().up = false; break;
        case eActionNames::LEFT:   m_player->get<CInput>().left = false; break;
        case eActionNames::RIGHT:  m_player->get<CInput>().right = false; break;
        case eActionNames::DOWN:   m_player->get<CInput>().down = false; break;
        case eActionNames::ATTACK: m_player->get<CInput>().attack = false; break;
        case eActionNames::LEFT_CLICK:
            if (m_paused) {
                m_pauseMenu.handleAction(action, m_game->window(),
                    m_game->window().getDefaultView());
            }
            break;
        default:
            break;
        }
        return;
    }

    if (action.type() == eActionTypes::START) {
        if (action.name() == eActionNames::PAUSE) {
            setPaused(!m_paused);
            if (m_paused) {
                m_pauseMenu.resetSelection();
            }
            return;
        }

        if (m_paused) {
            m_pauseMenu.handleAction(action, m_game->window(),
                m_game->window().getDefaultView());
            return;
        }

        switch (action.name()) {
            case eActionNames::PAUSE:            setPaused(!m_paused); break;
            case eActionNames::QUIT:             onEnd(); break;
            case eActionNames::TOGGLE_TEXTURE:   m_drawTextures = !m_drawTextures; break;
            case eActionNames::TOGGLE_COLLISION: m_drawCollision = !m_drawCollision; break;
            case eActionNames::TOGGLE_GRID:      m_drawGrid = !m_drawGrid; break;
            case eActionNames::UP:               m_player->get<CInput>().up = true; break;
            case eActionNames::LEFT:             m_player->get<CInput>().left = true; break;
            case eActionNames::RIGHT:            m_player->get<CInput>().right = true; break;
            case eActionNames::DOWN:             m_player->get<CInput>().down = true; break;
            case eActionNames::ATTACK:           m_player->get<CInput>().attack = true; break;
            default: break;
        }
    }
}

void Scene_Zelda::sAI() {
  // TODO: Implement enemy AI
  // Implement Follow behavior
  for (auto &npcNode : m_entityManager.getEntities("NPC")) {
    if (npcNode->has<CFollowPlayer>()) {
      lineOfView rayCast;
      rayCast.pointA = npcNode->get<CTransform>().pos;
      rayCast.pointB = m_player->get<CTransform>().pos;
      npcNode->get<CFollowPlayer>().playerVisible = true;
      for (auto &entity : m_entityManager.getEntities("Tile")) {
        auto cBBTile = entity->get<CBoundingBox>();
        auto tileTransform = entity->get<CTransform>();
        if (cBBTile.blockVision) {
          rectangleLineSide rectangleLines;
          lineOfView leftSideLine;
          lineOfView upSideLine;
          lineOfView rightSideLine;
          lineOfView downSideLine;
          leftSideLine.pointA = vec2(tileTransform.pos.x - cBBTile.halfSize.x,
                                     tileTransform.pos.y - cBBTile.halfSize.y);
          leftSideLine.pointB = vec2(tileTransform.pos.x - cBBTile.halfSize.x,
                                     tileTransform.pos.y + cBBTile.halfSize.y);
          upSideLine.pointA = vec2(tileTransform.pos.x - cBBTile.halfSize.x,
                                   tileTransform.pos.y - cBBTile.halfSize.y);
          upSideLine.pointB = vec2(tileTransform.pos.x + cBBTile.halfSize.x,
                                   tileTransform.pos.y - cBBTile.halfSize.y);
          rightSideLine.pointA = vec2(tileTransform.pos.x + cBBTile.halfSize.x,
                                      tileTransform.pos.y - cBBTile.halfSize.y);
          rightSideLine.pointB = vec2(tileTransform.pos.x + cBBTile.halfSize.x,
                                      tileTransform.pos.y + cBBTile.halfSize.y);
          downSideLine.pointA = vec2(tileTransform.pos.x - cBBTile.halfSize.x,
                                     tileTransform.pos.y + cBBTile.halfSize.y);
          downSideLine.pointB = vec2(tileTransform.pos.x + cBBTile.halfSize.x,
                                     tileTransform.pos.y + cBBTile.halfSize.y);
          rectangleLines.up = upSideLine;
          rectangleLines.down = downSideLine;
          rectangleLines.left = leftSideLine;
          rectangleLines.right = rightSideLine;

          Intersect leftLineIntresect;
          Intersect upLineIntersect;
          Intersect rightLineIntersect;
          Intersect downLineIntersect;

          leftLineIntresect =
              Physics::LineIntersect(rayCast.pointA, rayCast.pointB,
                                     leftSideLine.pointA, leftSideLine.pointB);
          upLineIntersect =
              Physics::LineIntersect(rayCast.pointA, rayCast.pointB,
                                     upSideLine.pointA, upSideLine.pointB);
          rightLineIntersect = Physics::LineIntersect(
              rayCast.pointA, rayCast.pointB, rightSideLine.pointA,
              rightSideLine.pointB);
          downLineIntersect =
              Physics::LineIntersect(rayCast.pointA, rayCast.pointB,
                                     downSideLine.pointA, downSideLine.pointB);
          if (leftLineIntresect.intersect) {
            npcNode->get<CFollowPlayer>().playerVisible = false;
          } else if (upLineIntersect.intersect) {
            npcNode->get<CFollowPlayer>().playerVisible = false;
          } else if (rightLineIntersect.intersect) {
            npcNode->get<CFollowPlayer>().playerVisible = false;
          } else if (downLineIntersect.intersect) {
            npcNode->get<CFollowPlayer>().playerVisible = false;
          }
        }
      }
    }
  }
}

vec2 Scene_Zelda::getCell(vec2 position, int cellSize) {
  int cellX = std::floor(position.x / cellSize);
  int cellY = std::floor(position.y / cellSize);
  return vec2(cellX, cellY);
}

void Scene_Zelda::sStatus() {
  // TODO:
  // Implement Lifespan here
  // Implement Invincibility Frames here
  if (m_playerConfig.ATTACK_COOLDOWN > 0.0f) {
    m_playerConfig.ATTACK_COOLDOWN -= 1.0f;
  }

  if (m_player->get<CInput>().attack && m_playerConfig.ATTACK_COOLDOWN <= 0.0f) {
    spawnBullet(m_player);
    m_playerConfig.ATTACK_COOLDOWN = (m_playerConfig.ATTACK_SPEED > 0.0f)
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
  vec2 &playerPosition = m_player->get<CTransform>().pos;
  vec2 &playerPrevPosition = m_player->get<CTransform>().prevPos;

  // Player & Bullet vs Tile collisions
  for (auto &tileNode : m_entityManager.getEntities("Tile")) {
    bool tileBlockMove = tileNode->get<CBoundingBox>().blockMove;
    std::string animationName = tileNode->get<CAnimation>().animation.getName();

    // Player vs Tile
    vec2 overlap = m_worldPhysics.GetOverlap(m_player, tileNode);
    vec2 overlapPrev = m_worldPhysics.GetPreviousOverlap(m_player, tileNode);
    if (overlap.x > 0 && overlap.y > 0) {
      if (animationName == "TileHeart") {
        auto &playerHealth = m_player->get<CHealth>();
        if (playerHealth.current < playerHealth.max) {
          tileNode->destroy();
          playerHealth.current = playerHealth.max;
        }
      } else if (animationName == "TileStair") {
        for (auto &destNode : m_entityManager.getEntities("Tile")) {
          if (destNode->get<CAnimation>().animation.getName() == "TileBlack") {
            m_player->get<CTransform>().pos = destNode->get<CTransform>().pos;
            break;
          }
        }
      }

      if (tileBlockMove) {
        if (overlapPrev.x < overlap.x) {
          playerPosition.x = playerPrevPosition.x;
        }
        if (overlapPrev.y < overlap.y) {
          playerPosition.y = playerPrevPosition.y;
        }
      }
    }

    // Bullet vs Solid Wall Tile
    if (tileBlockMove) {
      for (auto &bulletNode : m_entityManager.getEntities("bullet")) {
        vec2 bOverlap = m_worldPhysics.GetOverlap(bulletNode, tileNode);
        if (bOverlap.x > 0 && bOverlap.y > 0) {
          bulletNode->destroy();
        }
      }
    }
  }

  // NPC collision
  auto &playerInvinc = m_player->get<CInvincibility>().iframes;

  for (auto &npcNode : m_entityManager.getEntities("NPC")) {
    int &npcInvinc = npcNode->get<CInvincibility>().iframes;

    // Bullet vs. NPC
    for (auto &bulletNode : m_entityManager.getEntities("bullet")) {
      vec2 overlap = m_worldPhysics.GetOverlap(bulletNode, npcNode);
      if (overlap.x > 0 && overlap.y > 0) {
        if (npcInvinc == 0) {
          int finalDamage = m_playerConfig.DAMAGE;
          float critChance = m_playerConfig.CRIT + (m_playerConfig.LUCK * 0.5f);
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
      if (playerInvinc == 0 && m_player->get<CHealth>().current > 0) {
        int rawDamage = npcNode->has<CDamage>() ? npcNode->get<CDamage>().damage : 1;
        int damageTaken = std::max(1, rawDamage - m_playerConfig.ARMOR);
        m_player->get<CHealth>().current =
            std::max(0, m_player->get<CHealth>().current - damageTaken);
        playerHitSound.play();
        playerInvinc = 1;
      }
    }
  }

  // Tick Player invincibility & check death once per frame
  if (playerInvinc > 0) {
    if (m_player->get<CHealth>().current <= 0) {
      playerDieSound.play();
      playerInvinc = 0;
      m_player->get<CHealth>().current = m_playerConfig.HEALTH;
      m_player->get<CTransform>().pos = vec2(m_playerConfig.X, m_playerConfig.Y);
    } else {
      playerInvinc -= 1;
    }
  }
}

void Scene_Zelda::destroyAnimationCreate(vec2 position) {
  auto explodeNode = m_entityManager.addEntity("Explosion");
  explodeNode->add<CAnimation>(m_game->assets().getAnimation("Explosion"),
                               true);
  explodeNode->add<CTransform>(position);
}

void Scene_Zelda::sAnimation() {
  // TODO:
  // Implement player facing direction animation
  // Implement sword animation based on player facing
  // The sword should move if the player changes direction mid swing
  // Implement destruction of entities with non-repeating finished animations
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

std::string Scene_Zelda::playerMovingToRoomDirection() {
  vec2 playerPosition = m_player->get<CTransform>().pos;
  auto windowSize = m_game->window().getSize();
  sf::View view = m_game->window().getView();
  sf::Vector2f viewCenter = view.getCenter();
  sf::Vector2f size = view.getSize();
  // viewPosition is top left coordinates of view port
  vec2 viewPosition =
      vec2((viewCenter.x - size.x / 2.f), (viewCenter.y - size.y / 2.f));
  if (playerPosition.x > viewPosition.x + windowSize.x) {
    // Player moving to right room
    return "RIGHT";
  } else if (playerPosition.x < viewPosition.x) {
    // Player moving to left room
    return "LEFT";
  } else if (playerPosition.y > viewPosition.y + windowSize.y) {
    // Player moving down room
    return "DOWN";
  } else if (playerPosition.y < viewPosition.y) {
    // Player moving up room
    return "UP";
  } else {
    // Player in range of room
    return "IN_ROOM";
  }
}

void Scene_Zelda::onEnd() {
  // TODO
  // When the scene ends, change back to the MENU scene
  // Stop the music
  // Play the menu music
  // Use m_game->changeScene(correct params);
  m_game->changeScene("MENU", std::make_shared<Scene_Menu>(m_game));
}

// void Scene_Zelda::setPaused(bool pause) {
//     m_paused = pause;
// }

void Scene_Zelda::sRender() {
  m_game->window().clear(sf::Color(255, 192, 122));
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

  // draw the grid so that can easily debug
  if (m_drawGrid) {
    float leftX = m_game->window().getView().getCenter().x - width() / 2.0;
    float rightX = leftX + width() + m_gridSize.x;
    float nextGridX = leftX - ((int)leftX % (int)m_gridSize.x);
    float topY = m_game->window().getView().getCenter().y - height() / 2.0;
    float bottomY = topY + height() + m_gridSize.y;
    float nextGridY = topY - ((int)topY % (int)m_gridSize.x);

    // draw room coordinate
    auto p = player();
    if (p) {
      vec2 r = getRoomXY(p->get<CTransform>().pos);
      m_gridText.setString("room \n" + std::to_string((int)r.x) + " " +
                           std::to_string((int)r.y));
      m_gridText.setPosition(leftX + m_gridSize.x + 3, topY + m_gridSize.y / 2);
      m_game->window().draw(m_gridText);
    }

    for (float x = nextGridX; x < rightX; x += m_gridSize.x) {
      drawLine(vec2(x, topY), vec2(x, bottomY));
    }

    for (float y = nextGridY; y < bottomY; y += m_gridSize.y) {
      drawLine(vec2(leftX, y), vec2(rightX, y));

      for (float x = nextGridX; x < rightX; x += m_gridSize.x) {
        int w = width();
        int h = height();
        std::string xCell =
            std::to_string(((((int)x % w) + w) % w) / (int)m_gridSize.x);
        std::string yCell =
            std::to_string(((((int)y % h) + h) % h) / (int)m_gridSize.y);
        m_gridText.setString("(" + xCell + "," + yCell + ")");
        m_gridText.setPosition(x + 3, y + 2);
        m_game->window().draw(m_gridText);
      }
    }
  }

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
      sf::Text pauseText("PAUSED", m_game->assets().getFont("Mario"), 48);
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

void Scene_Zelda::changePlayerStateTo(const std::string &state,
                                      const vec2 &facing) {}

vec2 Scene_Zelda::windowToWorld(const vec2 &pos) {
  auto view = m_game->window().getView();
  float wx = view.getCenter().x - width() / 2.0f;
  float wy = view.getCenter().y - height() / 2.0f;
  return {pos.x + wx, pos.y + wy};
}

vec2 Scene_Zelda::getRoomXY(const vec2 &pos) {
  auto winSize = m_game->window().getSize();
  int roomX = static_cast<int>(pos.x) / static_cast<int>(winSize.x);
  int roomY = static_cast<int>(pos.y) / static_cast<int>(winSize.y);
  if (pos.x < 0)
    roomX--;
  if (pos.y < 0)
    roomY--;
  return {(float)roomX, (float)roomY};
}

vec2 Scene_Zelda::gridToMidPixel(float gridX, float gridY,
                                 std::shared_ptr<Entity> entity) {
  // This function takes in a grid (x,y) position and an Entity
  //       Return a Vec2 indicating where the CENTER position of the Entity
  //       should be You must use the Entity's Animation size to position it
  //       correctly The size of the grid width and height is stored in
  //       m_gridSize.x and m_gridSize.y The bottom-left corner of the
  //       Animation should aligh with the bottom left of the grid cell
  sf::Vector2 windowSize = m_game->window().getSize();
  float positionByGridX = m_gridSize.x * gridX;
  float positionByGridY = m_gridSize.y * gridY;
  vec2 spriteSize = entity->get<CAnimation>().animation.getSize();
  vec2 result = vec2((positionByGridX + spriteSize.x / 2),
                     (positionByGridY + spriteSize.y / 2));
  return result;
}

vec2 Scene_Zelda::worldPositionRoom(vec2 roomCoordinates) {
  sf::Vector2 windowSize = m_game->window().getSize();
  return vec2(roomCoordinates.x * windowSize.x,
              roomCoordinates.y * windowSize.y);
}

void Scene_Zelda::initPauseMenu() {
    const sf::Font& font = m_game->assets().getFont("Mario");
    float centerX = static_cast<float>(m_game->window().getSize().x) / 2.0f;
    float centerY = static_cast<float>(m_game->window().getSize().y) / 2.0f;

    m_pauseMenu.set(font, 26, { 300.0f, 56.0f }, { centerX, centerY + 48.0f },76.0f);
    m_pauseMenu.addButton("CONTINUE", [this]() { setPaused(false); });
    m_pauseMenu.addButton("QUIT", [this]() { onEnd(); });
}