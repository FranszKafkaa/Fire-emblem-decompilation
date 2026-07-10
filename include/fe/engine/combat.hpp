#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace fe::engine {

enum class DamageType {
    Physical,
    Magical,
};

enum class ItemKind {
    Weapon,
    Staff,
    Consumable,
    Key,
    Other,
};

enum class WeaponType {
    Sword,
    Lance,
    Axe,
    Bow,
    Anima,
    Light,
    Dark,
    Staff,
    Other,
};

enum class TriangleResult {
    Neutral,
    Advantage,
    Disadvantage,
};

struct TriangleBonus {
    int might{};
    int hit{};
};

struct StatBlock {
    int hp{};
    int strength{};
    int skill{};
    int speed{};
    int luck{};
    int defense{};
    int resistance{};
    int constitution{};
    int move{};
};

struct GrowthRates {
    int hp{};
    int strength{};
    int skill{};
    int speed{};
    int luck{};
    int defense{};
    int resistance{};
};

struct ClassDefinition {
    int id{};
    std::string name;
    StatBlock base_stats;
    StatBlock max_stats;
    int promotion_bonus_id{};
};

struct CharacterDefinition {
    int id{};
    std::string name;
    int class_id{};
    int base_level{};
    StatBlock base_stats;
    GrowthRates growths;
};

struct Unit {
    std::string name;
    int character_id{};
    int class_id{};
    int level{};
    StatBlock stats;
    int current_hp{};
};

struct Weapon {
    std::string name;
    WeaponType type{WeaponType::Other};
    int might{};
    int hit{};
    int weight{};
    int crit{};
    int min_range{1};
    int max_range{1};
    DamageType damage_type{DamageType::Physical};
};

struct ItemDefinition {
    int id{};
    std::string name;
    ItemKind kind{ItemKind::Other};
    std::optional<Weapon> weapon;
    int uses{};
    int price{};
};

struct InventorySlot {
    int item_id{};
    int remaining_uses{};
};

struct Terrain {
    std::string name;
    int defense_bonus{};
    int avoid_bonus{};
    int healing_percent{};
};

struct TerrainDefinition {
    int id{};
    Terrain terrain;
    int movement_cost{1};
};

struct MapPosition {
    int x{};
    int y{};
};

struct MapSize {
    int width{};
    int height{};
};

struct MapTile {
    int terrain_id{};
};

struct MapDefinition {
    int id{};
    std::string name;
    MapSize size;
    std::vector<MapTile> tiles;
};

struct ChapterDefinition {
    int id{};
    std::string name;
    int map_id{};
    std::vector<int> player_character_ids;
};

struct BattleStats {
    int attack{};
    int defense{};
    int attack_speed{};
    int hit{};
    int avoid{};
    int crit{};
    int crit_avoid{};
    int damage{};
};

struct CombatForecast {
    BattleStats attacker;
    BattleStats defender;
    int displayed_hit{};
    int displayed_crit{};
    bool attacker_follow_up{};
    bool defender_follow_up{};
};

[[nodiscard]] StatBlock add_stats(const StatBlock& lhs, const StatBlock& rhs) noexcept;
[[nodiscard]] StatBlock clamp_stats(const StatBlock& stats, const StatBlock& caps) noexcept;
[[nodiscard]] Unit instantiate_unit(const CharacterDefinition& character, const ClassDefinition& unit_class);
[[nodiscard]] bool can_use_as_weapon(const ItemDefinition& item) noexcept;
[[nodiscard]] int default_item_uses(const ItemDefinition& item) noexcept;
[[nodiscard]] bool contains_position(MapSize size, MapPosition position) noexcept;
[[nodiscard]] std::optional<std::size_t> tile_index(MapSize size, MapPosition position) noexcept;
[[nodiscard]] const MapTile* tile_at(const MapDefinition& map, MapPosition position) noexcept;
[[nodiscard]] int weapon_burden(const StatBlock& stats, const Weapon& weapon) noexcept;
[[nodiscard]] int attack_speed(const StatBlock& stats, const Weapon& weapon) noexcept;
[[nodiscard]] int attack_power(const Unit& attacker, const Weapon& weapon) noexcept;
[[nodiscard]] TriangleResult weapon_triangle_result(WeaponType attacker, WeaponType defender) noexcept;
[[nodiscard]] TriangleBonus weapon_triangle_bonus(TriangleResult result) noexcept;
[[nodiscard]] int attack_power_with_triangle(const Unit& attacker, const Weapon& attack_weapon, const Weapon& defender_weapon) noexcept;
[[nodiscard]] int defense_power(const Unit& defender, const Weapon& weapon, const Terrain& terrain) noexcept;
[[nodiscard]] int hit_rate(const Unit& attacker, const Weapon& weapon) noexcept;
[[nodiscard]] int hit_rate_with_triangle(const Unit& attacker, const Weapon& attack_weapon, const Weapon& defender_weapon) noexcept;
[[nodiscard]] int avoid_rate(const Unit& defender, const Weapon& weapon, const Terrain& terrain) noexcept;
[[nodiscard]] int crit_rate(const Unit& attacker, const Weapon& weapon) noexcept;
[[nodiscard]] int crit_avoid_rate(const Unit& defender) noexcept;
[[nodiscard]] int displayed_hit_rate(const Unit& attacker, const Unit& defender, const Weapon& attack_weapon, const Weapon& defender_weapon, const Terrain& defender_terrain) noexcept;
[[nodiscard]] int displayed_crit_rate(const Unit& attacker, const Unit& defender, const Weapon& attack_weapon) noexcept;
[[nodiscard]] bool can_follow_up(const Unit& attacker, const Unit& defender, const Weapon& attack_weapon, const Weapon& defender_weapon) noexcept;
[[nodiscard]] int raw_damage(const Unit& attacker, const Unit& defender, const Weapon& weapon, const Terrain& defender_terrain) noexcept;
[[nodiscard]] BattleStats battle_stats(
    const Unit& attacker,
    const Unit& defender,
    const Weapon& attack_weapon,
    const Weapon& defender_weapon,
    const Terrain& defender_terrain
) noexcept;
[[nodiscard]] CombatForecast combat_forecast(
    const Unit& attacker,
    const Unit& defender,
    const Weapon& attack_weapon,
    const Weapon& defender_weapon,
    const Terrain& attacker_terrain,
    const Terrain& defender_terrain
) noexcept;

} // namespace fe::engine
