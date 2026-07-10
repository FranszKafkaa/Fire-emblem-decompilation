#include "fe/engine/combat.hpp"

namespace fe::engine {

StatBlock add_stats(const StatBlock& lhs, const StatBlock& rhs) noexcept
{
    StatBlock result;
    result.hp = lhs.hp + rhs.hp;
    result.strength = lhs.strength + rhs.strength;
    result.skill = lhs.skill + rhs.skill;
    result.speed = lhs.speed + rhs.speed;
    result.luck = lhs.luck + rhs.luck;
    result.defense = lhs.defense + rhs.defense;
    result.resistance = lhs.resistance + rhs.resistance;
    result.constitution = lhs.constitution + rhs.constitution;
    result.move = lhs.move + rhs.move;
    return result;
}

StatBlock clamp_stats(const StatBlock& stats, const StatBlock& caps) noexcept
{
    StatBlock result;
    result.hp = std::min(stats.hp, caps.hp);
    result.strength = std::min(stats.strength, caps.strength);
    result.skill = std::min(stats.skill, caps.skill);
    result.speed = std::min(stats.speed, caps.speed);
    result.luck = std::min(stats.luck, caps.luck);
    result.defense = std::min(stats.defense, caps.defense);
    result.resistance = std::min(stats.resistance, caps.resistance);
    result.constitution = std::min(stats.constitution, caps.constitution);
    result.move = std::min(stats.move, caps.move);
    return result;
}

Unit instantiate_unit(const CharacterDefinition& character, const ClassDefinition& unit_class)
{
    Unit unit;
    unit.name = character.name;
    unit.character_id = character.id;
    unit.class_id = unit_class.id;
    unit.level = character.base_level;
    unit.stats = clamp_stats(add_stats(character.base_stats, unit_class.base_stats), unit_class.max_stats);
    unit.current_hp = unit.stats.hp;
    return unit;
}

bool can_use_as_weapon(const ItemDefinition& item) noexcept
{
    return item.kind == ItemKind::Weapon && item.weapon.has_value();
}

int default_item_uses(const ItemDefinition& item) noexcept
{
    return std::max(item.uses, 0);
}

bool contains_position(MapSize size, MapPosition position) noexcept
{
    return position.x >= 0
        && position.y >= 0
        && position.x < size.width
        && position.y < size.height;
}

std::optional<std::size_t> tile_index(MapSize size, MapPosition position) noexcept
{
    if (!contains_position(size, position)) {
        return std::nullopt;
    }

    return static_cast<std::size_t>(position.y) * static_cast<std::size_t>(size.width)
        + static_cast<std::size_t>(position.x);
}

const MapTile* tile_at(const MapDefinition& map, MapPosition position) noexcept
{
    const auto index = tile_index(map.size, position);
    if (!index || *index >= map.tiles.size()) {
        return nullptr;
    }

    return &map.tiles[*index];
}

int weapon_burden(const StatBlock& stats, const Weapon& weapon) noexcept
{
    return std::max(weapon.weight - stats.constitution, 0);
}

int attack_speed(const StatBlock& stats, const Weapon& weapon) noexcept
{
    return std::max(stats.speed - weapon_burden(stats, weapon), 0);
}

int attack_power(const Unit& attacker, const Weapon& weapon) noexcept
{
    return attacker.stats.strength + weapon.might;
}

TriangleResult weapon_triangle_result(WeaponType attacker, WeaponType defender) noexcept
{
    if ((attacker == WeaponType::Sword && defender == WeaponType::Axe)
        || (attacker == WeaponType::Axe && defender == WeaponType::Lance)
        || (attacker == WeaponType::Lance && defender == WeaponType::Sword)
        || (attacker == WeaponType::Anima && defender == WeaponType::Light)
        || (attacker == WeaponType::Light && defender == WeaponType::Dark)
        || (attacker == WeaponType::Dark && defender == WeaponType::Anima)) {
        return TriangleResult::Advantage;
    }

    if ((attacker == WeaponType::Axe && defender == WeaponType::Sword)
        || (attacker == WeaponType::Lance && defender == WeaponType::Axe)
        || (attacker == WeaponType::Sword && defender == WeaponType::Lance)
        || (attacker == WeaponType::Light && defender == WeaponType::Anima)
        || (attacker == WeaponType::Dark && defender == WeaponType::Light)
        || (attacker == WeaponType::Anima && defender == WeaponType::Dark)) {
        return TriangleResult::Disadvantage;
    }

    return TriangleResult::Neutral;
}

TriangleBonus weapon_triangle_bonus(TriangleResult result) noexcept
{
    switch (result) {
    case TriangleResult::Advantage:
        return TriangleBonus{.might = 1, .hit = 15};
    case TriangleResult::Disadvantage:
        return TriangleBonus{.might = -1, .hit = -15};
    case TriangleResult::Neutral:
        return TriangleBonus{};
    }

    return TriangleBonus{};
}

int attack_power_with_triangle(
    const Unit& attacker,
    const Weapon& attack_weapon,
    const Weapon& defender_weapon
) noexcept
{
    const auto bonus = weapon_triangle_bonus(
        weapon_triangle_result(attack_weapon.type, defender_weapon.type)
    );
    return attack_power(attacker, attack_weapon) + bonus.might;
}

int defense_power(const Unit& defender, const Weapon& weapon, const Terrain& terrain) noexcept
{
    const auto base = weapon.damage_type == DamageType::Physical
        ? defender.stats.defense
        : defender.stats.resistance;
    return base + terrain.defense_bonus;
}

int hit_rate(const Unit& attacker, const Weapon& weapon) noexcept
{
    return weapon.hit + attacker.stats.skill * 2 + attacker.stats.luck / 2;
}

int hit_rate_with_triangle(
    const Unit& attacker,
    const Weapon& attack_weapon,
    const Weapon& defender_weapon
) noexcept
{
    const auto bonus = weapon_triangle_bonus(
        weapon_triangle_result(attack_weapon.type, defender_weapon.type)
    );
    return hit_rate(attacker, attack_weapon) + bonus.hit;
}

int avoid_rate(const Unit& defender, const Weapon& weapon, const Terrain& terrain) noexcept
{
    return attack_speed(defender.stats, weapon) * 2 + defender.stats.luck + terrain.avoid_bonus;
}

int crit_rate(const Unit& attacker, const Weapon& weapon) noexcept
{
    return weapon.crit + attacker.stats.skill / 2;
}

int crit_avoid_rate(const Unit& defender) noexcept
{
    return defender.stats.luck;
}

int displayed_hit_rate(
    const Unit& attacker,
    const Unit& defender,
    const Weapon& attack_weapon,
    const Weapon& defender_weapon,
    const Terrain& defender_terrain
) noexcept
{
    return std::clamp(
        hit_rate_with_triangle(attacker, attack_weapon, defender_weapon)
            - avoid_rate(defender, defender_weapon, defender_terrain),
        0,
        100
    );
}

int displayed_crit_rate(const Unit& attacker, const Unit& defender, const Weapon& attack_weapon) noexcept
{
    return std::max(crit_rate(attacker, attack_weapon) - crit_avoid_rate(defender), 0);
}

bool can_follow_up(
    const Unit& attacker,
    const Unit& defender,
    const Weapon& attack_weapon,
    const Weapon& defender_weapon
) noexcept
{
    return attack_speed(attacker.stats, attack_weapon) - attack_speed(defender.stats, defender_weapon) >= 4;
}

int raw_damage(
    const Unit& attacker,
    const Unit& defender,
    const Weapon& weapon,
    const Terrain& defender_terrain
) noexcept
{
    return std::max(attack_power(attacker, weapon) - defense_power(defender, weapon, defender_terrain), 0);
}

BattleStats battle_stats(
    const Unit& attacker,
    const Unit& defender,
    const Weapon& attack_weapon,
    const Weapon& defender_weapon,
    const Terrain& defender_terrain
) noexcept
{
    BattleStats stats;
    stats.attack = attack_power_with_triangle(attacker, attack_weapon, defender_weapon);
    stats.defense = defense_power(defender, attack_weapon, defender_terrain);
    stats.attack_speed = attack_speed(attacker.stats, attack_weapon);
    stats.hit = hit_rate_with_triangle(attacker, attack_weapon, defender_weapon);
    stats.avoid = avoid_rate(defender, defender_weapon, defender_terrain);
    stats.crit = crit_rate(attacker, attack_weapon);
    stats.crit_avoid = crit_avoid_rate(defender);
    stats.damage = std::max(stats.attack - stats.defense, 0);
    return stats;
}

CombatForecast combat_forecast(
    const Unit& attacker,
    const Unit& defender,
    const Weapon& attack_weapon,
    const Weapon& defender_weapon,
    const Terrain& attacker_terrain,
    const Terrain& defender_terrain
) noexcept
{
    CombatForecast forecast;
    forecast.attacker = battle_stats(
        attacker,
        defender,
        attack_weapon,
        defender_weapon,
        defender_terrain
    );
    forecast.defender = battle_stats(
        defender,
        attacker,
        defender_weapon,
        attack_weapon,
        attacker_terrain
    );
    forecast.displayed_hit = displayed_hit_rate(
        attacker,
        defender,
        attack_weapon,
        defender_weapon,
        defender_terrain
    );
    forecast.displayed_crit = displayed_crit_rate(attacker, defender, attack_weapon);
    forecast.attacker_follow_up = can_follow_up(attacker, defender, attack_weapon, defender_weapon);
    forecast.defender_follow_up = can_follow_up(defender, attacker, defender_weapon, attack_weapon);
    return forecast;
}

} // namespace fe::engine
