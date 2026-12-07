#include <sstream>
#include "../include/Scene_Zelda.h"
#include "../include/GameEngine.h"

void Scene_Zelda::initPauseMenu() {
    const sf::Font& font = m_game->assets().getFont("determination");
    float centerX = static_cast<float>(m_game->window().getSize().x) / 2.0f;
    float centerY = static_cast<float>(m_game->window().getSize().y) / 2.0f;

    m_pauseMenu.set(font, 26, { 300.0f, 56.0f }, { centerX, centerY + 48.0f },76.0f);
    m_pauseMenu.addButton("CONTINUE", [this]() { resumeGame(); });
    m_pauseMenu.addButton("QUIT", [this]() { onEnd(); });
}

void Scene_Zelda::beginOffer() {
    auto& playerInput = m_player->get<CInput>();
    playerInput.up = playerInput.down = playerInput.left = playerInput.right = playerInput.attack = false;
    m_selectedUpgradeIndex = -1;
    m_offerTime = 0;
    m_revealed = 0;
    m_tripleMessage.clear();
    m_frameClock.restart();
    modSpinningSound.setLoop(false);
    modSpinningSound.play();
    m_upgradeOptions = drawOffer(m_gameConfig, m_playerConfig.LUCK);
    m_upgradeMenu.clear();
    for (std::size_t i = 0; i < m_upgradeOptions.size(); ++i) {
        m_upgradeMenu.addButton("?", [this, i]{ m_selectedUpgradeIndex = static_cast<int>(i); });
    }
}

void Scene_Zelda::updateOffer(double seconds) {
    m_offerTime += seconds;
    if (!m_tripleMessage.empty()) {
        if (m_offerTime >= 1.25) finishOffer();
        return;
    }
    const double revealTimes[] = {0.5, 1.25, 2.5};
    const sf::Color idle[] = {{230, 231, 231}, {50, 197,239}, {255, 75, 43}, {255, 229, 76}};
    const sf::Color hovered[] = {{224, 225, 225}, {0, 183, 235}, {255, 56, 20}, {255, 219, 0}};
    while (m_revealed < 3 && m_offerTime >= revealTimes[m_revealed]) {
        const auto& mod = m_gameConfig.mods[m_upgradeOptions[m_revealed]];
        m_upgradeMenu.setButton(m_revealed, s_tierNames[mod.tier], describe(mod),
                                idle[mod.tier], hovered[mod.tier]);
        if (mod.tier != JACKPOT) { 
            modRevealSound.play();
        } else {
            modJackpotSound.play();
        }
        ++m_revealed;
        if (m_revealed == 3) {
            const auto& first = m_gameConfig.mods[m_upgradeOptions[0]];
            if (first.stat == m_gameConfig.mods[m_upgradeOptions[1]].stat &&
                first.stat == m_gameConfig.mods[m_upgradeOptions[2]].stat) {
                for (auto index : m_upgradeOptions) applyUpgrade(m_gameConfig.mods[index]);
                modJackpotSound.play();
                m_tripleMessage = first.tier == JACKPOT ? "JACKPOT" : s_statDisplayNames[first.stat] + " UP";
                m_offerTime = 0;
            }
        }
    }
    m_upgradeMenu.update();
}

void Scene_Zelda::acceptChoice() {
    if (m_selectedUpgradeIndex < 0 || m_revealed < 3 || !m_tripleMessage.empty()) return;
    applyUpgrade(m_gameConfig.mods[m_upgradeOptions[m_selectedUpgradeIndex]]);
    finishOffer();
}

void Scene_Zelda::applyUpgrade(const UpgradeMod& mod) {
    auto& hp = m_player->get<CHealth>();
    const auto& bonus = mod.bonus;
    m_playerConfig.HEALTH += static_cast<int>(bonus[MaxHP]);
    m_playerConfig.DAMAGE += static_cast<int>(bonus[Damage]);
    m_playerConfig.ATTACK_SPEED += bonus[AttackSpeed];
    m_playerConfig.SPEED += bonus[MoveSpeed];
    m_playerConfig.ARMOR += static_cast<int>(bonus[Armor]);
    m_playerConfig.CRIT += bonus[Crit];
    m_playerConfig.LUCK += static_cast<int>(bonus[Luck]);
    hp.max = m_playerConfig.HEALTH;
    hp.current += static_cast<int>(bonus[MaxHP]);
}

void Scene_Zelda::finishOffer() {
    m_selectedUpgradeIndex = -1;
    if (--m_pendingOffers > 0) beginOffer();
    m_frameClock.restart();
    m_accumulatedTime = 0;
}

void Scene_Zelda::resumeGame() {
    setPaused(false);
    m_accumulatedTime = 0;
    m_frameClock.restart();
}

void Scene_Zelda::sDoAction(const Action& action) {
    if (!isReady()) return;
    if (m_gameOver) {
        m_deathMenu.handleAction(action, m_game->window(), m_game->window().getDefaultView());
        return;
    }
    if (m_pendingOffers && !m_paused && action.name() != eActionNames::PAUSE &&
        (m_revealed < 3 || !m_tripleMessage.empty())) return;
    // TODO:
    // Implement all actions described for the game here
    // Only the setting of the player's input component variables should be set
    // here Do minimal logic in this function

    if (action.name() == eActionNames::MOUSE_MOVE) {
        m_mousePos = action.pos();

        if (m_paused) {
            m_pauseMenu.handleAction(action, m_game->window(),
                m_game->window().getDefaultView());
        } else if (m_pendingOffers > 0) {
            m_upgradeMenu.handleAction(action, m_game->window(), m_game->window().getDefaultView());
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
            } else if (m_pendingOffers > 0) {
                m_upgradeMenu.handleAction(action, m_game->window(), m_game->window().getDefaultView());
                acceptChoice();
            }
            break;
        default:
            break;
        }
        return;
    }

    if (action.type() == eActionTypes::START) {
        if (action.name() == eActionNames::PAUSE) {
            if (m_paused) {
                resumeGame();
            } else {
                setPaused(true);
                if (m_pendingOffers > 0) m_upgradeMenu.resetSelection();
                m_pauseMenu.resetSelection();
            }
            return;
        }

        if (m_paused) {
            m_pauseMenu.handleAction(action, m_game->window(),
                m_game->window().getDefaultView());
            return;
        }

        if (m_pendingOffers > 0) {
            m_upgradeMenu.handleAction(action, m_game->window(), m_game->window().getDefaultView());
            acceptChoice();
            return;
        }

        switch (action.name()) {
            case eActionNames::PAUSE:            setPaused(!m_paused); break;
            case eActionNames::QUIT:             onEnd(); break;
            case eActionNames::TOGGLE_TEXTURE:   m_drawTextures = !m_drawTextures; break;
            case eActionNames::TOGGLE_COLLISION: m_drawCollision = !m_drawCollision; break;
            case eActionNames::UP:               m_player->get<CInput>().up = true; break;
            case eActionNames::LEFT:             m_player->get<CInput>().left = true; break;
            case eActionNames::RIGHT:            m_player->get<CInput>().right = true; break;
            case eActionNames::DOWN:             m_player->get<CInput>().down = true; break;
            case eActionNames::ATTACK:           m_player->get<CInput>().attack = true; break;
            default: break;
        }
    }
}

void Scene_Zelda::drawUpgradeMenu() {
    auto& window = m_game->window();
    const auto view = window.getDefaultView();
    const auto& font = m_game->assets().getFont("determination");
    const auto& exp = m_player->get<CExperience>();
    sf::RectangleShape overlay(view.getSize());
    overlay.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(overlay);
    sf::Text heading;
    float headingY = view.getCenter().y - 136;
    int rewardLevel = exp.level - m_pendingOffers + 1;
    heading.setString("LEVEL " + std::to_string(rewardLevel) + " - CHOOSE YOUR UPGRADE");
    heading.setFont(font);
    heading.setCharacterSize(32);
    const auto rect = heading.getLocalBounds();
    heading.setOrigin(rect.left + rect.width / 2, rect.top + rect.height / 2);
    heading.setPosition(view.getCenter().x, headingY);
    window.draw(heading);
    m_upgradeMenu.draw(window);
    if (!m_tripleMessage.empty()) {
        sf::RectangleShape banner({view.getSize().x, 68});
        banner.setPosition(0, view.getCenter().y - 34);
        banner.setFillColor(sf::Color(39,31,48));
        window.draw(banner);
        heading.setString(m_tripleMessage);
        auto bounds = heading.getLocalBounds();
        heading.setOrigin(bounds.left + bounds.width/2, bounds.top + bounds.height/2);
        heading.setPosition(view.getCenter());
        window.draw(heading);
    }
}

void Scene_Zelda::drawDeathMenu() {
    auto& window = m_game->window();
    const auto view = window.getDefaultView();
    sf::RectangleShape shade(view.getSize());
    shade.setFillColor(sf::Color(25,18,26,230));
    window.draw(shade);
    sf::Text title("GAME OVER", m_game->assets().getFont("determination"), 48);
    auto bounds = title.getLocalBounds();
    title.setOrigin(bounds.left + bounds.width/2, bounds.top + bounds.height/2);
    title.setPosition(view.getCenter().x, view.getCenter().y - 100);
    window.draw(title);
    m_deathMenu.draw(window);
}

static std::string statValue(float value) {
    std::ostringstream text;
    text << value;
    return text.str();
}

void Scene_Zelda::drawStats() {
    auto& window = m_game->window();
    const auto& health = m_player->get<CHealth>();
    const auto& exp = m_player->get<CExperience>();
    const std::string labels[] = {"Luck", "HP", "Armor", "XP", "Level", "Damage", "Attack Speed", "Crit", "Move Speed"};
    const std::string values[] = {
        std::to_string(m_playerConfig.LUCK),
        std::to_string(health.max) + "/" + std::to_string(health.current),
        std::to_string(m_playerConfig.ARMOR),
        std::to_string(levelUpXP(exp.level)) + "/" + std::to_string(exp.xp),
        std::to_string(exp.level), std::to_string(m_playerConfig.DAMAGE),
        statValue(m_playerConfig.ATTACK_SPEED), statValue(m_playerConfig.CRIT) + "%",
        statValue(m_playerConfig.SPEED)
    };
    const sf::Color colors[] = { {255, 229, 76, 200}, {236, 19, 19, 200}, {229, 228, 226, 200}, {000, 191, 255, 200},
                                 {0, 0, 0, 200}, {0, 0, 0, 200}, {0, 0, 0, 200}, {0, 0, 0, 200}, {0, 0, 0, 200} };
    const auto& font = m_game->assets().getFont("determination");
    for (int row = 0; row < 9; ++row) {
        float y = window.getDefaultView().getSize().y - 216.f + row * 23;
        sf::RectangleShape band({206,23});
        band.setPosition(12,y);
        band.setFillColor(colors[row]);
        window.draw(band);
        sf::Text label(labels[row],font,17);
        sf::Text value(values[row],font,17);
        label.setPosition(18,y);
        value.setPosition(145,y);
        window.draw(label);
        window.draw(value);
    }
}
