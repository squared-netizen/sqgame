// sqgame.memory: the player character's map memory
// (bubble-view.md, section 2).
//
// What it has seen stays on the map, drawn darker: per
// cell its terrain, its furniture and its top item's kind,
// six bytes, kept per 16 by 16 chunk and level, only where
// something was seen. Remembered, not current: a door seen
// open stays open until seen again. Beings are never
// remembered.

export module sqgame.memory;

import std;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.map;
import sqgame.sight;

export namespace sqgame
{

/// One remembered cell: six bytes.
struct Remembered
{
    std::uint16_t terrain = 0;
    std::uint16_t furniture = 0;
    /// the top item's kind (0: none)
    std::uint16_t item = 0;

    friend constexpr bool
    operator==(const Remembered &, const Remembered &)
        = default;
};
static_assert(sizeof(Remembered) == 6);

/// Map memory of one character, every grid it has seen.
class Memory
{
public:
    /// A chunk's level of memory.
    struct Page
    {
        std::array<std::uint64_t, 4> seen{};
        std::array<Remembered, 256> cells{};

        [[nodiscard]] bool
        has(std::int32_t i) const noexcept
        {
            return ((seen[static_cast<std::size_t>(i >> 6)]
                     >> (i & 63))
                    & 1)
                   != 0;
        }

        friend bool
        operator==(const Page &, const Page &) = default;
    };

    /// What it remembers of a cell, or nothing.
    [[nodiscard]] std::optional<Remembered>
    at(std::uint32_t grid, TileAbs t) const;

    /// Remember a cell as it is now.
    void
    remember(std::uint32_t grid, TileAbs t, Remembered r);

    /// Forget a cell (tests, a command).
    void
    forget(std::uint32_t grid, TileAbs t);

    /// Remember every cell `s` sees, as `g` holds it now.
    /// Returns how many changed.
    std::int32_t
    update(const Game &g, const Sight &s);

    /// Cells remembered in all.
    [[nodiscard]] std::size_t
    count() const;

    /// Pages kept.
    [[nodiscard]] std::size_t
    pages() const noexcept
    {
        return pages_.size();
    }

    [[nodiscard]] std::size_t
    bytes() const noexcept
    {
        return pages_.size() * (sizeof(Page) + 48);
    }

    /// Pages changed since the last take, as
    /// (grid, region x, region y) of the save's files.
    [[nodiscard]] std::set<std::tuple<
        std::uint32_t,
        std::int32_t,
        std::int32_t>>
    take_changed();

    /// The save's file for a region: its pages as bytes
    /// (state/memory/<grid>/<rx>.<ry>.bin).
    [[nodiscard]] std::vector<std::byte>
    write_region(
        std::uint32_t grid,
        std::int32_t rx,
        std::int32_t ry) const;

    /// Read a region's bytes back.
    [[nodiscard]] std::expected<void, std::string>
    read_region(std::span<const std::byte> bytes);

    /// Every region that has a page.
    [[nodiscard]] std::set<std::tuple<
        std::uint32_t,
        std::int32_t,
        std::int32_t>>
    regions() const;

    /// The same cells remembered (what changed since a
    /// take is not compared).
    friend bool
    operator==(const Memory &a, const Memory &b)
    {
        return a.pages_ == b.pages_;
    }

private:
    using Key = std::tuple<
        std::uint32_t,
        std::int32_t,
        std::int32_t,
        std::int8_t>;

    std::map<Key, Page> pages_;
    std::set<std::tuple<
        std::uint32_t,
        std::int32_t,
        std::int32_t>>
        changed_;
};

/// A memory region: 64 by 64 chunks (a kilometre square
/// of 1 m cells), as the save's chunk regions (ours).
inline constexpr std::int32_t memory_region_chunks = 64;

/// What `g` holds at a cell, as memory would keep it.
[[nodiscard]] Remembered
as_remembered(const Game &g, std::uint32_t grid, TileAbs t);

} // namespace sqgame

namespace sqgame
{

namespace
{

std::int32_t
cell_index(TileAbs t) noexcept
{
    return ((t.y & 15) << 4) | (t.x & 15);
}

std::int32_t
region_of_chunk(std::int32_t c) noexcept
{
    return c >= 0 ? c / memory_region_chunks
                  : -((-c + memory_region_chunks - 1)
                      / memory_region_chunks);
}

void
put_u16(std::vector<std::byte> &out, std::uint16_t v)
{
    out.push_back(static_cast<std::byte>(v & 0xff));
    out.push_back(static_cast<std::byte>(v >> 8));
}

void
put_u32(std::vector<std::byte> &out, std::uint32_t v)
{
    for (int i = 0; i < 4; ++i)
    {
        out.push_back(
            static_cast<std::byte>((v >> (8 * i)) & 0xff));
    }
}

void
put_u64(std::vector<std::byte> &out, std::uint64_t v)
{
    for (int i = 0; i < 8; ++i)
    {
        out.push_back(
            static_cast<std::byte>((v >> (8 * i)) & 0xff));
    }
}

struct In
{
    std::span<const std::byte> b;
    std::size_t at = 0;
    bool ok = true;

    std::uint64_t
    read(int n)
    {
        if (at + static_cast<std::size_t>(n) > b.size())
        {
            ok = false;
            return 0;
        }
        std::uint64_t v = 0;
        for (int i = 0; i < n; ++i)
        {
            v |= std::uint64_t{std::to_integer<
                     std::uint8_t>(b[at++])}
                 << (8 * i);
        }
        return v;
    }
};

constexpr std::uint32_t memory_magic = 0x4d454d31; // "MEM1"

} // namespace

Remembered
as_remembered(const Game &g, std::uint32_t grid, TileAbs t)
{
    const Cell c = g.cell(grid, t);
    Remembered r{c.terrain, c.furniture, 0};
    for (const Handle h : g.store.at(grid, t))
    {
        const Item *i = g.store.get<Item>(h);
        if (i != nullptr
            && g.store.place(h).kind == PlaceKind::grid
            && !g.is_living(h))
        {
            r.item = static_cast<std::uint16_t>(i->kind);
            break;
        }
    }
    return r;
}

std::optional<Remembered>
Memory::at(std::uint32_t grid, TileAbs t) const
{
    const ChunkAbs c = chunk_of(t);
    const auto it = pages_.find(Key{grid, c.x, c.y, t.z});
    if (it == pages_.end())
    {
        return std::nullopt;
    }
    const std::int32_t i = cell_index(t);
    if (!it->second.has(i))
    {
        return std::nullopt;
    }
    return it->second.cells[static_cast<std::size_t>(i)];
}

void
Memory::remember(
    std::uint32_t grid,
    TileAbs t,
    Remembered r)
{
    const ChunkAbs c = chunk_of(t);
    Page &p = pages_[Key{grid, c.x, c.y, t.z}];
    const std::int32_t i = cell_index(t);
    const std::uint64_t bit = std::uint64_t{1} << (i & 63);
    std::uint64_t &word
        = p.seen[static_cast<std::size_t>(i >> 6)];
    Remembered &cell = p.cells[static_cast<std::size_t>(i)];
    if ((word & bit) != 0 && cell == r)
    {
        return;
    }
    word |= bit;
    cell = r;
    changed_.insert(
        {grid, region_of_chunk(c.x), region_of_chunk(c.y)});
}

void
Memory::forget(std::uint32_t grid, TileAbs t)
{
    const ChunkAbs c = chunk_of(t);
    const auto it = pages_.find(Key{grid, c.x, c.y, t.z});
    if (it == pages_.end())
    {
        return;
    }
    const std::int32_t i = cell_index(t);
    it->second.seen[static_cast<std::size_t>(i >> 6)]
        &= ~(std::uint64_t{1} << (i & 63));
    it->second.cells[static_cast<std::size_t>(i)] = {};
    changed_.insert(
        {grid, region_of_chunk(c.x), region_of_chunk(c.y)});
}

std::int32_t
Memory::update(const Game &g, const Sight &s)
{
    std::int32_t n = 0;
    for (std::int32_t d = 0; d < s.levels(); ++d)
    {
        for (std::int32_t y = 0; y < s.height(); ++y)
        {
            for (std::int32_t x = 0; x < s.width(); ++x)
            {
                const TileAbs t{
                    s.corner().x + x,
                    s.corner().y + y,
                    static_cast<std::int8_t>(
                        s.corner().z - d)};
                if (!s.sees(t))
                {
                    continue;
                }
                const Remembered r
                    = as_remembered(g, s.grid(), t);
                const auto old = at(s.grid(), t);
                if (!old || *old != r)
                {
                    remember(s.grid(), t, r);
                    ++n;
                }
            }
        }
    }
    return n;
}

std::size_t
Memory::count() const
{
    std::size_t n = 0;
    for (const auto &[k, p] : pages_)
    {
        for (const std::uint64_t w : p.seen)
        {
            n += static_cast<std::size_t>(std::popcount(w));
        }
    }
    return n;
}

std::set<
    std::tuple<std::uint32_t, std::int32_t, std::int32_t>>
Memory::take_changed()
{
    return std::exchange(changed_, {});
}

std::set<
    std::tuple<std::uint32_t, std::int32_t, std::int32_t>>
Memory::regions() const
{
    std::set<std::tuple<
        std::uint32_t,
        std::int32_t,
        std::int32_t>>
        out;
    for (const auto &[k, p] : pages_)
    {
        out.insert(
            {std::get<0>(k),
             region_of_chunk(std::get<1>(k)),
             region_of_chunk(std::get<2>(k))});
    }
    return out;
}

std::vector<std::byte>
Memory::write_region(
    std::uint32_t grid,
    std::int32_t rx,
    std::int32_t ry) const
{
    // Header: magic, version 1, grid, region, page count;
    // then each page: chunk x, y, level, its seen mask, and
    // its seen cells' six bytes in cell order (ours).
    std::vector<std::byte> out;
    put_u32(out, memory_magic);
    put_u16(out, 1);
    put_u32(out, grid);
    put_u32(out, static_cast<std::uint32_t>(rx));
    put_u32(out, static_cast<std::uint32_t>(ry));
    std::vector<const std::pair<const Key, Page> *> mine;
    for (const auto &kv : pages_)
    {
        const auto &[g, cx, cy, z] = kv.first;
        if (g == grid && region_of_chunk(cx) == rx
            && region_of_chunk(cy) == ry)
        {
            mine.push_back(&kv);
        }
    }
    put_u32(out, static_cast<std::uint32_t>(mine.size()));
    for (const auto *kv : mine)
    {
        const auto &[g, cx, cy, z] = kv->first;
        put_u32(out, static_cast<std::uint32_t>(cx));
        put_u32(out, static_cast<std::uint32_t>(cy));
        out.push_back(
            static_cast<std::byte>(
                static_cast<std::uint8_t>(z)));
        for (const std::uint64_t w : kv->second.seen)
        {
            put_u64(out, w);
        }
        for (std::int32_t i = 0; i < 256; ++i)
        {
            if (!kv->second.has(i))
            {
                continue;
            }
            const Remembered &r
                = kv->second
                      .cells[static_cast<std::size_t>(i)];
            put_u16(out, r.terrain);
            put_u16(out, r.furniture);
            put_u16(out, r.item);
        }
    }
    return out;
}

std::expected<void, std::string>
Memory::read_region(std::span<const std::byte> bytes)
{
    In in{bytes};
    if (in.read(4) != memory_magic)
    {
        return std::unexpected("not a memory region");
    }
    if (const auto v = in.read(2); v != 1)
    {
        return std::unexpected(
            std::format(
                "memory version {}; this engine reads 1",
                v));
    }
    const auto grid
        = static_cast<std::uint32_t>(in.read(4));
    (void)in.read(4);
    (void)in.read(4);
    const auto n = in.read(4);
    for (std::uint64_t p = 0; p < n && in.ok; ++p)
    {
        const auto cx = static_cast<std::int32_t>(
            static_cast<std::uint32_t>(in.read(4)));
        const auto cy = static_cast<std::int32_t>(
            static_cast<std::uint32_t>(in.read(4)));
        const auto z = static_cast<std::int8_t>(
            static_cast<std::uint8_t>(in.read(1)));
        Page page;
        for (std::uint64_t &w : page.seen)
        {
            w = in.read(8);
        }
        for (std::int32_t i = 0; i < 256 && in.ok; ++i)
        {
            if (!page.has(i))
            {
                continue;
            }
            Remembered &r
                = page.cells[static_cast<std::size_t>(i)];
            r.terrain
                = static_cast<std::uint16_t>(in.read(2));
            r.furniture
                = static_cast<std::uint16_t>(in.read(2));
            r.item = static_cast<std::uint16_t>(in.read(2));
        }
        pages_[Key{grid, cx, cy, z}] = page;
    }
    if (!in.ok || in.at != bytes.size())
    {
        return std::unexpected(
            "memory region cut short or too long");
    }
    return {};
}

} // namespace sqgame
