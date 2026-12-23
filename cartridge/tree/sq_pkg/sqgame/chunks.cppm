// sqgame.chunks: stored chunks (docs/specs/
// stored-chunks.md).
//
// A chunk is stored once it is made and kept; its tiles on
// disk are its current tiles. It is stored as one section
// per level holding anything other than the grid's
// default cell; an empty level costs nothing. Each
// section has a palette of the distinct cells it uses,
// terrain and furniture by full string id, then 256
// indexes of 1, 2, 4 or 8 bits, the smallest that fits;
// a uniform level stores no indexes. Fields and triggers
// follow as lists. sqcart compresses the entry when it
// packs the save.

export module sqgame.chunks;

import std;
import sq.data;
import sqgame.coords;
import sqgame.map;
import sqgame.payload;
import sqgame.records;

export namespace sqgame
{

/// A save region: 32 by 32 chunks, 512 by 512 tiles, all
/// levels (save-format.md, section 2).
inline constexpr int save_region_shift = 5;

[[nodiscard]] constexpr std::
    pair<std::int32_t, std::int32_t>
    save_region_of(ChunkAbs c) noexcept
{
    return {
        c.x >> save_region_shift,
        c.y >> save_region_shift};
}

/// A cell as stored: its records by full id.
struct StoredCell
{
    std::string terrain;
    /// empty: none
    std::string furniture;
    std::uint16_t flags = 0;
    std::uint8_t state = 0;
    std::uint8_t light = 0;

    friend bool
    operator==(const StoredCell &, const StoredCell &)
        = default;
};

/// One level of a stored chunk.
struct StoredLevel
{
    std::int8_t z = 0;
    /// The distinct cells; with no indexes and 256
    /// cells, the cells themselves in order.
    std::vector<StoredCell> palette;
    /// 256 places in the palette, or empty: uniform, or
    /// full cells.
    std::vector<std::uint8_t> indexes;

    friend bool
    operator==(const StoredLevel &, const StoredLevel &)
        = default;
};

struct StoredField
{
    std::uint8_t x = 0;
    std::uint8_t y = 0;
    std::int8_t z = 0;
    std::string kind;
    std::uint8_t intensity = 0;
    std::uint32_t age = 0;

    friend bool
    operator==(const StoredField &, const StoredField &)
        = default;
};

struct StoredTrigger
{
    std::uint8_t x = 0;
    std::uint8_t y = 0;
    std::int8_t z = 0;
    std::string kind;
    bool fired = false;

    friend bool
    operator==(const StoredTrigger &, const StoredTrigger &)
        = default;
};

/// A chunk as stored: grid number, place, when it was
/// made and from what layout, its levels, fields and
/// triggers.
struct StoredChunk
{
    std::uint32_t grid = 0;
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int64_t made = 0;
    std::string layout;
    std::vector<StoredLevel> levels;
    std::vector<StoredField> fields;
    std::vector<StoredTrigger> triggers;

    friend bool
    operator==(const StoredChunk &, const StoredChunk &)
        = default;
};

/// The bits each index takes for a palette of `n`: 0
/// for one entry, else 1, 2, 4 or 8.
[[nodiscard]] constexpr int
index_bits(std::size_t n) noexcept
{
    return n <= 1    ? 0
           : n <= 2  ? 1
           : n <= 4  ? 2
           : n <= 16 ? 4
                     : 8;
}

/// Above this many distinct cells, a level is stored as
/// its 256 cells: a palette of 225 cells and 256 one-byte
/// indexes would cost more.
inline constexpr std::size_t full_cells_above = 224;

/// Chunks to and from their stored form, by the records
/// of one load.
class ChunkCodec
{
public:
    explicit ChunkCodec(const Content &content);

    /// `chunk` of `grid` in its stored form.
    [[nodiscard]] StoredChunk
    store(const Grid &grid, const Chunk &chunk) const;

    /// A stored chunk made a chunk of `grid` again;
    /// every id it names that the records lack is added
    /// to `missing`.
    [[nodiscard]] std::unique_ptr<Chunk>
    restore(
        const Grid &grid,
        const StoredChunk &stored,
        std::set<std::string> &missing) const;

private:
    const Content *content_;
};

/// Stored chunks as a raw section's bytes, their strings
/// in `palette`.
[[nodiscard]] std::vector<std::byte>
encode_chunks(
    std::span<const StoredChunk> chunks,
    Palette &palette);

[[nodiscard]] std::
    expected<std::vector<StoredChunk>, std::string>
    decode_chunks(
        std::span<const std::byte> bytes,
        const Palette &palette);

/// The text form of stored chunks, and back.
[[nodiscard]] JsonValue
chunks_to_text(std::span<const StoredChunk> chunks);

[[nodiscard]] std::
    expected<std::vector<StoredChunk>, std::string>
    chunks_from_text(const JsonValue &text);

} // namespace sqgame

namespace sqgame
{

ChunkCodec::ChunkCodec(const Content &content)
    : content_(&content)
{
}

StoredChunk
ChunkCodec::store(const Grid &grid, const Chunk &chunk)
    const
{
    StoredChunk out;
    out.grid = grid.number();
    out.x = chunk.where().x;
    out.y = chunk.where().y;
    out.made = chunk.made;
    out.layout = chunk.layout;
    auto id_of = [&](std::string_view kind, std::uint32_t n)
    {
        const Record *r = content_->find(kind, n);
        return r == nullptr ? std::string{} : r->full_id;
    };
    auto as_stored = [&](Cell c)
    {
        return StoredCell{
            id_of("terrain", c.terrain),
            c.furniture == 0
                ? std::string{}
                : id_of("furniture", c.furniture),
            c.flags,
            c.state,
            c.light};
    };
    for (int z = chunk.z_min(); z <= chunk.z_max(); ++z)
    {
        const auto zz = static_cast<std::int8_t>(z);
        const Level &level = chunk.level(zz);
        if (level.is_uniform()
            && level.uniform() == grid.default_cell(zz))
        {
            continue;
        }
        StoredLevel s;
        s.z = zz;
        if (level.is_uniform())
        {
            s.palette.push_back(as_stored(level.uniform()));
            out.levels.push_back(std::move(s));
            continue;
        }
        std::vector<Cell> distinct;
        std::array<std::uint8_t, 256> places{};
        bool full = false;
        for (std::int32_t i = 0; i < 256 && !full; ++i)
        {
            const Cell c = level.at(i & 15, i >> 4);
            auto it = std::ranges::find(distinct, c);
            if (it == distinct.end())
            {
                if (distinct.size() == full_cells_above)
                {
                    full = true;
                    break;
                }
                distinct.push_back(c);
                it = distinct.end() - 1;
            }
            places[static_cast<std::size_t>(i)]
                = static_cast<std::uint8_t>(
                    it - distinct.begin());
        }
        if (full)
        {
            for (std::int32_t i = 0; i < 256; ++i)
            {
                s.palette.push_back(
                    as_stored(level.at(i & 15, i >> 4)));
            }
        }
        else
        {
            for (const Cell &c : distinct)
            {
                s.palette.push_back(as_stored(c));
            }
            if (distinct.size() > 1)
            {
                s.indexes.assign(
                    places.begin(),
                    places.end());
            }
        }
        out.levels.push_back(std::move(s));
    }
    for (const FieldAt &f : chunk.fields)
    {
        out.fields.push_back(
            StoredField{
                static_cast<std::uint8_t>(f.tile.x),
                static_cast<std::uint8_t>(f.tile.y),
                f.tile.z,
                id_of("field", f.kind),
                f.intensity,
                f.age});
    }
    for (const TriggerAt &t : chunk.triggers)
    {
        out.triggers.push_back(
            StoredTrigger{
                static_cast<std::uint8_t>(t.tile.x),
                static_cast<std::uint8_t>(t.tile.y),
                t.tile.z,
                id_of("trigger", t.kind),
                t.fired});
    }
    return out;
}

std::unique_ptr<Chunk>
ChunkCodec::restore(
    const Grid &grid,
    const StoredChunk &stored,
    std::set<std::string> &missing) const
{
    auto chunk = std::make_unique<Chunk>(
        ChunkAbs{stored.x, stored.y, 0},
        grid.z_min(),
        grid.z_max(),
        grid.default_cell(0),
        grid.default_cell(-1));
    chunk->made = stored.made;
    chunk->layout = stored.layout;
    auto number
        = [&](std::string_view kind, const std::string &id)
    {
        const std::uint32_t n = content_->number(kind, id);
        if (n == 0)
        {
            missing.insert(std::string(kind) + " " + id);
        }
        return n;
    };
    auto as_cell = [&](const StoredCell &s)
    {
        Cell c;
        c.terrain = static_cast<std::uint16_t>(
            number("terrain", s.terrain));
        c.furniture
            = s.furniture.empty()
                  ? std::uint16_t{0}
                  : static_cast<std::uint16_t>(
                        number("furniture", s.furniture));
        c.flags = s.flags;
        c.state = s.state;
        c.light = s.light;
        return c;
    };
    for (const StoredLevel &l : stored.levels)
    {
        if (l.z < grid.z_min() || l.z > grid.z_max())
        {
            missing.insert(
                std::format(
                    "level {} (the grid has {} to {})",
                    l.z,
                    grid.z_min(),
                    grid.z_max()));
            continue;
        }
        Level &level = chunk->level(l.z);
        std::vector<Cell> cells;
        for (const StoredCell &s : l.palette)
        {
            cells.push_back(as_cell(s));
        }
        if (cells.size() == 1)
        {
            level = Level(cells.front());
        }
        else if (l.indexes.empty())
        {
            level = Level(
                cells.empty() ? Cell{} : cells.front());
            for (std::int32_t i = 0;
                 i < 256
                 && static_cast<std::size_t>(i)
                        < cells.size();
                 ++i)
            {
                level.set(
                    i & 15,
                    i >> 4,
                    cells[static_cast<std::size_t>(i)]);
            }
        }
        else
        {
            level = Level(cells.front());
            for (std::int32_t i = 0; i < 256; ++i)
            {
                const std::size_t p
                    = l.indexes[static_cast<std::size_t>(
                        i)];
                level.set(
                    i & 15,
                    i >> 4,
                    p < cells.size() ? cells[p] : Cell{});
            }
        }
    }
    for (const StoredField &f : stored.fields)
    {
        chunk->fields.push_back(
            FieldAt{
                TileLocal{f.x, f.y, f.z},
                number("field", f.kind),
                f.intensity,
                f.age});
    }
    for (const StoredTrigger &t : stored.triggers)
    {
        chunk->triggers.push_back(
            TriggerAt{
                TileLocal{t.x, t.y, t.z},
                number("trigger", t.kind),
                t.fired});
    }
    return chunk;
}

namespace
{

constexpr std::uint32_t none = 0xffff'ffffu;

void
put_cell(const StoredCell &c, Palette &p, ByteWriter &w)
{
    w.u32(p.intern(c.terrain));
    w.u32(
        c.furniture.empty() ? none : p.intern(c.furniture));
    w.u16(c.flags);
    w.u8(c.state);
    w.u8(c.light);
}

std::optional<StoredCell>
get_cell(ByteReader &r, const Palette &p)
{
    StoredCell c;
    const std::string *t = p.at(r.u32());
    const std::uint32_t f = r.u32();
    c.flags = r.u16();
    c.state = r.u8();
    c.light = r.u8();
    if (t == nullptr || (f != none && p.at(f) == nullptr))
    {
        return std::nullopt;
    }
    c.terrain = *t;
    if (f != none)
    {
        c.furniture = *p.at(f);
    }
    return c;
}

} // namespace

std::vector<std::byte>
encode_chunks(
    std::span<const StoredChunk> chunks,
    Palette &palette)
{
    ByteWriter w;
    w.u32(static_cast<std::uint32_t>(chunks.size()));
    for (const StoredChunk &c : chunks)
    {
        const std::size_t length_at = w.size();
        w.u32(0);
        const std::size_t start = w.size();
        w.u32(c.grid);
        w.i32(c.x);
        w.i32(c.y);
        w.i64(c.made);
        w.u32(
            c.layout.empty() ? none
                             : palette.intern(c.layout));
        w.u16(static_cast<std::uint16_t>(c.levels.size()));
        for (const StoredLevel &l : c.levels)
        {
            w.i8(l.z);
            // 0: 256 full cells follow, no indexes.
            const bool full
                = l.indexes.empty() && l.palette.size() > 1;
            w.u16(
                full ? std::uint16_t{0}
                     : static_cast<std::uint16_t>(
                           l.palette.size()));
            for (const StoredCell &cell : l.palette)
            {
                put_cell(cell, palette, w);
            }
            const int bits = index_bits(l.palette.size());
            if (!full && bits > 0)
            {
                const int per_byte = 8 / bits;
                for (std::size_t i = 0; i < 256;
                     i
                     += static_cast<std::size_t>(per_byte))
                {
                    unsigned byte = 0;
                    for (int j = 0; j < per_byte; ++j)
                    {
                        byte
                            |= unsigned{l.indexes
                                            [i
                                             + static_cast<
                                                 std::
                                                     size_t>(
                                                 j)]}
                               << (j * bits);
                    }
                    w.u8(static_cast<std::uint8_t>(byte));
                }
            }
        }
        w.u32(static_cast<std::uint32_t>(c.fields.size()));
        for (const StoredField &f : c.fields)
        {
            w.u8(f.x);
            w.u8(f.y);
            w.i8(f.z);
            w.u32(palette.intern(f.kind));
            w.u8(f.intensity);
            w.u32(f.age);
        }
        w.u32(
            static_cast<std::uint32_t>(c.triggers.size()));
        for (const StoredTrigger &t : c.triggers)
        {
            w.u8(t.x);
            w.u8(t.y);
            w.i8(t.z);
            w.u32(palette.intern(t.kind));
            w.u8(t.fired ? 1 : 0);
        }
        w.patch_u32(
            length_at,
            static_cast<std::uint32_t>(w.size() - start));
    }
    return w.take();
}

std::expected<std::vector<StoredChunk>, std::string>
decode_chunks(
    std::span<const std::byte> bytes,
    const Palette &palette)
{
    ByteReader r(bytes);
    const std::uint32_t count = r.u32();
    if (count > r.left())
    {
        return std::unexpected("more chunks than bytes");
    }
    std::vector<StoredChunk> out;
    out.reserve(count);
    auto bad = [](std::string why)
    {
        return std::unexpected("a stored chunk: " + why);
    };
    for (std::uint32_t k = 0; k < count; ++k)
    {
        const std::uint32_t length = r.u32();
        ByteReader c(r.bytes(length));
        if (!r.ok())
        {
            return bad("cut short");
        }
        StoredChunk s;
        s.grid = c.u32();
        s.x = c.i32();
        s.y = c.i32();
        s.made = c.i64();
        if (const std::uint32_t l = c.u32(); l != none)
        {
            const std::string *layout = palette.at(l);
            if (layout == nullptr)
            {
                return bad(
                    "its layout is not in the palette");
            }
            s.layout = *layout;
        }
        const std::uint16_t levels = c.u16();
        for (std::uint16_t i = 0; i < levels && c.ok(); ++i)
        {
            StoredLevel l;
            l.z = c.i8();
            const std::uint16_t n = c.u16();
            const std::size_t cells = n == 0 ? 256 : n;
            for (std::size_t j = 0; j < cells && c.ok();
                 ++j)
            {
                auto cell = get_cell(c, palette);
                if (!cell)
                {
                    return bad(
                        "a cell names a string not in "
                        "the palette");
                }
                l.palette.push_back(std::move(*cell));
            }
            const int bits = n == 0 ? 0 : index_bits(n);
            if (bits > 0)
            {
                const int per_byte = 8 / bits;
                const unsigned mask = (1u << bits) - 1;
                l.indexes.reserve(256);
                for (int b = 0; b < 256 / per_byte; ++b)
                {
                    const unsigned byte = c.u8();
                    for (int j = 0; j < per_byte; ++j)
                    {
                        l.indexes.push_back(
                            static_cast<std::uint8_t>(
                                (byte >> (j * bits))
                                & mask));
                    }
                }
            }
            s.levels.push_back(std::move(l));
        }
        const std::uint32_t fields = c.u32();
        for (std::uint32_t i = 0; i < fields && c.ok(); ++i)
        {
            StoredField f;
            f.x = c.u8();
            f.y = c.u8();
            f.z = c.i8();
            const std::string *kind = palette.at(c.u32());
            f.intensity = c.u8();
            f.age = c.u32();
            if (kind == nullptr)
            {
                return bad("a field not in the palette");
            }
            f.kind = *kind;
            s.fields.push_back(std::move(f));
        }
        const std::uint32_t triggers = c.u32();
        for (std::uint32_t i = 0; i < triggers && c.ok();
             ++i)
        {
            StoredTrigger t;
            t.x = c.u8();
            t.y = c.u8();
            t.z = c.i8();
            const std::string *kind = palette.at(c.u32());
            t.fired = c.u8() != 0;
            if (kind == nullptr)
            {
                return bad("a trigger not in the palette");
            }
            t.kind = *kind;
            s.triggers.push_back(std::move(t));
        }
        if (!c.ok() || !c.done())
        {
            return bad("its length doesn't match");
        }
        out.push_back(std::move(s));
    }
    if (!r.ok() || !r.done())
    {
        return bad("bytes left over");
    }
    return out;
}

namespace
{

using Obj = JsonValue::Object;
using Arr = JsonValue::Array;

JsonValue
num(std::int64_t v)
{
    return JsonValue(v);
}

std::int64_t
int_of(const JsonValue *v)
{
    if (v == nullptr)
    {
        return 0;
    }
    if (const auto *s = v->signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = v->unsigned_integer_if())
    {
        return static_cast<std::int64_t>(*u);
    }
    return 0;
}

std::string
str_of(const JsonValue *v)
{
    return v == nullptr || v->string_if() == nullptr
               ? std::string{}
               : *v->string_if();
}

JsonValue
cell_text(const StoredCell &c)
{
    Obj o;
    o.emplace("terrain", JsonValue(c.terrain));
    if (!c.furniture.empty())
    {
        o.emplace("furniture", JsonValue(c.furniture));
    }
    o.emplace("flags", num(c.flags));
    o.emplace("state", num(c.state));
    o.emplace("light", num(c.light));
    return JsonValue(std::move(o));
}

StoredCell
cell_from(const JsonValue &v)
{
    return StoredCell{
        str_of(v.find("terrain")),
        str_of(v.find("furniture")),
        static_cast<std::uint16_t>(int_of(v.find("flags"))),
        static_cast<std::uint8_t>(int_of(v.find("state"))),
        static_cast<std::uint8_t>(int_of(v.find("light")))};
}

} // namespace

JsonValue
chunks_to_text(std::span<const StoredChunk> chunks)
{
    Arr all;
    for (const StoredChunk &c : chunks)
    {
        Obj o;
        o.emplace("grid", num(c.grid));
        o.emplace("x", num(c.x));
        o.emplace("y", num(c.y));
        o.emplace("made", num(c.made));
        if (!c.layout.empty())
        {
            o.emplace("layout", JsonValue(c.layout));
        }
        Arr levels;
        for (const StoredLevel &l : c.levels)
        {
            Obj lo;
            lo.emplace("z", num(l.z));
            Arr pal;
            for (const StoredCell &cell : l.palette)
            {
                pal.push_back(cell_text(cell));
            }
            lo.emplace(
                "palette",
                JsonValue(std::move(pal)));
            if (!l.indexes.empty())
            {
                Arr idx;
                for (const std::uint8_t i : l.indexes)
                {
                    idx.push_back(num(i));
                }
                lo.emplace(
                    "cells",
                    JsonValue(std::move(idx)));
            }
            levels.push_back(JsonValue(std::move(lo)));
        }
        o.emplace("levels", JsonValue(std::move(levels)));
        Arr fields;
        for (const StoredField &f : c.fields)
        {
            fields.push_back(JsonValue(
                Obj{{"x", num(f.x)},
                    {"y", num(f.y)},
                    {"z", num(f.z)},
                    {"kind", JsonValue(f.kind)},
                    {"intensity", num(f.intensity)},
                    {"age", num(f.age)}}));
        }
        o.emplace("fields", JsonValue(std::move(fields)));
        Arr triggers;
        for (const StoredTrigger &t : c.triggers)
        {
            triggers.push_back(JsonValue(
                Obj{{"x", num(t.x)},
                    {"y", num(t.y)},
                    {"z", num(t.z)},
                    {"kind", JsonValue(t.kind)},
                    {"fired", JsonValue(t.fired)}}));
        }
        o.emplace(
            "triggers",
            JsonValue(std::move(triggers)));
        all.push_back(JsonValue(std::move(o)));
    }
    return JsonValue(std::move(all));
}

std::expected<std::vector<StoredChunk>, std::string>
chunks_from_text(const JsonValue &text)
{
    const auto *all = text.array_if();
    if (all == nullptr)
    {
        return std::unexpected(
            "stored chunks' text is an array");
    }
    std::vector<StoredChunk> out;
    for (const JsonValue &o : *all)
    {
        StoredChunk c;
        c.grid = static_cast<std::uint32_t>(
            int_of(o.find("grid")));
        c.x = static_cast<std::int32_t>(
            int_of(o.find("x")));
        c.y = static_cast<std::int32_t>(
            int_of(o.find("y")));
        c.made = int_of(o.find("made"));
        c.layout = str_of(o.find("layout"));
        if (const JsonValue *levels = o.find("levels");
            levels != nullptr
            && levels->array_if() != nullptr)
        {
            for (const JsonValue &lv : *levels->array_if())
            {
                StoredLevel l;
                l.z = static_cast<std::int8_t>(
                    int_of(lv.find("z")));
                if (const JsonValue *p = lv.find("palette");
                    p != nullptr
                    && p->array_if() != nullptr)
                {
                    for (const JsonValue &cell :
                         *p->array_if())
                    {
                        l.palette.push_back(
                            cell_from(cell));
                    }
                }
                if (const JsonValue *cells
                    = lv.find("cells");
                    cells != nullptr
                    && cells->array_if() != nullptr)
                {
                    for (const JsonValue &i :
                         *cells->array_if())
                    {
                        l.indexes.push_back(
                            static_cast<std::uint8_t>(
                                int_of(&i)));
                    }
                    if (l.indexes.size() != 256)
                    {
                        return std::unexpected(
                            "a level's cells "
                            "are 256");
                    }
                }
                c.levels.push_back(std::move(l));
            }
        }
        if (const JsonValue *fields = o.find("fields");
            fields != nullptr
            && fields->array_if() != nullptr)
        {
            for (const JsonValue &f : *fields->array_if())
            {
                c.fields.push_back(
                    StoredField{
                        static_cast<std::uint8_t>(
                            int_of(f.find("x"))),
                        static_cast<std::uint8_t>(
                            int_of(f.find("y"))),
                        static_cast<std::int8_t>(
                            int_of(f.find("z"))),
                        str_of(f.find("kind")),
                        static_cast<std::uint8_t>(
                            int_of(f.find("intensity"))),
                        static_cast<std::uint32_t>(
                            int_of(f.find("age")))});
            }
        }
        if (const JsonValue *triggers = o.find("triggers");
            triggers != nullptr
            && triggers->array_if() != nullptr)
        {
            for (const JsonValue &t : *triggers->array_if())
            {
                const JsonValue *fired = t.find("fired");
                c.triggers.push_back(
                    StoredTrigger{
                        static_cast<std::uint8_t>(
                            int_of(t.find("x"))),
                        static_cast<std::uint8_t>(
                            int_of(t.find("y"))),
                        static_cast<std::int8_t>(
                            int_of(t.find("z"))),
                        str_of(t.find("kind")),
                        fired != nullptr
                            && fired->boolean_if()
                                   != nullptr
                            && *fired->boolean_if()});
            }
        }
        out.push_back(std::move(c));
    }
    return out;
}

} // namespace sqgame
