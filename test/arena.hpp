// test/arena.hpp: a flat test floor on the test station's
// grid, and quick ways to put beings and things on it.
// Include after colony.hpp.

#pragma once

namespace fixtures
{

inline const sqgame::Catalog *arena_catalog = nullptr;

inline std::uint32_t
num(std::string_view kind, std::string_view id)
{
    return arena_catalog->number(
        kind,
        std::string("universe.colony:") + std::string(id));
}

/// A floor of `side` by `side` cells on the station grid.
struct Arena
{
    sqgame::Map map;
    std::optional<sqgame::Game> game;
    std::uint32_t grid = 0;

    explicit Arena(
        std::uint64_t seed = 7,
        std::int32_t side = 64)
    {
        const auto &content = arena_catalog->content();
        sqgame::Grid &g
            = *map.make_grid(
                      *content.find(
                          "world",
                          "universe.colony:station"),
                      content)
                   .value();
        grid = g.number();
        game.emplace(*arena_catalog, map, seed);
        const auto floor = num("terrain", "floor.concrete");
        for (std::int32_t y = 0; y < side; ++y)
        {
            for (std::int32_t x = 0; x < side; ++x)
            {
                game->set_cell(
                    grid,
                    sqgame::TileAbs{x, y, 0},
                    floor);
            }
        }
    }

    sqgame::Handle
    agent(
        std::int32_t x,
        std::int32_t y,
        std::uint16_t faction,
        std::string_view species = "human")
    {
        return game->spawn(
            num("species", species),
            sqgame::on_grid(grid, sqgame::TileAbs{x, y, 0}),
            faction,
            true);
    }

    sqgame::Handle
    creature(
        std::int32_t x,
        std::int32_t y,
        std::uint16_t faction,
        std::string_view species)
    {
        return game->spawn(
            num("species", species),
            sqgame::on_grid(grid, sqgame::TileAbs{x, y, 0}),
            faction,
            false);
    }

    sqgame::Handle
    give(
        sqgame::Handle who,
        std::string_view item,
        sqgame::PlaceKind how = sqgame::PlaceKind::wielded,
        std::uint32_t count = 1)
    {
        return game->spawn_item(
            num("item", item),
            sqgame::held(how, game->store.id(who)),
            count);
    }

    void
    trait(
        sqgame::Handle who,
        sqgame::Trait t,
        std::int32_t v)
    {
        game->store.get<sqgame::Mind>(who)
            ->traits[static_cast<std::size_t>(t)]
            = static_cast<std::int16_t>(v);
    }
};

} // namespace fixtures
