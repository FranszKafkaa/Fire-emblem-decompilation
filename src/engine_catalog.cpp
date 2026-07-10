#include "fe/engine/catalog.hpp"

namespace fe::engine {

const ClassDefinition* GameCatalog::find_class(int id) const noexcept
{
    return find_by_id(classes, id);
}

const CharacterDefinition* GameCatalog::find_character(int id) const noexcept
{
    return find_by_id(characters, id);
}

const ItemDefinition* GameCatalog::find_item(int id) const noexcept
{
    return find_by_id(items, id);
}

const TerrainDefinition* GameCatalog::find_terrain(int id) const noexcept
{
    return find_by_id(terrain, id);
}

const MapDefinition* GameCatalog::find_map(int id) const noexcept
{
    return find_by_id(maps, id);
}

const ChapterDefinition* GameCatalog::find_chapter(int id) const noexcept
{
    return find_by_id(chapters, id);
}

} // namespace fe::engine
