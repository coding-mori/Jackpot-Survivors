#pragma once

#include "Action.h"
#include "UIButton.h"
#include <SFML/Graphics.hpp>
#include <functional>
#include <string>
#include <vector>

enum class ButtonLayout {
    Vertical,
    Horizontal
};

class ButtonPanel {
    struct ButtonEntry {
        std::string label;
        std::string description;
        std::function<void()> callback;
        bool hasCustomFill = false;
        sf::Color idle, hovered;
    };

    const sf::Font* m_font = nullptr;
    unsigned int m_charSize = 26;
    sf::Vector2f m_buttonSize{ 300.0f, 56.0f };
    sf::Vector2f m_center{ 0.0f, 0.0f };
    float m_spacing = 76.0f;
    ButtonLayout m_layout = ButtonLayout::Vertical;

    std::vector<ButtonEntry> m_entries;
    std::vector<UIButton> m_buttons;
    int m_selectedIndex = -1;

public:
    ButtonPanel() = default;

    void set(const sf::Font& font, unsigned int charSize,
        sf::Vector2f buttonSize, sf::Vector2f center, float spacing,
        ButtonLayout layout = ButtonLayout::Vertical);

    void clear();
    void addButton(const std::string& label, std::function<void()> onClick);
    void setButton(int index, const std::string& label, sf::Color idle, sf::Color hovered);
    void setButton(int index, const std::string& label, const std::string& description,
        sf::Color idle, sf::Color hovered);
    void addButton(const std::string& label, const std::string& description,
        std::function<void()> onClick);
    void resetSelection();

    void selectPrev();
    void selectNext();
    void triggerSelected() const;

    bool handleAction(const Action& action, sf::RenderWindow& window,
        const sf::View& uiView);

    void update();
    void draw(sf::RenderWindow& window) const;

private:
    void rebuildButtons();
};