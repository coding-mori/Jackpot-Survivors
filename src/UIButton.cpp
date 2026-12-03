#include "../include/UIButton.h"
#include <utility>

UIButton::UIButton(const std::string& text, const sf::Font& font,
    unsigned int charSize, sf::Vector2f size,
    sf::Vector2f centerPos, std::function<void()> onClick)
    : m_onClick(std::move(onClick)) {
    m_box.setSize(size);
    m_box.setOrigin(size.x / 2.0f, size.y / 2.0f);
    m_box.setPosition(centerPos);
    m_box.setFillColor(m_idleFill);
    m_box.setOutlineColor(m_idleOutline);
    m_box.setOutlineThickness(2.0f);

    m_label.setFont(font);
    m_label.setCharacterSize(charSize);
    m_label.setFillColor(m_idleText);
    m_label.setPosition(centerPos);
    setText(text);
}

void UIButton::setText(const std::string& text) {
    m_label.setString(text);
    sf::FloatRect bounds = m_label.getLocalBounds();
    m_label.setOrigin(bounds.left + bounds.width / 2.0f,
        bounds.top + bounds.height / 2.0f);
}

void UIButton::update(bool selected) {
    m_box.setFillColor(selected ? m_hoverFill : m_idleFill);
    m_box.setOutlineColor(selected ? m_hoverOutline : m_idleOutline);
    m_box.setOutlineThickness(selected ? 3.0f : 2.0f);
    m_label.setFillColor(selected ? m_hoverText : m_idleText);

    float targetScale = m_isPressed ? 0.98f : (selected ? 1.02f : 1.0f);
    m_currentScale += (targetScale - m_currentScale) * 0.2f;

    m_box.setScale(m_currentScale, m_currentScale);
    m_label.setScale(m_currentScale, m_currentScale);
}

bool UIButton::onMouseDown(sf::Vector2f point) {
    m_isPressed = contains(point);
    return m_isPressed;
}

bool UIButton::onMouseUp(sf::Vector2f point) {
    bool doTrigger = m_isPressed && contains(point);
    m_isPressed = false;
    if (doTrigger) {
        trigger();
    }
    return doTrigger;
}

void UIButton::trigger() const {
    if (m_onClick) {
        m_onClick();
    }
}

bool UIButton::contains(sf::Vector2f point) const {
    return m_box.getGlobalBounds().contains(point);
}

void UIButton::draw(sf::RenderWindow& window) const {
    window.draw(m_box);
    window.draw(m_label);
}