// The entity store (entity-model.md, section 11): world
// ids, the single-place rule, stale handles, footprints,
// summaries, raising a creature, death, and the store's
// save form.
#include "check.hpp"

import std;
import sq.drive;
import sqgame;

#include "fixtures.hpp"
// After fixtures.hpp, which it uses.
#include "colony.hpp"

namespace
{

using namespace sqgame;
using namespace fixtures;

const Catalog *cat = nullptr;

std::uint32_t
num(std::string_view kind, std::string_view id)
{
    return cat->number(
        kind,
        std::string("universe.colony:") + std::string(id));
}

/// A flat test grid: a vessel of floor, 32 by 32.
struct Arena
{
    Map map;
    std::optional<Game> game;
    std::uint32_t grid = 0;

    Arena()
    {
        Grid &g = *map.make_grid(
                          *cat->content().find(
                              "world",
                              "universe.colony:station"),
                          cat->content())
                       .value();
        grid = g.number();
        game.emplace(*cat, map, 7);
        const auto floor = num("terrain", "floor.concrete");
        for (std::int32_t y = 0; y < 32; ++y)
        {
            for (std::int32_t x = 0; x < 32; ++x)
            {
                game->set_cell(
                    grid,
                    TileAbs{x, y, 0},
                    floor);
            }
        }
    }
};

void
ids_and_places()
{
    Arena a;
    Game &g = *a.game;
    const Handle man = g.spawn(
        num("species", "human"),
        on_grid(a.grid, TileAbs{5, 5, 0}),
        1,
        true);
    const WorldId id = g.store.id(man);
    CHECK(id != 0);
    CHECK(g.store.find(id) == man);
    const Handle bag = g.spawn_item(
        num("item", "bag.small"),
        on_grid(a.grid, TileAbs{6, 5, 0}));
    const Handle pouch = g.spawn_item(
        num("item", "pouch"),
        held(PlaceKind::carried, g.store.id(bag)));
    const Handle knife = g.spawn_item(
        num("item", "knife.combat"),
        on_grid(a.grid, TileAbs{5, 6, 0}));

    // Single place: pick up, put away, wield, drop.
    CHECK(
        g.store.move(bag, held(PlaceKind::carried, id))
        == MoveError::none);
    CHECK(g.store.at(a.grid, TileAbs{6, 5, 0}).empty());
    CHECK_EQ(g.store.held_by(man).size(), std::size_t{1});
    CHECK(
        g.store.move(knife, held(PlaceKind::wielded, id))
        == MoveError::none);
    CHECK(g.wielded(man) == knife);
    CHECK(g.store.outermost(pouch) == man);
    // No cycles: a bag can't go into itself or into a
    // pouch inside it.
    CHECK(
        g.store.move(
            bag,
            held(PlaceKind::carried, g.store.id(bag)))
        == MoveError::cycle);
    CHECK(
        g.store.move(
            bag,
            held(PlaceKind::carried, g.store.id(pouch)))
        == MoveError::cycle);
    CHECK(
        g.store.move(
            knife,
            on_grid(a.grid, TileAbs{5, 5, 0}))
        == MoveError::none);
    // Every entity is in exactly one place: count each
    // one's appearances in the cell index and in holders.
    for (const Handle h : g.store.all())
    {
        int seen = 0;
        for (const Handle o : g.store.all())
        {
            for (const Held &x : g.store.held_by(o))
            {
                seen += x.what == h ? 1 : 0;
            }
        }
        const Location &p = g.store.place(h);
        if (p.kind == PlaceKind::grid)
        {
            const auto here = g.store.at(p.grid, p.cell);
            seen += std::ranges::count(here, h) > 0 ? 1 : 0;
        }
        CHECK_EQ(seen, 1);
    }

    // A stale handle is refused once its slot is reused.
    const Handle doomed = g.spawn_item(
        num("item", "brick"),
        on_grid(a.grid, TileAbs{9, 9, 0}));
    g.store.destroy(doomed);
    CHECK(!g.store.alive(doomed));
    const Handle reused = g.spawn_item(
        num("item", "brick"),
        on_grid(a.grid, TileAbs{9, 9, 0}));
    CHECK_EQ(reused.slot, doomed.slot);
    CHECK(!g.store.alive(doomed));
    CHECK(g.store.get<Item>(doomed) == nullptr);
    bool threw = false;
    try
    {
        static_cast<void>(g.store.identity(doomed));
    }
    catch (const std::logic_error &)
    {
        threw = true;
    }
    CHECK(threw);
    // A destroyed holder takes what it holds.
    const std::size_t before = g.store.count();
    g.store.destroy(bag);
    CHECK_EQ(g.store.count(), before - 2);
}

void
raise_and_death()
{
    Arena a;
    Game &g = *a.game;
    const Handle dog = g.spawn(
        num("species", "hound"),
        on_grid(a.grid, TileAbs{3, 3, 0}),
        2);
    const WorldId id = g.store.id(dog);
    CHECK(g.store.get<SimpleMind>(dog) != nullptr);
    g.raise(dog);
    CHECK(g.store.identity(dog).kind == EntityKind::agent);
    CHECK(g.store.get<SimpleMind>(dog) == nullptr);
    CHECK(g.store.get<Mind>(dog) != nullptr);
    CHECK_EQ(g.store.id(dog), id);
    CHECK(g.store.get<Body>(dog) != nullptr);
    // A creature killed by a cut becomes an object whose
    // body shows the cut through its layers.
    const Handle man = g.spawn(
        num("species", "human"),
        on_grid(a.grid, TileAbs{6, 3, 0}),
        1);
    Hit cut{DamageType::cut, 200, 0, true, false};
    const Harm harm
        = hit_being(g, man, 0, cut, HitTier::hit, 0);
    CHECK(harm.killed);
    CHECK(g.store.identity(man).kind == EntityKind::object);
    CHECK(g.store.get<ActorState>(man) == nullptr);
    CHECK(g.store.get<Body>(man)->is(
        0,
        TissueState::flesh_cut));
    CHECK(g.store.get<Body>(man)->is(
        0,
        TissueState::skin_cut));
    CHECK(!g.store.get<Footprint>(man)->blocks);
}

void
footprints()
{
    Arena a;
    Game &g = *a.game;
    const Handle big = g.spawn(
        num("species", "grazer"),
        on_grid(a.grid, TileAbs{10, 10, 0}),
        3);
    CHECK_EQ(g.store.cells_of(big).size(), std::size_t{4});
    for (const TileAbs c :
         {TileAbs{10, 10, 0},
          TileAbs{11, 10, 0},
          TileAbs{10, 11, 0},
          TileAbs{11, 11, 0}})
    {
        CHECK_EQ(
            g.store.at(a.grid, c).size(),
            std::size_t{1});
    }
    CHECK(g.store.at(a.grid, TileAbs{12, 10, 0}).empty());
    Location to = g.store.place(big);
    to.cell = TileAbs{20, 20, 0};
    g.store.move(big, to);
    CHECK(g.store.at(a.grid, TileAbs{10, 10, 0}).empty());
    CHECK_EQ(
        g.store.at(a.grid, TileAbs{21, 21, 0}).size(),
        std::size_t{1});
}

void
summaries_and_bytes()
{
    Arena a;
    Game &g = *a.game;
    const Handle man = g.spawn(
        num("species", "human"),
        on_grid(a.grid, TileAbs{5, 5, 0}),
        1,
        true);
    // Fifteen carried stacks, each of its own kind.
    for (std::uint32_t k = 1; k <= 15; ++k)
    {
        g.spawn_item(
            k,
            held(PlaceKind::carried, g.store.id(man)));
    }
    hit_being(
        g,
        man,
        2,
        Hit{DamageType::bash, 60, 0, false, false},
        HitTier::hit,
        0);
    const Summary s = g.store.summary(man);
    const auto bytes = s.bytes();
    std::println(
        "entities_test: a summary with {} carried stacks "
        "is {} bytes",
        s.carried.size(),
        bytes.size());
    CHECK_EQ(s.carried.size(), std::size_t{15});
    CHECK(bytes.size() < 256);
    CHECK(!s.injuries.empty());
    const auto back = Summary::from(bytes);
    CHECK(back.has_value());
    CHECK(back && *back == s);

    // The store round-trips by world id.
    const auto saved = g.store.write();
    auto read = Store::read(saved);
    CHECK(read.has_value());
    if (!read)
    {
        std::println(std::cerr, "{}", read.error());
        return;
    }
    CHECK(read->write() == saved);
    const Handle again = read->find(g.store.id(man));
    CHECK(static_cast<bool>(again));
    CHECK_EQ(
        read->held_by(again).size(),
        g.store.held_by(man).size());
    CHECK(
        read->get<Pools>(again)->pdc
        == g.store.get<Pools>(man)->pdc);
    CHECK_EQ(read->next_id(), g.store.next_id());

    // RAM per note 7's budget.
    const EntityBytes eb = g.store.bytes_of(man);
    std::println(
        "entities_test: an agent in the bubble: {} bytes "
        "of components, {} on the heap",
        eb.components,
        eb.heap);
    CHECK(eb.components + eb.heap < 16 * 1024);
    const Handle dog = g.spawn(
        num("species", "hound"),
        on_grid(a.grid, TileAbs{9, 9, 0}),
        2);
    const EntityBytes db = g.store.bytes_of(dog);
    std::println(
        "entities_test: a creature: {} bytes",
        db.components + db.heap);
    CHECK(db.components + db.heap < 2 * 1024);
    const Handle brick = g.spawn_item(
        num("item", "brick"),
        on_grid(a.grid, TileAbs{9, 8, 0}));
    const EntityBytes bb = g.store.bytes_of(brick);
    std::println(
        "entities_test: an object: {} bytes",
        bb.components + bb.heap);
    CHECK(bb.components + bb.heap < 200);
}

} // namespace

int
main()
{
    cat = &*colony("entities_test").catalog;
    ids_and_places();
    raise_and_death();
    footprints();
    summaries_and_bytes();
    return checks_done("entities_test");
}
