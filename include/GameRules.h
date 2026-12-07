#pragma once

#include "vec2.h"
#include <array>
#include <cstddef>
#include <istream>
#include <string>
#include <vector>


enum Stat { MaxHP, Damage, AttackSpeed, MoveSpeed, Armor, Crit, Luck, StatCount };
using GameStats = std::array<float, StatCount>;
enum Tier { COMMON, RARE, EPIC, JACKPOT, TierCount };
extern const std::array<std::string, TierCount> s_tierNames;

struct EnemyType {
    std::string id, animation, behavior;
    float shotInterval{};
    int hp{}, damage{}, xp{}, speed{}, cost{}, weight{};
};

struct UpgradeMod {
    Stat stat = StatCount;
    Tier tier{};
    GameStats bonus{};
};

struct DirectorSettings {
    float startingCredits{}, baseRate{}, perMinute{}, perLevel{};
    float waveDelay = 5.0f, spawnSpacing = 0.5f;
    int enemyLimit = 40;
    float creditsPerSecond(float elapsedSeconds, int level) const;
};

struct GameConfig {
    vec2 size{}, spawn{}, playerSize{};
    GameStats stats{};
    int level{}, xp{};
    float initialCooldown{};
    DirectorSettings director;
    std::vector<EnemyType> enemies;
    std::vector<UpgradeMod> mods;
    std::array<double, TierCount> weights{};
};

bool readGameConfig(std::istream& fileInput, GameConfig& levelConfig);
std::array<std::size_t, 3> drawOffer(const GameConfig& config, int luck);
std::string describe(const UpgradeMod& mod);

extern const std::array<std::string, StatCount> s_statDisplayNames;
