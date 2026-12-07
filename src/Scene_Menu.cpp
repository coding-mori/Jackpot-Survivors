#include <iostream>

#include "SFML/Graphics/View.hpp"
#include "SFML/Window/Event.hpp"

#include "../include/Action.h"
#include "../include/Assets.h"
#include "../include/GameEngine.h"
#include "../include/Physics.h"
#include "../include/Scene_Menu.h"
#include "../include/Scene_Zelda.h"


Scene_Menu::Scene_Menu(GameEngine *gameEngine) : Scene(gameEngine) {
    init();
}

void Scene_Menu::init() {
    sf::View view = m_game->window().getView();
    view.setCenter(
            static_cast<float>(m_game->window().getSize().x) / 2.0f,
            static_cast<float>(m_game->window().getSize().y) / 2.0f
    );
    m_game->window().setView(view);

    registerAction(sf::Keyboard::W, eActionNames::UP);
    registerAction(sf::Keyboard::A, eActionNames::LEFT);
    registerAction(sf::Keyboard::S, eActionNames::DOWN);
    registerAction(sf::Keyboard::D, eActionNames::RIGHT);
    registerAction(sf::Keyboard::Up, eActionNames::UP);
    registerAction(sf::Keyboard::Left, eActionNames::UP);
    registerAction(sf::Keyboard::Down, eActionNames::DOWN);
	registerAction(sf::Keyboard::Right, eActionNames::DOWN);
    registerAction(sf::Keyboard::Space, eActionNames::PLAY);
    registerAction(sf::Keyboard::Return, eActionNames::PLAY);
    registerAction(sf::Keyboard::M, eActionNames::MUTE);
    registerAction(sf::Keyboard::Escape, eActionNames::QUIT);

    float centerX = static_cast<float>(m_game->window().getSize().x) / 2.0f;
    float windowHeight = static_cast<float>(m_game->window().getSize().y);

    m_titleMusic = m_game->assets().getSound("STitleTheme");
    m_titleMusic.play();

    m_menuText.setString("JACKPOT SURVIVORS");
    m_menuText.setFont(m_game->assets().getFont("chonkysmol"));
    m_menuText.setCharacterSize(64);
    m_menuText.setFillColor(sf::Color::White);
	m_menuText.setOutlineColor(sf::Color::Black);
	m_menuText.setOutlineThickness(5.0f);
    sf::FloatRect titleBounds = m_menuText.getLocalBounds();
    m_menuText.setOrigin(titleBounds.left + titleBounds.width / 2.0f,
                        titleBounds.top + titleBounds.height / 2.0f);
    m_menuText.setPosition(centerX, 250.0f);

    const sf::Vector2f buttonSize(300.0f, 56.0f);
    const float startY = 320.0f;
    const float spacingY = 80.0f;

	const sf::Font& font = m_game->assets().getFont("determination");
    m_mainMenu.set(font, 26, { 300.0f, 56.0f }, { centerX, 400.0f }, 80.0f);
    m_mainMenu.addButton("PLAY", [this]() {
        auto scene = std::make_shared<Scene_Zelda>(m_game, "config/level1.txt");
        if (!scene->isReady()) return;
        m_titleMusic.stop();
        m_game->changeScene("PLAY", scene);
    });
    m_mainMenu.addButton("QUIT", [this]() { onEnd(); });
}

void Scene_Menu::update() {
    m_mainMenu.update();
    sRender();
}

void Scene_Menu::onEnd() {
    m_game->quit();
}

void Scene_Menu::sDoAction(const Action &action) {
    if (m_mainMenu.handleAction(action, m_game->window(),
        m_game->window().getView())) {
        return;
    }

    if (action.type() == eActionTypes::START) {
        switch (action.name()) {
        case eActionNames::MUTE:
            if (m_titleMusic.getStatus() == sf::SoundSource::Playing) {
                m_titleMusic.stop();
            }
            else {
                m_titleMusic.play();
            }
            break;

        case eActionNames::QUIT:
            onEnd();
            break;

        default:
            break;
        }
    }
}

void Scene_Menu::sRender() {
    // set menu background
    m_game->window().clear(sf::Color(255, 229, 76));

    // draw title
    m_game->window().draw(m_menuText);

    // draw menu items
    m_mainMenu.draw(m_game->window());

    // Help text for controls
    sf::Text controls("WASD: MOVE  MOUSE: AIM SPACE: ATTACK  M: MUTE  ESC: BACK/QUIT", m_game->assets().getFont("determination"), 32);
    controls.setOutlineColor(sf::Color::Black);
    controls.setOutlineThickness(3.0f);
    auto bounds = controls.getLocalBounds();
    controls.setOrigin(bounds.left + bounds.width / 2, bounds.top + bounds.height / 2);
    auto view = m_game->window().getView();
    controls.setPosition(view.getCenter().x, view.getCenter().y + view.getSize().y / 2 - 32);
    m_game->window().draw(controls);
}
