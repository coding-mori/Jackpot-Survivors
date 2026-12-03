#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

class UIButton {
    sf::RectangleShape m_box;
    sf::Text m_label;
    std::function<void()> m_onClick;

    float m_currentScale = 1.0f;
    bool m_isPressed = false;

    sf::Color m_idleFill = sf::Color(255, 255, 255, 153);
    sf::Color m_idleOutline = sf::Color(0, 0, 0, 255);
    sf::Color m_idleText = sf::Color(0, 0, 0, 255);
    sf::Color m_hoverFill = sf::Color(0, 0, 0, 85);
    sf::Color m_hoverOutline = sf::Color(255, 255, 255, 255);
    sf::Color m_hoverText = sf::Color(255, 255, 255, 255);
public:
    UIButton() = default;
    UIButton(const std::string& text, const sf::Font& font, unsigned int charSize,
        sf::Vector2f size, sf::Vector2f centerPos,
        std::function<void()> onClick);

    void setText(const std::string& text);
    void update(bool selected);
    bool onMouseDown(sf::Vector2f point);
    bool onMouseUp(sf::Vector2f point);
    void trigger() const;
    bool contains(sf::Vector2f point) const;
    void draw(sf::RenderWindow& window) const;
};
