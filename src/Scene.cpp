#include "../include/Scene.h"
#include "../include/GameEngine.h"


Scene::Scene() = default;

Scene::Scene(GameEngine *gameEngine) : m_game(gameEngine) {}

Scene::~Scene() = default;

void Scene::doAction(const Action &action) {
    sDoAction(action);
}

void Scene::setPaused(bool paused) {
    if (m_paused == paused) return;
    m_paused = paused;

    if (paused) {
        for (sf::Sound* sound : m_sceneSounds) {
            if (sound->getStatus() == sf::Sound::Playing) {
                sound->pause();
                m_pausedSounds.push_back(sound);
            }
        }
    }
    else {
        for (sf::Sound* sound : m_pausedSounds) {
            if (sound->getStatus() == sf::Sound::Paused) {
                sound->play();
            }
        }
        m_pausedSounds.clear();
    }
}

void Scene::simulate(const size_t frames) {}

void Scene::registerAction(int inputKey, eActionNames actionName) {
    m_actionMap[inputKey] = actionName;
}

float Scene::width() const {
    return static_cast<float>(m_game->window().getSize().x);
}

float Scene::height() const {
    return static_cast<float>(m_game->window().getSize().y);
}

size_t Scene::currentFrame() const {
    return m_currentFrame;
}

bool Scene::hasEnded() const {
    return m_hasEnded;
}

const ActionMap &Scene::getActionMap() const {
    return m_actionMap;
}

void Scene::drawLine(const vec2 &p1, const vec2 &p2) {
    sf::Vertex line[] = {
            sf::Vertex(sf::Vector2f(p1.x, p1.y)),
            sf::Vertex(sf::Vector2f(p2.x, p2.y))
    };

    m_game->window().draw(line, 2, sf::Lines);
}
