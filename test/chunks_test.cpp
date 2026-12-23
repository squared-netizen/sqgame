// Stored chunks (stored-chunks.md, section 5) and the
// save's entries (save-format.md, sections 3 and 4).
#include "check.hpp"

import std;
import sq.data;
import sq.drive;
import sqgame;

#include "fixtures.hpp"

namespace
{

using namespace sqgame;
using namespace fixtures;

std::optional<Content> content;

Grid &
planet(Map &map)
{
    return *map.make_grid(
                   *content->find(
                       "world",
                       "universe.colony:first-landing"),
                   *content)
                .value();
}

std::vector<StoredChunk>
round_trip(std::span<const StoredChunk> in)
{
    PayloadWriter w;
    w.raw("chunks", 1, encode_chunks(in, w.palette()));
    const auto bytes = w.entry(EntryKind::chunks);
    auto p = read_entry(bytes);
    CHECK(p.has_value());
    auto out = decode_chunks(
        p->section("chunks")->bytes,
        p->palette);
    CHECK(out.has_value());
    return out.value_or(std::vector<StoredChunk>{});
}

void
levels()
{
    Map map;
    Grid &g = planet(map);
    const TileTypes types = TileTypes::of(*content);
    const auto floor
        = types.terrain("universe.colony:floor.concrete");
    const auto wall
        = types.terrain("universe.colony:wall.concrete");
    const auto soil = types.terrain("universe.colony:soil");
    const auto chair
        = types.furniture("universe.colony:chair");
    Chunk &c = g.make_chunk(ChunkAbs{10, 10, 0});
    // Level 0: three distinct cells.
    for (std::int32_t i = 0; i < 256; ++i)
    {
        const std::uint16_t t
            = i % 3 == 0 ? floor
                         : (i % 3 == 1 ? wall : soil);
        c.set(TileLocal{i & 15, i >> 4, 0}, types.cell(t));
    }
    // Level 1: uniform, not the default.
    for (std::int32_t i = 0; i < 256; ++i)
    {
        c.set(
            TileLocal{i & 15, i >> 4, 1},
            types.cell(floor));
    }
    c.level(1).compact();
    // Level 2: every cell different (light 0 to 255).
    for (std::int32_t i = 0; i < 256; ++i)
    {
        Cell cell = types.cell(floor, chair);
        cell.light = static_cast<std::uint8_t>(i);
        c.set(TileLocal{i & 15, i >> 4, 2}, cell);
    }
    c.fields.push_back(
        FieldAt{
            TileLocal{3, 4, 0},
            content->number(
                "field",
                "universe.colony:smoke"),
            2,
            17});
    c.triggers.push_back(
        TriggerAt{
            TileLocal{5, 6, 0},
            content->number(
                "trigger",
                "universe.colony:trap.spikes"),
            true});
    c.made = 1234;
    c.layout = "layout.test";
    const ChunkCodec codec(*content);
    const StoredChunk s = codec.store(g, c);
    // Empty levels (the default: air above, rock below)
    // are not stored: only 0, 1 and 2.
    CHECK_EQ(s.levels.size(), 3u);
    CHECK_EQ(int{s.levels[0].z}, 0);
    CHECK_EQ(s.levels[0].palette.size(), 3u);
    CHECK_EQ(index_bits(s.levels[0].palette.size()), 2);
    CHECK_EQ(s.levels[0].indexes.size(), 256u);
    // A uniform level stores no indexes.
    CHECK_EQ(s.levels[1].palette.size(), 1u);
    CHECK(s.levels[1].indexes.empty());
    // A level of 256 distinct cells stores them whole.
    CHECK_EQ(s.levels[2].palette.size(), 256u);
    CHECK(s.levels[2].indexes.empty());
    // Through the codec and back: the same chunk.
    const std::vector<StoredChunk> one{s};
    const auto back = round_trip(one);
    CHECK_EQ(back.size(), 1u);
    CHECK(back.front() == s);
    std::set<std::string> missing;
    auto restored = codec.restore(g, back.front(), missing);
    CHECK(missing.empty());
    CHECK(*restored == c);
    // Sizes: 3 cells take 2 bits each, 64 bytes; a
    // uniform level a few bytes.
    Palette p;
    std::vector<StoredChunk> only0{s};
    only0.front().levels.resize(1);
    const auto b0 = encode_chunks(only0, p);
    std::vector<StoredChunk> only1{s};
    only1.front().levels.erase(
        only1.front().levels.begin());
    only1.front().levels.resize(1);
    const auto b1 = encode_chunks(only1, p);
    CHECK(b0.size() - b1.size() == 2 * 12 + 64);
    std::println(
        "chunks_test: a mixed level of 3 cells costs {} "
        "bytes "
        "more than a uniform one",
        b0.size() - b1.size());
}

void
text_form()
{
    Map map;
    Grid &g = planet(map);
    const TileTypes types = TileTypes::of(*content);
    const auto wall
        = types.terrain("universe.colony:wall.concrete");
    for (std::int32_t x = 0; x < 40; x += 3)
    {
        g.set(TileAbs{x, x / 2, -1}, types.cell(wall));
    }
    const ChunkCodec codec(*content);
    std::vector<StoredChunk> all;
    for (const Chunk *c : g.chunks())
    {
        all.push_back(codec.store(g, *c));
    }
    PayloadWriter w;
    w.raw("chunks", 1, encode_chunks(all, w.palette()));
    w.tree(
        "note",
        3,
        JsonValue(
            JsonValue::Object{
                {"turn", JsonValue(std::int64_t{-5})},
                {"list",
                 JsonValue(
                     JsonValue::Array{
                         JsonValue(true),
                         JsonValue{},
                         JsonValue("x")})}}));
    const auto bytes = w.entry(EntryKind::chunks);
    auto text = entry_text(bytes);
    CHECK(text.has_value());
    auto again = entry_bytes(*text);
    CHECK(again.has_value());
    // The text form converts back to the same bytes.
    CHECK(again.has_value() && *again == bytes);
    // A cut or altered entry is refused.
    auto cut = bytes;
    cut.pop_back();
    CHECK(!read_entry(cut).has_value());
    auto bad = bytes;
    bad[0] = std::byte{'X'};
    CHECK(!read_entry(bad).has_value());
}

} // namespace

int
main()
{
    work_dir("chunks_test");
    auto u = Cartridge::open(
        pack_folder("test/data/universe.colony"));
    std::vector<const Cartridge *> set{&*u};
    content = sqgame::load(set).value();
    levels();
    text_form();
    return checks_done("chunks_test");
}
