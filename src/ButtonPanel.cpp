#include "../include/ButtonPanel.h"
#include <utility>

void ButtonPanel::set(const sf::Font& font, unsigned int charSize,
    sf::Vector2f buttonSize, sf::Vector2f center,
    float spacing, ButtonLayout layout) {
    m_font = &font;
    m_charSize = charSize;
    m_buttonSize = buttonSize;
    m_center = center;
    m_spacing = spacing;
    m_layout = layout;
    rebuildButtons();
}

void ButtonPanel::clear() {
    m_entries.clear();
    m_buttons.clear();
    m_selectedIndex = -1;
}

void ButtonPanel::addButton(const std::string& label,
    std::function<void()> onClick) {
    addButton(label, "", std::move(onClick));
}

void ButtonPanel::addButton(const std::string& label, const std::string& description,
    std::function<void()> onClick) {
    m_entries.push_back({ label, description, std::move(onClick) });
    rebuildButtons();
}

void ButtonPanel::rebuildButtons() {
    m_buttons.clear();
    if (!m_font || m_entries.empty()) {
        return;
    }

    const float count = static_cast<float>(m_entries.size());
    const float totalSpan = (count - 1.0f) * m_spacing;

    for (size_t i = 0; i < m_entries.size(); i++) {
        float offset = -totalSpan * 0.5f + static_cast<float>(i) * m_spacing;
        sf::Vector2f pos = (m_layout == ButtonLayout::Vertical)
            ? sf::Vector2f(m_center.x, m_center.y + offset)
            : sf::Vector2f(m_center.x + offset, m_center.y);

        const auto& entry = m_entries[i];
        m_buttons.emplace_back(entry.label, entry.description, *m_font, m_charSize,
            m_buttonSize, pos, entry.callback);
        if (entry.hasCustomFill) m_buttons.back().setFillColors(entry.idle, entry.hovered);
    }
}

void ButtonPanel::resetSelection() {
    m_selectedIndex = -1;
    for (auto& button : m_buttons) button.cancelPress();
}

void ButtonPanel::selectPrev() {
    if (m_buttons.empty()) {
        return;
    }
    m_selectedIndex = (m_selectedIndex > 0)
        ? m_selectedIndex - 1
        : static_cast<int>(m_buttons.size()) - 1;
}

void ButtonPanel::selectNext() {
    if (m_buttons.empty()) {
        return;
    }
    m_selectedIndex =
        (m_selectedIndex + 1) % static_cast<int>(m_buttons.size());
}

void ButtonPanel::triggerSelected() const {
    if (m_selectedIndex >= 0 &&
        m_selectedIndex < static_cast<int>(m_buttons.size())) {
        m_buttons[m_selectedIndex].trigger();
    }
}

bool ButtonPanel::handleAction(const Action& action, sf::RenderWindow& window,
    const sf::View& uiView) {
    if (m_buttons.empty()) {
        return false;
    }

    if (action.name() == eActionNames::MOUSE_MOVE) {
        sf::Vector2f mousePos = window.mapPixelToCoords(
            sf::Vector2i(static_cast<int>(action.pos().x),
                static_cast<int>(action.pos().y)),
            uiView);

        int hoveredIndex = -1;
        for (int i = 0; i < static_cast<int>(m_buttons.size()); i++) {
            if (m_buttons[i].contains(mousePos)) {
                m_selectedIndex = i;
                return true;
            }
        }

        m_selectedIndex = hoveredIndex;
        return m_selectedIndex != -1;
    }

    if (action.type() == eActionTypes::START) {
        switch (action.name()) {
            case eActionNames::MENU_PREVIOUS:
            case eActionNames::UP:
            case eActionNames::LEFT:
                selectPrev();
                return true;

            case eActionNames::MENU_NEXT:
            case eActionNames::DOWN:
            case eActionNames::RIGHT:
                selectNext();
                return true;

            case eActionNames::PLAY:
            case eActionNames::ATTACK:
                triggerSelected();
                return true;

            case eActionNames::LEFT_CLICK: {
                resetSelection();
                sf::Vector2f mousePos = window.mapPixelToCoords(
                    sf::Vector2i(static_cast<int>(action.pos().x),
                        static_cast<int>(action.pos().y)),
                    uiView);
                for (int i = 0; i < static_cast<int>(m_buttons.size()); i++) {
                    if (m_buttons[i].onMouseDown(mousePos)) {
                        m_selectedIndex = i;
                        return true;
                    }
                }
                return false;
            }

            default:
                return false;
        }
    }

    if (action.type() == eActionTypes::END &&
        action.name() == eActionNames::LEFT_CLICK) {
        sf::Vector2f mousePos = window.mapPixelToCoords(
            sf::Vector2i(static_cast<int>(action.pos().x),
                static_cast<int>(action.pos().y)),
            uiView);
        for (auto& button : m_buttons) {
            if (button.onMouseUp(mousePos)) {
                return true;
            }
        }
    }

    return false;
}

void ButtonPanel::update() {
    for (int i = 0; i < static_cast<int>(m_buttons.size()); i++) {
        m_buttons[i].update(i == m_selectedIndex);
    }
}

void ButtonPanel::draw(sf::RenderWindow& window) const {
    for (const auto& button : m_buttons) {
        button.draw(window);
    }
}
void ButtonPanel::setButton(int index, const std::string& label, sf::Color idle, sf::Color hovered) {
    setButton(index, label, "", idle, hovered);
}

void ButtonPanel::setButton(int index, const std::string& label, const std::string& description,
    sf::Color idle, sf::Color hovered) {
    if (index < 0 || index >= static_cast<int>(m_entries.size())) return;
    auto& entry = m_entries[index];
    entry.label = label;
    entry.description = description;
    entry.hasCustomFill = true;
    entry.idle = idle;
    entry.hovered = hovered;
    if (m_buttons.empty()) return;
    m_buttons[index].setText(label, description);
    m_buttons[index].setFillColors(idle, hovered);
}
