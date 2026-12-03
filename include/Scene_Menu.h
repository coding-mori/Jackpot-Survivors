#ifndef SCENE_MENU_H
#define SCENE_MENU_H

#include <map>
#include <memory>
#include <deque>

#include "SFML/Graphics/Text.hpp"
#include "Scene.h"
#include "EntityManager.h"
#include "ButtonPanel.h"

class Scene_Menu : public Scene {
protected:
    std::string m_title;
    sf::Sound m_titleMusic;
    sf::Text m_menuText;
    ButtonPanel m_mainMenu;
    int m_selectedMenuIndex = 0;

    void init();

    void update() override;

    void onEnd() override;

    void sDoAction(const Action &action) override;

public:
    explicit Scene_Menu(GameEngine *gameEngine = nullptr);

    void sRender() override;
};

#endif //SCENE_MENU_H
