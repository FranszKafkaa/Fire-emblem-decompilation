#include "fe/engine/catalog.hpp"
#include "fe/engine/combat.hpp"
#include "fe/engine/metadata.hpp"
#include "fe/engine/numeric_table.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

int failures = 0;

void expect_eq(std::string_view name, int actual, int expected)
{
    if (actual == expected) {
        return;
    }

    std::cerr << "FAIL " << name << ": expected " << expected << ", got " << actual << '\n';
    ++failures;
}

void test_weapon_burden_and_attack_speed()
{
    const fe::engine::StatBlock stats{
        .speed = 9,
        .constitution = 7,
    };
    const fe::engine::Weapon iron_axe{
        .weight = 10,
    };
    const fe::engine::Weapon slim_sword{
        .weight = 2,
    };

    expect_eq("weapon burden applies excess weight", fe::engine::weapon_burden(stats, iron_axe), 3);
    expect_eq("attack speed subtracts burden", fe::engine::attack_speed(stats, iron_axe), 6);
    expect_eq("light weapon has no burden", fe::engine::weapon_burden(stats, slim_sword), 0);
    expect_eq("attack speed stays at base speed for light weapon", fe::engine::attack_speed(stats, slim_sword), 9);
}

void test_catalog_unit_instantiation()
{
    const fe::engine::ClassDefinition fighter{
        .id = 2,
        .name = "Fighter",
        .base_stats = {
            .hp = 18,
            .strength = 4,
            .skill = 1,
            .speed = 2,
            .defense = 2,
            .constitution = 10,
            .move = 5,
        },
        .max_stats = {
            .hp = 60,
            .strength = 20,
            .skill = 20,
            .speed = 20,
            .luck = 30,
            .defense = 20,
            .resistance = 20,
            .constitution = 20,
            .move = 15,
        },
    };
    const fe::engine::CharacterDefinition character{
        .id = 7,
        .name = "Example",
        .class_id = 2,
        .base_level = 3,
        .base_stats = {
            .hp = 4,
            .strength = 2,
            .skill = 3,
            .speed = 4,
            .luck = 1,
            .defense = 1,
            .resistance = 0,
        },
        .growths = {
            .hp = 80,
            .strength = 45,
        },
    };

    const auto unit = fe::engine::instantiate_unit(character, fighter);
    expect_eq("unit keeps character id", unit.character_id, 7);
    expect_eq("unit takes runtime class id", unit.class_id, 2);
    expect_eq("unit starts at character base level", unit.level, 3);
    expect_eq("unit hp combines character and class bases", unit.stats.hp, 22);
    expect_eq("unit strength combines bases", unit.stats.strength, 6);
    expect_eq("unit current hp starts full", unit.current_hp, 22);
}

void test_stat_caps_are_applied()
{
    const fe::engine::StatBlock stats{
        .hp = 99,
        .strength = 30,
        .skill = 12,
        .speed = 14,
        .luck = 40,
    };
    const fe::engine::StatBlock caps{
        .hp = 60,
        .strength = 20,
        .skill = 20,
        .speed = 20,
        .luck = 30,
    };

    const auto clamped = fe::engine::clamp_stats(stats, caps);
    expect_eq("hp cap", clamped.hp, 60);
    expect_eq("strength cap", clamped.strength, 20);
    expect_eq("uncapped skill remains", clamped.skill, 12);
    expect_eq("luck cap", clamped.luck, 30);
}

void test_item_definition_weapon_access()
{
    const fe::engine::ItemDefinition iron_sword{
        .id = 1,
        .name = "Iron Sword",
        .kind = fe::engine::ItemKind::Weapon,
        .weapon = fe::engine::Weapon{
            .name = "Iron Sword",
            .type = fe::engine::WeaponType::Sword,
            .might = 5,
            .hit = 90,
            .weight = 5,
        },
        .uses = 46,
        .price = 460,
    };
    const fe::engine::ItemDefinition vulnerary{
        .id = 2,
        .name = "Vulnerary",
        .kind = fe::engine::ItemKind::Consumable,
        .uses = 3,
    };

    expect_eq("weapon item is usable as weapon", fe::engine::can_use_as_weapon(iron_sword) ? 1 : 0, 1);
    expect_eq("consumable is not weapon", fe::engine::can_use_as_weapon(vulnerary) ? 1 : 0, 0);
    expect_eq("default uses", fe::engine::default_item_uses(iron_sword), 46);
}

void test_map_tile_access()
{
    const fe::engine::MapDefinition map{
        .id = 1,
        .name = "Test Map",
        .size = {
            .width = 3,
            .height = 2,
        },
        .tiles = {
            fe::engine::MapTile{.terrain_id = 1},
            fe::engine::MapTile{.terrain_id = 2},
            fe::engine::MapTile{.terrain_id = 3},
            fe::engine::MapTile{.terrain_id = 4},
            fe::engine::MapTile{.terrain_id = 5},
            fe::engine::MapTile{.terrain_id = 6},
        },
    };

    expect_eq("position inside map", fe::engine::contains_position(map.size, fe::engine::MapPosition{2, 1}) ? 1 : 0, 1);
    expect_eq("negative x outside map", fe::engine::contains_position(map.size, fe::engine::MapPosition{-1, 0}) ? 1 : 0, 0);
    expect_eq("x at width outside map", fe::engine::contains_position(map.size, fe::engine::MapPosition{3, 0}) ? 1 : 0, 0);
    expect_eq("tile index row major", static_cast<int>(*fe::engine::tile_index(map.size, fe::engine::MapPosition{2, 1})), 5);

    const auto* tile = fe::engine::tile_at(map, fe::engine::MapPosition{1, 1});
    expect_eq("tile lookup", tile == nullptr ? -1 : tile->terrain_id, 5);
    expect_eq("out of bounds tile lookup", fe::engine::tile_at(map, fe::engine::MapPosition{0, 2}) == nullptr ? 1 : 0, 1);
}

void test_chapter_definition_links_to_map_and_units()
{
    const fe::engine::ChapterDefinition chapter{
        .id = 11,
        .name = "Opening",
        .map_id = 3,
        .player_character_ids = {7, 8, 9},
    };

    expect_eq("chapter map id", chapter.map_id, 3);
    expect_eq("chapter player unit count", static_cast<int>(chapter.player_character_ids.size()), 3);
    expect_eq("chapter first player id", chapter.player_character_ids.front(), 7);
}

void test_catalog_lookup()
{
    fe::engine::GameCatalog catalog;
    catalog.classes.push_back(fe::engine::ClassDefinition{.id = 2, .name = "Fighter"});
    catalog.characters.push_back(fe::engine::CharacterDefinition{.id = 7, .name = "Example"});
    catalog.items.push_back(fe::engine::ItemDefinition{.id = 1, .name = "Iron Sword"});
    catalog.terrain.push_back(fe::engine::TerrainDefinition{.id = 4, .terrain = {.name = "Forest"}});
    catalog.maps.push_back(fe::engine::MapDefinition{.id = 3, .name = "Map"});
    catalog.chapters.push_back(fe::engine::ChapterDefinition{.id = 11, .name = "Chapter"});

    expect_eq("find class", catalog.find_class(2) == nullptr ? 0 : 1, 1);
    expect_eq("missing class", catalog.find_class(99) == nullptr ? 1 : 0, 1);
    expect_eq("find character", catalog.find_character(7) == nullptr ? 0 : 1, 1);
    expect_eq("find item", catalog.find_item(1) == nullptr ? 0 : 1, 1);
    expect_eq("find terrain", catalog.find_terrain(4) == nullptr ? 0 : 1, 1);
    expect_eq("find map", catalog.find_map(3) == nullptr ? 0 : 1, 1);
    expect_eq("find chapter", catalog.find_chapter(11) == nullptr ? 0 : 1, 1);
}

void test_project_metadata_loader()
{
    const auto metadata = fe::engine::load_project_metadata("data/derived/known_metadata.json");

    expect_eq("metadata known table count", static_cast<int>(metadata.known_tables.size()), 2);
    expect_eq("metadata candidate range count", static_cast<int>(metadata.candidate_ranges.size()), 8);
    expect_eq("metadata target id", metadata.target_id == "AE7E01 Rev.0" ? 1 : 0, 1);

    const auto* sine = metadata.find_known_table("engine_trig_sine_quarter_u12");
    expect_eq("find sine metadata", sine == nullptr ? 0 : 1, 1);
    if (sine != nullptr) {
        expect_eq("sine count", static_cast<int>(sine->count), 64);
        expect_eq("sine file", sine->file == "engine_trig_sine_quarter_u12.json" ? 1 : 0, 1);
    }

    const auto* asset_range = metadata.find_candidate_range("linear_lz77_asset_list_ba2084");
    expect_eq("find asset metadata", asset_range == nullptr ? 0 : 1, 1);
    if (asset_range != nullptr) {
        expect_eq("asset pointer count present", asset_range->pointer_count.has_value() ? 1 : 0, 1);
        expect_eq("asset pointer count", static_cast<int>(*asset_range->pointer_count), 102);
        expect_eq(
            "asset classification",
            asset_range->classification == "linear_lz77_graphics_like" ? 1 : 0,
            1
        );
    }
}

void test_promoted_trig_tables_load_as_engine_fixtures()
{
    const auto tables = fe::engine::load_quarter_trig_tables("data/derived");

    expect_eq("trig pair shape", fe::engine::is_quarter_u12_trig_pair(tables) ? 1 : 0, 1);
    expect_eq("trig target id", tables.sine.target_id == "AE7E01 Rev.0" ? 1 : 0, 1);
    expect_eq("trig target hash", tables.cosine.fnv1a64 == "0xF1194373E24C9BF0" ? 1 : 0, 1);
    expect_eq("sine table count", static_cast<int>(tables.sine.count()), 64);
    expect_eq("cosine table count", static_cast<int>(tables.cosine.count()), 64);
    expect_eq("sine first", tables.sine.values.at(0), 0);
    expect_eq("sine middle", tables.sine.values.at(32), 2896);
    expect_eq("sine last", tables.sine.values.at(63), 4094);
    expect_eq("cosine first", tables.cosine.values.at(0), 4096);
    expect_eq("cosine middle", tables.cosine.values.at(32), 2896);
    expect_eq("cosine last", tables.cosine.values.at(63), 100);
}

void test_basic_physical_battle_stats()
{
    const fe::engine::Unit attacker{
        .name = "attacker",
        .level = 5,
        .stats = {
            .strength = 8,
            .skill = 7,
            .speed = 10,
            .luck = 4,
            .constitution = 8,
        },
        .current_hp = 24,
    };
    const fe::engine::Unit defender{
        .name = "defender",
        .level = 4,
        .stats = {
            .speed = 6,
            .luck = 3,
            .defense = 5,
            .resistance = 2,
            .constitution = 7,
        },
        .current_hp = 22,
    };
    const fe::engine::Weapon iron_sword{
        .name = "Iron Sword",
        .type = fe::engine::WeaponType::Sword,
        .might = 5,
        .hit = 90,
        .weight = 5,
        .crit = 0,
    };
    const fe::engine::Weapon iron_lance{
        .name = "Iron Lance",
        .type = fe::engine::WeaponType::Lance,
        .weight = 8,
    };
    const fe::engine::Terrain forest{
        .name = "Forest",
        .defense_bonus = 1,
        .avoid_bonus = 20,
    };

    const auto stats = fe::engine::battle_stats(attacker, defender, iron_sword, iron_lance, forest);
    expect_eq("physical attack includes triangle disadvantage", stats.attack, 12);
    expect_eq("physical defense includes terrain", stats.defense, 6);
    expect_eq("physical damage", stats.damage, 6);
    expect_eq("hit rate includes triangle disadvantage", stats.hit, 91);
    expect_eq("defender avoid uses defender weapon burden and terrain", stats.avoid, 33);
    expect_eq("crit rate", stats.crit, 3);
    expect_eq("crit avoid", stats.crit_avoid, 3);
}

void test_weapon_triangle_bonuses()
{
    const fe::engine::Unit attacker{
        .stats = {
            .strength = 7,
            .skill = 6,
        },
    };
    const fe::engine::Weapon lance{
        .type = fe::engine::WeaponType::Lance,
        .might = 7,
        .hit = 80,
    };
    const fe::engine::Weapon sword{
        .type = fe::engine::WeaponType::Sword,
        .might = 5,
        .hit = 90,
    };
    const fe::engine::Weapon bow{
        .type = fe::engine::WeaponType::Bow,
        .might = 4,
        .hit = 85,
    };

    expect_eq(
        "lance beats sword",
        fe::engine::weapon_triangle_result(lance.type, sword.type) == fe::engine::TriangleResult::Advantage ? 1 : 0,
        1
    );
    expect_eq("triangle might bonus", fe::engine::attack_power_with_triangle(attacker, lance, sword), 15);
    expect_eq("triangle hit bonus", fe::engine::hit_rate_with_triangle(attacker, lance, sword), 107);
    expect_eq(
        "sword loses to lance",
        fe::engine::weapon_triangle_result(sword.type, lance.type) == fe::engine::TriangleResult::Disadvantage ? 1 : 0,
        1
    );
    expect_eq("triangle might penalty", fe::engine::attack_power_with_triangle(attacker, sword, lance), 11);
    expect_eq("triangle hit penalty", fe::engine::hit_rate_with_triangle(attacker, sword, lance), 87);
    expect_eq(
        "bow remains neutral",
        fe::engine::weapon_triangle_result(bow.type, lance.type) == fe::engine::TriangleResult::Neutral ? 1 : 0,
        1
    );
}

void test_magic_triangle_bonuses()
{
    const fe::engine::Unit mage{
        .stats = {
            .strength = 9,
            .skill = 8,
        },
    };
    const fe::engine::Weapon anima{
        .type = fe::engine::WeaponType::Anima,
        .might = 6,
        .hit = 90,
        .damage_type = fe::engine::DamageType::Magical,
    };
    const fe::engine::Weapon light{
        .type = fe::engine::WeaponType::Light,
        .might = 4,
        .hit = 95,
        .damage_type = fe::engine::DamageType::Magical,
    };
    const fe::engine::Weapon dark{
        .type = fe::engine::WeaponType::Dark,
        .might = 8,
        .hit = 70,
        .damage_type = fe::engine::DamageType::Magical,
    };

    expect_eq(
        "anima beats light",
        fe::engine::weapon_triangle_result(anima.type, light.type) == fe::engine::TriangleResult::Advantage ? 1 : 0,
        1
    );
    expect_eq(
        "light beats dark",
        fe::engine::weapon_triangle_result(light.type, dark.type) == fe::engine::TriangleResult::Advantage ? 1 : 0,
        1
    );
    expect_eq(
        "dark beats anima",
        fe::engine::weapon_triangle_result(dark.type, anima.type) == fe::engine::TriangleResult::Advantage ? 1 : 0,
        1
    );
    expect_eq("magic triangle attack", fe::engine::attack_power_with_triangle(mage, dark, anima), 18);
    expect_eq("magic triangle hit", fe::engine::hit_rate_with_triangle(mage, dark, anima), 101);
}

void test_combat_forecast_displayed_rates_and_follow_up()
{
    const fe::engine::Unit attacker{
        .stats = {
            .strength = 8,
            .skill = 10,
            .speed = 12,
            .luck = 6,
            .constitution = 8,
        },
    };
    const fe::engine::Unit defender{
        .stats = {
            .strength = 6,
            .skill = 5,
            .speed = 6,
            .luck = 4,
            .defense = 4,
            .constitution = 6,
        },
    };
    const fe::engine::Weapon iron_sword{
        .type = fe::engine::WeaponType::Sword,
        .might = 5,
        .hit = 90,
        .weight = 5,
        .crit = 5,
    };
    const fe::engine::Weapon iron_axe{
        .type = fe::engine::WeaponType::Axe,
        .might = 8,
        .hit = 65,
        .weight = 10,
    };
    const fe::engine::Terrain plain{};
    const fe::engine::Terrain forest{
        .defense_bonus = 1,
        .avoid_bonus = 20,
    };

    const auto forecast = fe::engine::combat_forecast(
        attacker,
        defender,
        iron_sword,
        iron_axe,
        plain,
        forest
    );

    expect_eq("displayed hit subtracts avoid and includes triangle advantage", forecast.displayed_hit, 100);
    expect_eq("displayed crit subtracts defender luck", forecast.displayed_crit, 6);
    expect_eq("attacker follow-up at four or more attack speed", forecast.attacker_follow_up ? 1 : 0, 1);
    expect_eq("defender no follow-up when slower", forecast.defender_follow_up ? 1 : 0, 0);
}

void test_displayed_rates_are_clamped()
{
    const fe::engine::Unit attacker{
        .stats = {
            .skill = 1,
        },
    };
    const fe::engine::Unit defender{
        .stats = {
            .speed = 30,
            .luck = 30,
            .constitution = 20,
        },
    };
    const fe::engine::Weapon inaccurate{
        .hit = 10,
    };
    const fe::engine::Weapon light_weapon{};
    const fe::engine::Terrain gate{
        .avoid_bonus = 30,
    };

    expect_eq(
        "displayed hit floors at zero",
        fe::engine::displayed_hit_rate(attacker, defender, inaccurate, light_weapon, gate),
        0
    );
    expect_eq(
        "displayed crit floors at zero",
        fe::engine::displayed_crit_rate(attacker, defender, inaccurate),
        0
    );
}

void test_magical_damage_uses_resistance()
{
    const fe::engine::Unit attacker{
        .stats = {
            .strength = 9,
            .skill = 4,
            .speed = 8,
            .luck = 1,
            .constitution = 4,
        },
    };
    const fe::engine::Unit defender{
        .stats = {
            .defense = 12,
            .resistance = 3,
        },
    };
    const fe::engine::Weapon tome{
        .might = 6,
        .weight = 3,
        .damage_type = fe::engine::DamageType::Magical,
    };
    const fe::engine::Terrain plain{};

    expect_eq("magical defense uses resistance", fe::engine::defense_power(defender, tome, plain), 3);
    expect_eq("magical damage", fe::engine::raw_damage(attacker, defender, tome, plain), 12);
}

void test_damage_floor()
{
    const fe::engine::Unit attacker{
        .stats = {
            .strength = 2,
        },
    };
    const fe::engine::Unit defender{
        .stats = {
            .defense = 20,
        },
    };
    const fe::engine::Weapon weak_weapon{
        .might = 1,
    };
    const fe::engine::Terrain fort{
        .defense_bonus = 2,
    };

    expect_eq("damage does not go below zero", fe::engine::raw_damage(attacker, defender, weak_weapon, fort), 0);
}

} // namespace

int main()
{
    test_weapon_burden_and_attack_speed();
    test_catalog_unit_instantiation();
    test_stat_caps_are_applied();
    test_item_definition_weapon_access();
    test_map_tile_access();
    test_chapter_definition_links_to_map_and_units();
    test_catalog_lookup();
    test_project_metadata_loader();
    test_promoted_trig_tables_load_as_engine_fixtures();
    test_basic_physical_battle_stats();
    test_weapon_triangle_bonuses();
    test_magic_triangle_bonuses();
    test_combat_forecast_displayed_rates_and_follow_up();
    test_displayed_rates_are_clamped();
    test_magical_damage_uses_resistance();
    test_damage_floor();

    if (failures != 0) {
        std::cerr << failures << " engine combat test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "engine combat tests passed\n";
    return EXIT_SUCCESS;
}
