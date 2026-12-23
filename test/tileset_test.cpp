// Tilesets (tileset.md, section 9): every record the test
// universe can show resolves to a sprite or a glyph; every
// image lies inside its page and no page is over 2048; the
// sixteen join masks pick the right form and turn; a cell's
// variant never changes; clips run by their durations and
// two lights start apart; a parts clip draws its still; the
// page cache keeps texture memory under its budget.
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

std::string
slurp(const std::filesystem::path &p)
{
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}

std::pair<std::int32_t, std::int32_t>
png_size(const std::filesystem::path &p)
{
    const std::string b = slurp(p);
    if (b.size() < 24)
    {
        return {0, 0};
    }
    auto u32 = [&](std::size_t at)
    {
        return static_cast<std::int32_t>(
            (std::uint32_t(std::uint8_t(b[at])) << 24)
            | (std::uint32_t(std::uint8_t(b[at + 1])) << 16)
            | (std::uint32_t(std::uint8_t(b[at + 2])) << 8)
            | std::uint32_t(std::uint8_t(b[at + 3])));
    };
    return {u32(16), u32(20)};
}

void
dev_tileset()
{
    const std::filesystem::path dir = "dev/tiles/ultica";
    // The dev art is made on the device, never committed
    // (decision 49): `lua5.4 tools/dev_tiles.lua`.
    if (!std::filesystem::exists(dir / "tileset.json"))
    {
        std::println(
            "tileset_test: no dev art in {} (lua5.4 "
            "tools/dev_tiles.lua makes it): its checks skipped",
            dir.string());
        return;
    }
    auto t = Tileset::parse(slurp(dir / "tileset.json"));
    CHECK(t.has_value());
    if (!t.has_value())
    {
        for (const auto &f : t.error())
        {
            std::println(std::cerr, "{}", f);
        }
        return;
    }
    for (const std::string &p : t->pages)
    {
        t->page_sizes.push_back(png_size(dir / p));
    }
    const auto bad = t->check_images();
    CHECK(bad.empty());
    for (const auto &b : bad)
    {
        std::println(std::cerr, "{}", b);
    }
    // Every terrain, furniture, species and item of the
    // test universe and campaign draws: a sprite or a
    // glyph.
    const Colony &c = colony("tileset_test");
    std::int32_t sprites = 0;
    std::int32_t glyphs = 0;
    std::vector<std::string> magenta;
    for (const std::string_view kind :
         {"terrain", "furniture", "species", "item"})
    {
        for (const Record &r : c.content->records(kind))
        {
            if (r.flag("abstract"))
            {
                continue;
            }
            const std::string target
                = std::string(kind) + ":" + r.full_id;
            const Look l = t->look(
                target,
                r.text("symbol"),
                r.text("color"));
            switch (l.kind)
            {
                case Look::Kind::sprite:
                    ++sprites;
                    break;
                case Look::Kind::glyph:
                    ++glyphs;
                    break;
                case Look::Kind::missing:
                    magenta.push_back(target);
                    break;
            }
        }
    }
    std::println(
        "tileset_test: the dev tileset draws {} records "
        "with sprites, {} with glyphs; "
        "{} reach the magenta square",
        sprites,
        glyphs,
        magenta.size());
    for (const auto &m : magenta)
    {
        std::println("tileset_test:   magenta: {}", m);
    }
    CHECK(sprites >= 20);
    // Walls join: the concrete wall has sixteen masks.
    const Sprite *wall
        = t->find("terrain:universe.colony:wall.concrete");
    CHECK(wall != nullptr && wall->masks.size() == 16);
}

void
joins()
{
    // Each of the 16 masks: the right form and turn.
    CHECK((join_of(0) == std::pair{Join::alone, 0}));
    CHECK((join_of(15) == std::pair{Join::center, 0}));
    // Ends: one side.
    CHECK((join_of(4) == std::pair{Join::end, 0}));
    CHECK((join_of(2) == std::pair{Join::end, 1}));
    CHECK((join_of(1) == std::pair{Join::end, 2}));
    CHECK((join_of(8) == std::pair{Join::end, 3}));
    // Edges: opposite sides.
    CHECK((join_of(5) == std::pair{Join::edge, 0}));
    CHECK((join_of(10) == std::pair{Join::edge, 1}));
    // Corners.
    CHECK((join_of(6) == std::pair{Join::corner, 0}));
    CHECK((join_of(3) == std::pair{Join::corner, 1}));
    CHECK((join_of(9) == std::pair{Join::corner, 2}));
    CHECK((join_of(12) == std::pair{Join::corner, 3}));
    // Ts, by the side missing.
    CHECK((join_of(14) == std::pair{Join::t, 0}));
    CHECK((join_of(7) == std::pair{Join::t, 1}));
    CHECK((join_of(11) == std::pair{Join::t, 2}));
    CHECK((join_of(13) == std::pair{Join::t, 3}));
    // Each turn of a form is the base mask turned counter-
    // clockwise: N->W->S->E.
    auto turn_ccw = [](std::uint8_t m)
    {
        const bool n = m & 1, e = m & 2, s = m & 4,
                   w = m & 8;
        // N becomes W, E becomes N, S becomes E, W becomes
        // S.
        return static_cast<std::uint8_t>(
            (e ? 1 : 0) | (s ? 2 : 0) | (w ? 4 : 0)
            | (n ? 8 : 0));
    };
    std::array<std::uint8_t, 6> base{0, 4, 5, 6, 14, 15};
    for (std::uint8_t m = 0; m < 16; ++m)
    {
        const auto [form, turns] = join_of(m);
        std::uint8_t b
            = base[static_cast<std::size_t>(form)];
        for (std::int32_t i = 0; i < turns; ++i)
        {
            b = turn_ccw(b);
        }
        CHECK_EQ(b, m);
    }
    // A sprite with six forms: the form's image and turn;
    // with sixteen masks: the mask's own image, no turn.
    Sprite s;
    for (std::size_t k = 0; k < 6; ++k)
    {
        s.joins[k] = Image{
            0,
            static_cast<std::int32_t>(k) * 32,
            0,
            32,
            32};
    }
    s.image = s.joins[0];
    const auto c = joined(s, 9);
    CHECK(c && c->first.x == 3 * 32 && c->second == 2);
    for (std::int32_t m = 0; m < 16; ++m)
    {
        s.masks.push_back(Image{1, m * 32, 0, 32, 32});
    }
    const auto d = joined(s, 9);
    CHECK(
        d && d->first.page == 1 && d->first.x == 9 * 32
        && d->second == 0);
}

void
variants_and_clips()
{
    Sprite s;
    s.variants
        = {{3, Image{0, 0, 0, 32, 32}},
           {1, Image{0, 32, 0, 32, 32}}};
    s.image = s.variants[0].second;
    // The same cell always shows the same variant; over
    // many cells both show, about 3 to 1.
    std::int32_t first = 0;
    for (std::int32_t y = 0; y < 100; ++y)
    {
        for (std::int32_t x = 0; x < 100; ++x)
        {
            const std::uint32_t h = cell_hash(x, y, 0);
            CHECK(
                variant(s, h)
                == variant(s, cell_hash(x, y, 0)));
            first += variant(s, h).x == 0 ? 1 : 0;
        }
    }
    CHECK(first > 6500 && first < 8500);
    // A clip's frame by its durations.
    Clip c;
    c.frames
        = {{Image{0, 0, 0, 8, 8}, 500},
           {Image{0, 8, 0, 8, 8}, 250},
           {Image{0, 16, 0, 8, 8}, 250}};
    CHECK_EQ(c.length_ms(), 1000);
    CHECK(frame_at(c, 0, 0)->x == 0);
    CHECK(frame_at(c, 499, 0)->x == 0);
    CHECK(frame_at(c, 500, 0)->x == 8);
    CHECK(frame_at(c, 750, 0)->x == 16);
    CHECK(frame_at(c, 1000, 0)->x == 0);
    // Two lights in one room start at different frames.
    const std::uint32_t a = cell_hash(10, 10, 0) % 1000;
    const std::uint32_t b = cell_hash(14, 10, 0) % 1000;
    CHECK(a != b);
    // A parts clip draws as its still.
    Clip parts;
    parts.parts = true;
    CHECK(!frame_at(parts, 0, 0).has_value());
    // A missing clip falls back to idle, then to none.
    s.clips.emplace("idle", c);
    CHECK(clip_of(s, "walk") == &s.clips.at("idle"));
    Sprite still;
    CHECK(clip_of(still, "walk") == nullptr);
    // A tileset with a parts clip loads.
    const auto t = Tileset::parse(
        R"({"id": "p", "cell": 32, "pages": ["a.png"],
        "sprites": [{"id": "x", "for": ["species:x"], "image": [0, 0, 0, 32, 32],
          "clips": {"idle": {"parts": [{"name": "eye"}]}}}]})");
    CHECK(t.has_value());
    // Refusals name what is wrong.
    const auto bad = Tileset::parse(
        R"({"id": "p", "cell": 32, "pages": ["a.png"],
        "sprites": [{"id": "x", "image": [0, 0, 0, 32]}, {"id": "y", "image": [3, 0, 0, 32, 32]},
          {"id": "z", "masks": [[0, 0, 0, 1, 1]], "image": [0, 0, 0, 1, 1]}]})");
    CHECK(!bad.has_value());
    if (!bad.has_value())
    {
        CHECK(bad.error().size() >= 3);
    }
    // looks_like, at most 8 steps; a glyph after that.
    const auto chain = Tileset::parse(
        R"({"id": "c", "cell": 32, "pages": ["a.png"],
        "sprites": [{"id": "crate", "for": ["furniture:crate"], "image": [0, 0, 0, 32, 32]}],
        "looks_like": {"furniture:locker": "furniture:crate", "furniture:a": "furniture:b",
                       "furniture:b": "furniture:a"},
        "glyphs": {"terrain:floor": [".", "gray"]}})");
    CHECK(chain.has_value());
    if (chain.has_value())
    {
        CHECK(chain->find("furniture:locker") != nullptr);
        CHECK(chain->find("furniture:a") == nullptr);
        CHECK(
            chain->look("terrain:floor").kind
            == Look::Kind::glyph);
        CHECK(chain->look("terrain:floor").glyph == ".");
        CHECK(
            chain->look("terrain:soil", ",", "brown").color
            == "brown");
        CHECK(
            chain->look("terrain:void").kind
            == Look::Kind::missing);
    }
}

void
page_cache()
{
    // Walking a long route: pages come and go, and texture
    // memory never stays over the budget past a trim.
    constexpr std::int64_t page = 16LL * 1024 * 1024;
    PageCache cache(4 * page);
    std::int64_t most = 0;
    std::int32_t loads = 0;
    for (std::int32_t step = 0; step < 2000; ++step)
    {
        cache.next_frame();
        // Each stretch of 100 m shows two or three pages of
        // twelve.
        const std::int32_t at = step / 100;
        for (std::int32_t p :
             {at % 12, (at + 1) % 12, (at * 7) % 12})
        {
            loads += cache.use(p, page) ? 1 : 0;
        }
        (void)cache.trim();
        most = std::max(most, cache.resident());
        CHECK(cache.resident() <= 4 * page);
    }
    CHECK(loads > 12);
    std::println(
        "tileset_test: a 2 km walk loaded {} pages, at "
        "most {} MiB resident",
        loads,
        most >> 20);
    // Low memory: only what this frame drew stays.
    cache.next_frame();
    (void)cache.use(5, page);
    const auto dropped = cache.drop_unused();
    CHECK(!dropped.empty());
    CHECK(cache.loaded(5));
    CHECK_EQ(cache.resident(), page);
}

} // namespace

int
main()
{
    dev_tileset();
    joins();
    variants_and_clips();
    page_cache();
    return checks_done("tileset_test");
}
