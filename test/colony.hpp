// test/colony.hpp: the test universe and campaign,
// loaded, with Sprint 3's catalog. Include after
// fixtures.hpp.
//
//   const Colony &c = colony("combat_test");
//   c.content, c.catalog

#pragma once

namespace fixtures
{

struct Colony
{
    std::optional<sqgame::Cartridge> universe;
    std::optional<sqgame::Cartridge> campaign;
    std::optional<sqgame::Content> content;
    std::optional<sqgame::Catalog> catalog;
};

/// Pack and load test/data's universe and campaign, and
/// read the catalog; exits with every problem on failure.
inline Colony &
colony(std::string_view test)
{
    static Colony c;
    if (c.catalog)
    {
        return c;
    }
    work_dir(test);
    c.universe = sqgame::Cartridge::open(
                     pack_folder("test/data/universe.colony"))
                     .value();
    c.campaign = sqgame::Cartridge::open(
                     pack_folder(
                         "test/data/campaign.first-landing"))
                     .value();
    std::vector<const sqgame::Cartridge *> set{
        &*c.universe,
        &*c.campaign};
    auto loaded = sqgame::load(set);
    if (!loaded.has_value())
    {
        for (const auto &p : loaded.error())
        {
            std::println(std::cerr, "{}", p.text());
        }
        std::exit(2);
    }
    c.content = std::move(*loaded);
    auto cat = sqgame::Catalog::of(*c.content);
    if (!cat.has_value())
    {
        for (const auto &p : cat.error())
        {
            std::println(std::cerr, "{}", p);
        }
        std::exit(2);
    }
    c.catalog = std::move(*cat);
    return c;
}

} // namespace fixtures
