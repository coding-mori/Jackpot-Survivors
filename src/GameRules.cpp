#include "../include/GameRules.h"
#include "../include/Random.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <iostream>
#include <limits>

#include <sstream>


const std::array<std::string, TierCount> s_tierNames{
    "COMMON", "RARE", "EPIC", "JACKPOT"
};
const std::array<std::string, StatCount> s_statNames{
    "MaxHP", "Damage", "AttackSpeed", "MoveSpeed", "Armor", "Crit", "Luck"
};
const std::array<std::string, StatCount> s_statDisplayNames{
    "HP", "DAMAGE", "ATTACK SPEED", "SPEED", "ARMOR", "CRIT CHANCE", "LUCK"
};

static std::string upper(std::string name) {
    for (char& letter : name) letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return name;
}

static bool configError(int line, const std::string& message) {
    std::cerr << "Level config (line " << line << "): " << message << '\n';
    return false;
}

static int findName(const std::string names[], int count, const std::string& name) {
    for (int i = 0; i < count; ++i) {
        if (upper(names[i]) == upper(name)) return i;
    }
    return -1;
}

static bool nonnegative(float value) { return std::isfinite(value) && value >= 0; }

static bool validStats(const GameStats& stats) {
    for (float value : stats) {
        if (!nonnegative(value)) return false;
    }
    for (Stat index : {MaxHP, Damage, Armor, Luck}) {
        if (std::floor(stats[index]) != stats[index] || stats[index] >= std::numeric_limits<int>::max()) return false;
    }
    return true;
}

static bool readMod(std::istream& row, UpgradeMod& mod) {
    std::string tier, stat;
    float points;
    if (!(row >> tier >> stat >> points) || !std::isfinite(points) || points <= 0) return false;
    int tierIndex = findName(s_tierNames.data(), TierCount, tier);
    int statIndex = findName(s_statNames.data(), StatCount, stat);
    if (tierIndex < 0 || statIndex < 0) return false;
    mod.tier = static_cast<Tier>(tierIndex);
    mod.stat = static_cast<Stat>(statIndex);
    mod.bonus[mod.stat] = points;
    if (mod.tier == JACKPOT) {
        if (mod.stat != Luck || points != 1) return false;
        for (int i = 0; i < Luck; ++i) mod.bonus[i] = 7;
        mod.stat = StatCount;
    }
    return validStats(mod.bonus);
}

float DirectorSettings::creditsPerSecond(float elapsedSeconds, int level) const {
    return baseRate + perMinute * std::max(0.f, elapsedSeconds) / 60.f
                    + perLevel * std::max(0, level - 1);
}

bool readGameConfig(std::istream& fileInput, GameConfig& levelConfig) {
    GameConfig config;
    bool gameSeen = false, playerSeen = false, directorSeen = false;
    bool waveSeen = false;
    std::array<bool, TierCount> tierSeen{};

    int lineNumber = 0;
    std::string line;
    while (std::getline(fileInput, line)) {
        ++lineNumber;
        line = line.substr(0, line.find('#'));
        std::istringstream row(line);
        std::string configName;
        if (!(row >> configName)) continue;
        configName = upper(configName);
        if (configName == "GAME") {
            if (gameSeen) return configError(lineNumber, "Invalid " + configName + " record.");
            row >> config.size.x >> config.size.y;
            if (row.fail()) return configError(lineNumber, "Invalid " + configName + " record.");
            gameSeen = true;
        } else if (configName == "PLAYER") {
            if (playerSeen) return configError(lineNumber, "Invalid " + configName + " record.");
            auto& stats = config.stats;
            row >> config.spawn.x >> config.spawn.y >> config.playerSize.x >> config.playerSize.y
                >> stats[MaxHP] >> stats[Damage] >> stats[AttackSpeed] >> config.initialCooldown
                >> stats[MoveSpeed] >> stats[Armor] >> stats[Crit] >> stats[Luck] >> config.level >> config.xp;
            if (row.fail() || !validStats(stats)) return configError(lineNumber, "Invalid " + configName + " record.");
            if (!(stats[MaxHP] > 0 && stats[AttackSpeed] > 0 && nonnegative(config.initialCooldown)
                    && config.level >= 1 && config.xp >= 0)) return configError(lineNumber, "Invalid " + configName + " record.");
            playerSeen = true;
        } else if (configName == "DIRECTOR") {
            if (directorSeen) return configError(lineNumber, "Invalid " + configName + " record.");
            auto& director = config.director;
            row >> director.startingCredits >> director.baseRate >> director.perMinute >> director.perLevel;
            if (row.fail()) return configError(lineNumber, "Invalid " + configName + " record.");
            if (!(nonnegative(director.startingCredits) && nonnegative(director.baseRate) &&
                    nonnegative(director.perMinute) && nonnegative(director.perLevel))) return configError(lineNumber, "Invalid " + configName + " record.");
            directorSeen = true;
        } else if (configName == "SPAWNWAVE") {
            auto& director = config.director;
            if (waveSeen || !(row >> director.waveDelay >> director.spawnSpacing >> director.enemyLimit)) return configError(lineNumber, "Invalid " + configName + " record.");
            if (!std::isfinite(director.waveDelay) || director.waveDelay <= 0 ||
                !std::isfinite(director.spawnSpacing) || director.spawnSpacing <= 0 ||
                director.enemyLimit < 1) return configError(lineNumber, "Invalid " + configName + " record.");
            waveSeen = true;
        } else if (configName == "ENEMY") {
            EnemyType enemy;
            row >> enemy.id >> enemy.animation >> enemy.hp >> enemy.damage >> enemy.xp >> enemy.speed >> enemy.cost >> enemy.weight >> enemy.behavior >> enemy.shotInterval;
            if (row.fail()) return configError(lineNumber, "Invalid " + configName + " record.");
            if (!(enemy.hp > 0 && enemy.damage >= 0 && enemy.xp >= 0 && enemy.speed >= 0 && enemy.cost > 0 &&
                    enemy.weight > 0)) return configError(lineNumber, "Invalid " + configName + " record.");
            const std::string behaviors[] = {"Melee", "Tank", "Exploder", "Mage", "Elite"};
            int behavior = findName(behaviors, 5, enemy.behavior);
            if (behavior < 0) return configError(lineNumber, "Unknown enemy behavior: " + enemy.behavior);
            enemy.behavior = behaviors[behavior];
            if (!nonnegative(enemy.shotInterval)) return configError(lineNumber, "Invalid " + configName + " record.");
            if ((enemy.behavior == "Mage" || enemy.behavior == "Elite") && enemy.shotInterval <= 0) return configError(lineNumber, "Invalid " + configName + " record.");
            for (const auto& existing : config.enemies) {
                if (existing.id == enemy.id) return configError(lineNumber, "Invalid " + configName + " record.");
            }
            config.enemies.push_back(enemy);
        } else if (configName == "TIER") {
            std::string name;
            row >> name;
            if (row.fail()) return configError(lineNumber, "Invalid " + configName + " record.");
            int tierIndex = findName(s_tierNames.data(), TierCount, name);
            if (tierIndex < 0) return configError(lineNumber, "Invalid " + configName + " record.");
            row >> config.weights[tierIndex];
            if (row.fail()) return configError(lineNumber, "Invalid " + configName + " record.");
            if (tierSeen[tierIndex] || !std::isfinite(config.weights[tierIndex]) || config.weights[tierIndex] < 0) return configError(lineNumber, "Invalid " + configName + " record.");
            tierSeen[tierIndex] = true;
        } else if (configName == "MOD") {
            UpgradeMod mod;
            if (!readMod(row, mod)) return configError(lineNumber, "Expected MOD <tier> <stat> <points>, or MOD JACKPOT LUCK 1.");
            for (const auto& existing : config.mods) {
                if (existing.tier == mod.tier && existing.stat == mod.stat) return configError(lineNumber, "Invalid " + configName + " record.");
            }
            config.mods.push_back(mod);
        } else {
            return configError(lineNumber, "Invalid " + configName + " record.");
        }
        std::string extra;
        if (row >> extra) return configError(lineNumber, "Unexpected field: " + extra);
    }
    if (!gameSeen || !playerSeen || !directorSeen) return configError(lineNumber, "Missing GAME, PLAYER or DIRECTOR.");
    if (!(config.playerSize.x > 0 && config.playerSize.y > 0 && config.size.x >= config.playerSize.x &&
            config.size.y >= config.playerSize.y)) return configError(lineNumber, "Player size does not fit the game.");
    const vec2 half = config.playerSize * 0.5f;
    if (!(config.spawn.x >= half.x && config.spawn.x <= config.size.x-half.x &&
            config.spawn.y >= half.y && config.spawn.y <= config.size.y-half.y)) return configError(lineNumber, "Player spawn is outside the game.");
    if (config.enemies.empty()) return configError(lineNumber, "No enemy definitions.");
    int eligible = 0;
    int modCount[TierCount] = {};
    for (const auto& mod : config.mods) {
        ++modCount[mod.tier];
        if (config.weights[mod.tier] > 0) ++eligible;
    }
    if (eligible < 1) return configError(lineNumber, "No selectable upgrades.");
    for (int i = 0; i < TierCount; ++i) {
        if (!tierSeen[i]) return configError(lineNumber, "Missing TIER " + s_tierNames[i] + ".");
        if (config.weights[i] > 0 && modCount[i] == 0) return configError(lineNumber, "Tier has weight but no mods.");
    }
    levelConfig = config;
    return true;
}

std::array<std::size_t, 3> drawOffer(const GameConfig& config, int luck) {
    std::vector<std::size_t> available[TierCount];
    for (std::size_t i = 0; i < config.mods.size(); ++i) {
        available[config.mods[i].tier].push_back(i);
    }

    auto weights = config.weights;
    double luckMultiplier = std::max(1, luck);
    weights[EPIC] *= luckMultiplier;
    weights[JACKPOT] *= luckMultiplier;
    std::array<std::size_t, 3> offer;
    for (int slot = 0; slot < 3; ++slot) {
        double totalWeight = 0;
        for (int tier = 0; tier < TierCount; ++tier) {
            if (!available[tier].empty()) totalWeight += weights[tier];
        }

        double roll = Random::roll() * totalWeight;
        int chosenTier = -1;
        for (int tier = 0; tier < TierCount; ++tier) {
            if (available[tier].empty() || weights[tier] == 0) continue;
            chosenTier = tier;
            roll -= weights[tier];
            if (roll < 0) break;
        }
        auto& choices = available[chosenTier];
        std::size_t index = static_cast<std::size_t>(Random::roll() * choices.size());
        if (index >= choices.size()) index = choices.size() - 1;
        offer[slot] = choices[index];
    }
    return offer;
}

std::string describe(const UpgradeMod& mod) {
    if (mod.tier == JACKPOT) return "+7 STATS +1 LUCK";
    std::ostringstream out;
    bool first = true;
    for (std::size_t i = 0; i < StatCount; ++i) {
        if (mod.bonus[i] == 0) continue;
        if (!first) out << ", ";
        out << '+' << mod.bonus[i] << ' ' << s_statDisplayNames[i];
        first = false;
    }
    return out.str();
}
