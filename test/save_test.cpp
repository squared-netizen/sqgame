// Save and load (save-format.md, section 7), and Sprint
// 2's end: a universe and a campaign load, a map with
// z-levels is built and saved, and it reloads identical,
// with its RAM recorded.
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include "check.hpp"

import std;
import sq.cart;
import sq.data;
import sq.drive;
import sqgame;

#include "fixtures.hpp"

namespace
{

using namespace sqgame;
using namespace fixtures;

std::optional<Cartridge> universe;
std::optional<Cartridge> campaign;
std::optional<Content> content;
std::filesystem::path staging;

SaveOptions
options()
{
    SaveOptions o;
    o.staging = staging;
    return o;
}

/// The test's world: a star system with a station, and
/// on the planet a walled compound of four buildings with
/// three storeys and a two-level cellar, smoke, a hidden
/// trap, actors and timed events.
World
build_world()
{
    World w;
    w.content = &*content;
    const TileTypes types = TileTypes::of(*content);
    auto t = [&](std::string_view id)
    {
        return types.terrain(std::string(id));
    };
    const auto floor = t("universe.colony:floor.concrete");
    const auto wall = t("universe.colony:wall.concrete");
    const auto fort = t("campaign.first-landing:wall.fort");
    const auto soil = t("universe.colony:soil");
    const auto air = t("universe.colony:air");
    const auto ramp
        = t("universe.colony:ramp.concrete.north");
    const auto chair
        = types.furniture("universe.colony:chair");
    const auto table
        = types.furniture("universe.colony:table");
    Grid &system = *w.map
                        .make_grid(
                            *content->find(
                                "world",
                                "universe.colony:system"),
                            *content)
                        .value();
    Grid &planet
        = *w.map
               .make_grid(
                   *content->find(
                       "world",
                       "universe.colony:first-landing"),
                   *content)
               .value();
    Grid &station = *w.map
                         .make_grid(
                             *content->find(
                                 "world",
                                 "universe.colony:station"),
                             *content)
                         .value();
    planet.placement.parent = system.number();
    station.placement = Placement{
        system.number(),
        TileAbs{900, 870, 2},
        5};
    // The compound: 128 by 128 tiles (8 by 8 chunks) near
    // the wrap, so it crosses the east edge.
    const std::int32_t x0 = 16 * 4096 - 64;
    const std::int32_t y0 = 3000;
    for (std::int32_t y = 0; y < 128; ++y)
    {
        for (std::int32_t x = 0; x < 128; ++x)
        {
            const TileAbs at{x0 + x, y0 + y, 0};
            const bool outer
                = x == 0 || y == 0 || x == 127 || y == 127;
            planet.set(at, types.cell(outer ? fort : soil));
        }
    }
    for (int b = 0; b < 4; ++b)
    {
        const std::int32_t bx = x0 + 8 + (b % 2) * 60;
        const std::int32_t by = y0 + 8 + (b / 2) * 60;
        for (std::int8_t z = 0; z <= 2; ++z)
        {
            for (std::int32_t y = 0; y < 40; ++y)
            {
                for (std::int32_t x = 0; x < 40; ++x)
                {
                    const bool edge = x == 0 || y == 0
                                      || x == 39 || y == 39;
                    Cell c
                        = types.cell(edge ? wall : floor);
                    if (!edge
                        && (x * 7 + y * 3 + z) % 23 == 0)
                    {
                        c = types.cell(
                            floor,
                            (x + y) % 2 ? chair : table);
                    }
                    c.light
                        = static_cast<std::uint8_t>(z * 40);
                    planet.set(
                        TileAbs{bx + x, by + y, z},
                        c);
                }
            }
        }
        // A ramp down, and a cellar dug two levels deep.
        planet.set(
            TileAbs{bx + 5, by + 5, 0},
            types.cell(ramp));
        for (std::int8_t z = -2; z <= -1; ++z)
        {
            for (std::int32_t y = 2; y < 20; ++y)
            {
                for (std::int32_t x = 2; x < 20; ++x)
                {
                    planet.set(
                        TileAbs{bx + x, by + y, z},
                        types.cell(air));
                }
            }
        }
        Cell broken = types.cell(wall);
        broken.state
            = static_cast<std::uint8_t>(CellState::broken);
        planet.set(TileAbs{bx + 39, by + 20, 0}, broken);
    }
    Chunk &smoky = planet.make_chunk(
        chunk_of(TileAbs{x0 + 20, y0 + 20, 0}));
    smoky.fields.push_back(
        FieldAt{
            TileLocal{3, 3, 1},
            content->number(
                "field",
                "universe.colony:smoke"),
            3,
            12});
    smoky.triggers.push_back(
        TriggerAt{
            TileLocal{8, 9, 0},
            content->number(
                "trigger",
                "universe.colony:trap.spikes"),
            false});
    smoky.made = 40;
    smoky.layout = "layout.compound";
    planet.touch(smoky.where());
    // The station: a deck of hull.
    const auto hull = t("universe.colony:wall.hull");
    for (std::int32_t y = 0; y < 64; ++y)
    {
        for (std::int32_t x = 0; x < 64; ++x)
        {
            const bool edge
                = x == 0 || y == 0 || x == 63 || y == 63;
            station.set(
                TileAbs{x, y, 0},
                types.cell(edge ? hull : floor));
        }
    }
    w.player_grid = planet.number();
    w.player = TileAbs{x0 + 30, y0 + 30, 1};
    for (std::uint64_t id = 1; id <= 40; ++id)
    {
        w.turns.actors.add(
            id,
            static_cast<std::int32_t>(60 + (id * 7) % 90));
    }
    for (int i = 0; i < 25; ++i)
    {
        w.turns.timeline.schedule(
            100 + i * 3,
            Timed{
                static_cast<std::uint32_t>(i % 4),
                static_cast<std::uint64_t>(i),
                -i});
    }
    // A few turns, so actors have spent points.
    Background none(false);
    for (int i = 0; i < 5; ++i)
    {
        w.turns.advance(
            [](const Actor &a)
            { return a.points > 50 ? 70 : 0; },
            [](const Timed &) {},
            &none);
    }
    return w;
}

void
expect_same(World &a, World &b, std::string_view what)
{
    const auto d = difference(a, b);
    if (d)
    {
        std::println(
            std::cerr,
            "{}: differs at {}",
            what,
            *d);
    }
    CHECK(!d);
}

std::size_t
world_bytes(const World &w)
{
    std::size_t n = sizeof(World);
    for (const Grid *g : w.map.grids())
    {
        n += g->bytes();
    }
    return n;
}

/// The process's resident memory now, in KiB.
long
rss_kb()
{
    std::ifstream statm("/proc/self/statm");
    long pages = 0;
    long resident = 0;
    statm >> pages >> resident;
    return resident * sysconf(_SC_PAGESIZE) / 1024;
}

long
max_rss_kb()
{
    rusage u{};
    getrusage(RUSAGE_SELF, &u);
    return u.ru_maxrss;
}

/// Sprint 2's done-when.
void
saved_and_reloaded()
{
    const auto path = work / "slot1.sq";
    std::vector<const Cartridge *> made{
        &*universe,
        &*campaign};
    const long rss_before = rss_kb();
    World w = build_world();
    const std::size_t built = world_bytes(w);
    const long rss_built = rss_kb() - rss_before;
    std::size_t chunks = 0;
    for (const Grid *g : w.map.grids())
    {
        chunks += g->chunks().size();
    }
    auto save
        = Save::create(path, made, "save.slot1", options());
    CHECK(save.has_value());
    if (!save.has_value())
    {
        std::println(std::cerr, "{}", save.error());
        return;
    }
    // At a turn boundary: the bubble only takes copies;
    // the background thread writes and packs.
    Background io(true);
    const auto t0 = std::chrono::steady_clock::now();
    save->write(w, io);
    const auto handed
        = std::chrono::steady_clock::now() - t0;
    save->commit(io);
    io.finish();
    CHECK(!save->take_error());
    const auto stats = save->last_write();
    CHECK(save->close().has_value());
    const auto packed = std::filesystem::file_size(path);

    auto again = Save::open(path, options());
    CHECK(again.has_value());
    const auto t1 = std::chrono::steady_clock::now();
    auto loaded = again->load(*content);
    const auto read_took
        = std::chrono::steady_clock::now() - t1;
    CHECK(loaded.has_value());
    if (!loaded.has_value())
    {
        std::println(std::cerr, "{}", loaded.error());
        return;
    }
    expect_same(w, *loaded, "saved and reloaded");
    CHECK(again->close().has_value());
    std::println(
        "save_test: {} grids, {} chunks; world {} KiB in "
        "RAM "
        "(cells and chunks; the process grew {} KiB "
        "building "
        "it), process peak {} KiB",
        w.map.grids().size(),
        chunks,
        built / 1024,
        rss_built,
        max_rss_kb());
    std::println(
        "save_test: the bubble's part of a save took {} "
        "us; "
        "writing {} entries ({} KiB before compression) "
        "took "
        "{} us; the packed save is {} KiB; reading it back "
        "took {} us",
        std::chrono::duration_cast<
            std::chrono::microseconds>(handed)
            .count(),
        stats.entries,
        stats.bytes / 1024,
        stats.took.count(),
        packed / 1024,
        std::chrono::duration_cast<
            std::chrono::microseconds>(read_took)
            .count());
}

/// Disk and RAM for a square kilometre of varied ground
/// on one level (stored-chunks.md, section 3: the
/// estimate is about 1 MB a square kilometre per level
/// after compression).
void
square_kilometre()
{
    std::vector<const Cartridge *> made{
        &*universe,
        &*campaign};
    const TileTypes types = TileTypes::of(*content);
    const std::array<std::uint16_t, 4> ground{
        types.terrain("universe.colony:soil"),
        types.terrain("universe.colony:rock"),
        types.terrain("universe.colony:floor.concrete"),
        types.terrain("universe.colony:rubble.concrete")};
    const auto wall
        = types.terrain("universe.colony:wall.concrete");
    for (const bool town : {false, true})
    {
        World w;
        w.content = &*content;
        Grid &g
            = *w.map
                   .make_grid(
                       *content->find(
                           "world",
                           "universe.colony:first-landing"),
                       *content)
                   .value();
        w.player_grid = g.number();
        // 1,024 by 1,024 tiles: 64 by 64 chunks. Wild:
        // each tile one of four grounds at random (the
        // worst case for the palette and compression).
        // Town: soil with roads and walled houses.
        std::uint64_t seed = 12345;
        auto next = [&]
        {
            seed = seed * 6364136223846793005ull
                   + 1442695040888963407ull;
            return static_cast<std::uint32_t>(seed >> 33);
        };
        for (std::int32_t y = 0; y < 1024; ++y)
        {
            for (std::int32_t x = 0; x < 1024; ++x)
            {
                std::uint16_t t = ground[next() % 4];
                if (town)
                {
                    const bool road
                        = x % 64 < 4 || y % 64 < 4;
                    const std::int32_t hx = x % 64;
                    const std::int32_t hy = y % 64;
                    const bool house_edge
                        = (hx == 10 || hx == 50) && hy >= 10
                          && hy <= 50;
                    const bool house_wall
                        = (hy == 10 || hy == 50) && hx >= 10
                          && hx <= 50;
                    t = road ? ground[2]
                             : (house_edge || house_wall
                                    ? wall
                                    : ground[0]);
                }
                g.set(TileAbs{x, y, 0}, types.cell(t));
            }
        }
        const auto path
            = work / (town ? "km-town.sq" : "km-wild.sq");
        auto save = Save::create(
            path,
            made,
            "save.km",
            options());
        CHECK(save->write_now(w).has_value());
        CHECK(save->commit_now().has_value());
        const auto stats = save->last_write();
        CHECK(save->close().has_value());
        const auto size = std::filesystem::file_size(path);
        std::println(
            "save_test: a square kilometre ({}): {} "
            "chunks, "
            "{} KiB in RAM; {} KiB stored before "
            "compression, "
            "{} KiB packed; written in {} ms",
            town ? "town" : "wild",
            g.chunks().size(),
            world_bytes(w) / 1024,
            stats.bytes / 1024,
            size / 1024,
            stats.took.count() / 1000);
        CHECK(size < 1024 * 1024);
        auto again = Save::open(path, options());
        auto loaded = again->load(*content);
        CHECK(loaded.has_value());
        if (loaded.has_value())
        {
            expect_same(w, *loaded, "a square kilometre");
        }
        CHECK(again->close().has_value());
    }
}

/// Killed after a sync, before a commit: nothing lost.
void
killed_after_sync()
{
    const auto path = work / "slot2.sq";
    std::vector<const Cartridge *> made{
        &*universe,
        &*campaign};
    World w = build_world();
    {
        auto save = Save::create(
            path,
            made,
            "save.slot2",
            options());
        auto r = save->write_now(w);
        if (!r.has_value())
        {
            std::println(
                std::cerr,
                "write_now: {}",
                r.error());
        }
        CHECK(r.has_value());
        CHECK(save->commit_now().has_value());
        CHECK(save->close().has_value());
    }
    // The child changes a cell and the clock, syncs, and
    // dies without a commit or an unmount.
    const TileTypes types = TileTypes::of(*content);
    const auto wall
        = types.terrain("universe.colony:wall.concrete");
    auto change = [&](World &x)
    {
        x.map.grid(x.player_grid)
            ->set(TileAbs{5, 5, 3}, types.cell(wall));
        x.turns.clock.advance(7);
    };
    const pid_t child = fork();
    if (child == 0)
    {
        auto save = Save::open(path, options());
        if (!save.has_value())
        {
            _exit(3);
        }
        World mine = save->load(*content).value();
        change(mine);
        if (!save->write_now(mine).has_value())
        {
            _exit(4);
        }
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    // The next mount replays the journal.
    auto save = Save::open(path, options());
    CHECK(save.has_value());
    auto loaded = save->load(*content);
    CHECK(loaded.has_value());
    if (!loaded.has_value())
    {
        std::println(std::cerr, "{}", loaded.error());
        return;
    }
    change(w);
    expect_same(w, *loaded, "after a sync, killed");
    CHECK(save->close().has_value());
}

/// Killed during a commit: the old save or the new one.
void
killed_in_commit(std::string_view where)
{
    const auto path
        = work / std::format("slot-{}.sq", where);
    std::vector<const Cartridge *> made{
        &*universe,
        &*campaign};
    World before = build_world();
    {
        auto save = Save::create(
            path,
            made,
            "save.slot3",
            options());
        CHECK(save->write_now(before).has_value());
        CHECK(save->commit_now().has_value());
        CHECK(save->close().has_value());
    }
    World after = build_world();
    after.turns.clock.advance(100);
    after.player.x += 1;
    const pid_t child = fork();
    if (child == 0)
    {
        setenv(
            "SQDRIVE_CRASH",
            std::string(where).c_str(),
            1);
        auto save = Save::open(path, options());
        if (!save.has_value())
        {
            _exit(3);
        }
        World mine = build_world();
        mine.turns.clock.advance(100);
        mine.player.x += 1;
        (void)save->write_now(mine);
        (void)save->commit_now();
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 86);
    auto save = Save::open(path, options());
    CHECK(save.has_value());
    auto loaded = save->load(*content);
    CHECK(loaded.has_value());
    if (!loaded.has_value())
    {
        std::println(std::cerr, "{}", loaded.error());
        return;
    }
    const bool old_one = !difference(before, *loaded);
    const bool new_one = !difference(after, *loaded);
    CHECK(old_one || new_one);
    std::println(
        "save_test: killed {}: loads as the {} save",
        where,
        new_one ? "new" : "old");
    CHECK(save->close().has_value());
}

void
corrupt_and_incomplete()
{
    std::vector<const Cartridge *> made{
        &*universe,
        &*campaign};
    // An altered entry: sqcart's digest catches it.
    const auto path = work / "slot4.sq";
    {
        World w = build_world();
        auto save = Save::create(
            path,
            made,
            "save.slot4",
            options());
        CHECK(save->write_now(w).has_value());
        CHECK(save->commit_now().has_value());
        CHECK(save->close().has_value());
    }
    std::string entry;
    {
        auto archive
            = sq::cart::Archive::open(path).value();
        for (const auto &e : archive.entries().value())
        {
            if (e.path.find("/chunks/")
                != std::string::npos)
            {
                entry = e.path;
                std::fstream f(
                    path,
                    std::ios::in | std::ios::out
                        | std::ios::binary);
                f.seekg(
                    static_cast<std::streamoff>(
                        e.offset + e.stored_size / 2));
                char c = 0;
                f.read(&c, 1);
                c = static_cast<char>(c ^ 0x5a);
                f.seekp(
                    static_cast<std::streamoff>(
                        e.offset + e.stored_size / 2));
                f.write(&c, 1);
                break;
            }
        }
    }
    auto bad = Save::open(path, options());
    CHECK(bad.has_value());
    auto loaded = bad->load(*content);
    CHECK(!loaded.has_value());
    if (!loaded.has_value())
    {
        // The entry is named.
        CHECK(
            loaded.error().find(entry)
            != std::string::npos);
        std::println(
            "save_test: altered entry: {}",
            loaded.error());
    }
    CHECK(bad->close().has_value());

    // A header that names another turn than the state's:
    // a save that stopped half way.
    const auto half = work / "slot5.sq";
    {
        World w = build_world();
        auto save = Save::create(
            half,
            made,
            "save.slot5",
            options());
        CHECK(save->write_now(w).has_value());
        CHECK(save->close().has_value());
    }
    {
        sq::drive::MountOptions m;
        m.access = sq::drive::Access::read_write;
        m.commit = sq::drive::Policy::explicit_only;
        m.staging = staging;
        auto d = sq::drive::Drive::mount(half, m).value();
        auto f = d.open("tree/header.json").value();
        auto text
            = f.read(0, static_cast<std::size_t>(f.size()))
                  .value();
        std::string s(
            reinterpret_cast<const char *>(text.data()),
            text.size());
        auto at = s.find("\"turn\": ") + 8;
        auto end = at;
        while (end < s.size() && s[end] >= '0'
               && s[end] <= '9')
        {
            ++end;
        }
        s.replace(at, end - at, "99");
        auto g = d.open(
                      "tree/header.json",
                      sq::drive::mode::write
                          | sq::drive::mode::truncate)
                     .value();
        CHECK(g.write(0, std::as_bytes(std::span(s)))
                  .has_value());
        CHECK(d.unmount().has_value());
    }
    auto h = Save::open(half, options());
    auto l = h->load(*content);
    CHECK(!l.has_value());
    if (!l.has_value())
    {
        CHECK(
            l.error().find("incomplete")
            != std::string::npos);
    }
    CHECK(h->close().has_value());

    // Records the loaded cartridges lack: refused, with
    // the list.
    std::vector<const Cartridge *> just_universe{
        &*universe};
    const Content alone
        = sqgame::load(just_universe).value();
    auto m = Save::open(
        path.parent_path() / "slot2.sq",
        options());
    auto r = m->load(alone);
    CHECK(!r.has_value());
    if (!r.has_value())
    {
        CHECK(
            r.error().find(
                "campaign.first-landing:wall.fort")
            != std::string::npos);
    }
    CHECK(m->close().has_value());
}

/// A component's older version migrates; a newer one, or
/// one unknown, is refused with a reason.
void
versions()
{
    std::vector<const Cartridge *> made{
        &*universe,
        &*campaign};
    static std::int64_t counter = 0;
    auto counter_v1 = Component{
        "test.counter",
        "test",
        1,
        [](Archive &a, World &) { a.io("count", counter); },
        nullptr,
        false};
    auto counter_v2 = Component{
        "test.counter",
        "test",
        2,
        [](Archive &a, World &) { a.io("total", counter); },
        [](std::uint16_t from,
           JsonValue &tree) -> std::optional<std::string>
        {
            if (from != 1)
            {
                return "no such version";
            }
            // Version 2 renamed count to total.
            const JsonValue *c = tree.find("count");
            tree.object_if()->insert_or_assign(
                "total",
                c == nullptr ? JsonValue(std::int64_t{0})
                             : *c);
            return std::nullopt;
        },
        false};
    const auto path = work / "slot6.sq";
    {
        SaveOptions o = options();
        o.components.add(counter_v1);
        World w = build_world();
        counter = 41;
        auto save
            = Save::create(path, made, "save.slot6", o);
        CHECK(save->write_now(w).has_value());
        CHECK(save->close().has_value());
    }
    {
        SaveOptions o = options();
        o.components.add(counter_v2);
        counter = 0;
        auto save = Save::open(path, o);
        auto w = save->load(*content);
        CHECK(w.has_value());
        CHECK_EQ(counter, 41);
        CHECK(save->close().has_value());
    }
    {
        // Written by version 2, read by an engine that
        // knows only version 1.
        SaveOptions two = options();
        two.components.add(counter_v2);
        {
            auto save = Save::open(path, two);
            World w = save->load(*content).value();
            CHECK(save->write_now(w).has_value());
            CHECK(save->close().has_value());
        }
        SaveOptions one = options();
        one.components.add(counter_v1);
        auto save = Save::open(path, one);
        auto w = save->load(*content);
        CHECK(!w.has_value());
        if (!w.has_value())
        {
            CHECK(
                w.error().find("reads up to 1")
                != std::string::npos);
        }
        CHECK(save->close().has_value());
        // An engine that doesn't know the part at all.
        auto plain = Save::open(path, options());
        auto p = plain->load(*content);
        CHECK(!p.has_value());
        if (!p.has_value())
        {
            CHECK(
                p.error().find("does not know")
                != std::string::npos);
        }
        CHECK(plain->close().has_value());
    }
}

/// Every entry of a save converts to its text form and
/// back to the same bytes.
void
text_forms()
{
    const auto path = work / "slot1.sq";
    auto archive = sq::cart::Archive::open(path).value();
    std::size_t converted = 0;
    for (const auto &e : archive.entries().value())
    {
        if (!e.path.ends_with(".bin"))
        {
            continue;
        }
        const auto bytes = archive.read(e).value();
        auto text = entry_text(bytes);
        CHECK(text.has_value());
        auto back = entry_bytes(*text);
        CHECK(back.has_value() && *back == bytes);
        ++converted;
    }
    CHECK(converted >= 3);
}

} // namespace

int
main()
{
    std::println(
        "save_test: at start {} KiB resident",
        rss_kb());
    work_dir("save_test");
    staging = work / "staging";
    universe = Cartridge::open(
                   pack_folder("test/data/universe.colony"))
                   .value();
    campaign = Cartridge::open(
                   pack_folder(
                       "test/data/campaign.first-landing"))
                   .value();
    std::vector<const Cartridge *> set{
        &*universe,
        &*campaign};
    auto loaded = sqgame::load(set);
    if (!loaded.has_value())
    {
        for (const auto &p : loaded.error())
        {
            std::println(std::cerr, "{}", p.text());
        }
        return 1;
    }
    content = std::move(*loaded);
    std::println(
        "save_test: with the universe and campaign loaded "
        "({} records) {} KiB resident",
        content->size(),
        rss_kb());
    saved_and_reloaded();
    square_kilometre();
    killed_after_sync();
    killed_in_commit("before_commit");
    killed_in_commit("after_commit");
    corrupt_and_incomplete();
    versions();
    text_forms();
    return checks_done("save_test");
}
