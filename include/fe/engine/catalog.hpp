#pragma once

#include "fe/engine/combat.hpp"

#include <vector>

namespace fe::engine {

template <typename T>
[[nodiscard]] const T* find_by_id(const std::vector<T>& values, int id) noexcept
{
    for (const auto& value : values) {
        if (value.id == id) {
            return &value;
        }
    }

    return nullptr;
}

struct GameCatalog {
    std::vector<ClassDefinition> classes;
    std::vector<CharacterDefinition> characters;
    std::vector<ItemDefinition> items;
    std::vector<TerrainDefinition> terrain;
    std::vector<MapDefinition> maps;
    std::vector<ChapterDefinition> chapters;

    [[nodiscard]] const ClassDefinition* find_class(int id) const noexcept;
    [[nodiscard]] const CharacterDefinition* find_character(int id) const noexcept;
    [[nodiscard]] const ItemDefinition* find_item(int id) const noexcept;
    [[nodiscard]] const TerrainDefinition* find_terrain(int id) const noexcept;
    [[nodiscard]] const MapDefinition* find_map(int id) const noexcept;
    [[nodiscard]] const ChapterDefinition* find_chapter(int id) const noexcept;
};

} // namespace fe::engine
