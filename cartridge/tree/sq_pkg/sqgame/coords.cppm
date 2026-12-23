// sqgame.coords: the coordinate ladder
// (docs/specs/coordinates.md).
//
// x grows east, y south, z up. A tile is 1 m; a chunk is
// 16 tiles, a block 64, a region 4,096: each a power of
// two, so a conversion is a shift. A point's scale and
// origin are part of its type, so code that mixes scales
// or origins does not compile; only the named functions
// here convert.

export module sqgame.coords;

import std;
import sqgame.units;

export namespace sqgame
{

/// A scale, by its shift from tiles.
enum class Scale : std::uint8_t
{
    tile = 0,
    chunk = 4,
    block = 6,
    region = 12,
};

/// What a point is measured from.
enum class Origin : std::uint8_t
{
    /// the grid's own origin
    abs,
    /// the reality bubble's corner
    bubble,
    /// inside the next scale up: 0 to n - 1
    local,
};

/// A difference between two points of one type.
struct Delta
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;

    friend constexpr bool
    operator==(const Delta &, const Delta &) = default;
};

/// A point at a scale, from an origin.
template <Scale S, Origin O>
struct Point
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int8_t z = 0;

    static constexpr Scale scale = S;
    static constexpr Origin origin = O;

    friend constexpr bool
    operator==(const Point &, const Point &) = default;

    friend constexpr auto
    operator<=>(const Point &, const Point &) = default;

    friend constexpr Point
    operator+(Point p, Delta d) noexcept
    {
        return Point{
            p.x + d.x,
            p.y + d.y,
            static_cast<std::int8_t>(p.z + d.z)};
    }

    friend constexpr Delta
    operator-(Point a, Point b) noexcept
    {
        return Delta{a.x - b.x, a.y - b.y, a.z - b.z};
    }
};

using TileAbs = Point<Scale::tile, Origin::abs>;
using ChunkAbs = Point<Scale::chunk, Origin::abs>;
using BlockAbs = Point<Scale::block, Origin::abs>;
using RegionAbs = Point<Scale::region, Origin::abs>;
using TileBubble = Point<Scale::tile, Origin::bubble>;
using ChunkBubble = Point<Scale::chunk, Origin::bubble>;
/// A tile inside its chunk: 0 to 15.
using TileLocal = Point<Scale::tile, Origin::local>;

inline constexpr std::int32_t chunk_tiles = 16;
inline constexpr std::int32_t block_tiles = 64;
inline constexpr std::int32_t region_tiles = 4096;

/// The coarser point that holds `p`: tile to chunk, to
/// block, to region, chunk to block, and so on. An
/// arithmetic shift rounds toward minus infinity.
template <Scale To, Scale From>
    requires(static_cast<int>(To) > static_cast<int>(From))
[[nodiscard]] constexpr Point<To, Origin::abs>
coarser(Point<From, Origin::abs> p) noexcept
{
    constexpr int s
        = static_cast<int>(To) - static_cast<int>(From);
    return Point<To, Origin::abs>{p.x >> s, p.y >> s, p.z};
}

[[nodiscard]] constexpr ChunkAbs
chunk_of(TileAbs t) noexcept
{
    return coarser<Scale::chunk>(t);
}

[[nodiscard]] constexpr BlockAbs
block_of(TileAbs t) noexcept
{
    return coarser<Scale::block>(t);
}

[[nodiscard]] constexpr RegionAbs
region_of(TileAbs t) noexcept
{
    return coarser<Scale::region>(t);
}

/// A tile's place in its chunk: always 0 to 15, also for
/// negative tiles.
[[nodiscard]] constexpr TileLocal
local_of(TileAbs t) noexcept
{
    return TileLocal{t.x & 15, t.y & 15, t.z};
}

/// The tile at `local` in chunk `c`.
[[nodiscard]] constexpr TileAbs
tile_at(ChunkAbs c, TileLocal local) noexcept
{
    return TileAbs{
        (c.x << 4) + local.x,
        (c.y << 4) + local.y,
        local.z};
}

/// A chunk's north-west tile, at level `z`.
[[nodiscard]] constexpr TileAbs
corner_of(ChunkAbs c, std::int8_t z = 0) noexcept
{
    return TileAbs{c.x << 4, c.y << 4, z};
}

/// A tile measured from the bubble whose north-west
/// chunk is `bubble`.
[[nodiscard]] constexpr TileBubble
in_bubble(TileAbs t, ChunkAbs bubble) noexcept
{
    return TileBubble{
        t.x - (bubble.x << 4),
        t.y - (bubble.y << 4),
        t.z};
}

[[nodiscard]] constexpr TileAbs
from_bubble(TileBubble t, ChunkAbs bubble) noexcept
{
    return TileAbs{
        t.x + (bubble.x << 4),
        t.y + (bubble.y << 4),
        t.z};
}

/// A grid's edges: a width that wraps east to west (0:
/// none) and the size outside which y is off the map
/// (0: unbounded), in tiles (coordinates.md, section 5).
struct Edges
{
    std::int32_t width = 0;
    std::int32_t height = 0;
    bool wraps_x = false;
};

/// x brought into 0 .. width - 1 on a wrapping grid.
[[nodiscard]] constexpr std::int32_t
wrapped_x(std::int32_t x, const Edges &e) noexcept
{
    if (!e.wraps_x || e.width <= 0)
    {
        return x;
    }
    return static_cast<std::int32_t>(floor_mod(x, e.width));
}

/// The point with its x wrapped.
template <Scale S>
[[nodiscard]] constexpr Point<S, Origin::abs>
wrapped(Point<S, Origin::abs> p, const Edges &e) noexcept
{
    Edges at = e;
    at.width = e.width >> static_cast<int>(S);
    p.x = wrapped_x(p.x, at);
    return p;
}

/// The east-west difference from x1 to x2: the shorter
/// way round on a wrapping grid.
[[nodiscard]] constexpr std::int32_t
delta_x(
    std::int32_t x1,
    std::int32_t x2,
    const Edges &e) noexcept
{
    if (!e.wraps_x || e.width <= 0)
    {
        return x2 - x1;
    }
    auto dx = static_cast<std::int32_t>(
        floor_mod(std::int64_t{x2} - x1, e.width));
    if (dx > e.width / 2)
    {
        dx -= e.width;
    }
    return dx;
}

/// Whether a tile is on the map: x anywhere on a
/// wrapping grid, else 0 .. width - 1 when the width is
/// set; y in 0 .. height - 1 when the height is set. Off
/// the map counts as solid and unseen.
[[nodiscard]] constexpr bool
on_map(TileAbs t, const Edges &e) noexcept
{
    if (!e.wraps_x && e.width > 0
        && (t.x < 0 || t.x >= e.width))
    {
        return false;
    }
    return e.height <= 0 || (t.y >= 0 && t.y < e.height);
}

/// Steps from a to b: Chebyshev (a diagonal step is one),
/// plus the levels.
[[nodiscard]] constexpr std::int64_t
move_distance(TileAbs a, TileAbs b, const Edges &e) noexcept
{
    const std::int64_t dx = delta_x(a.x, b.x, e);
    const std::int64_t dy = std::int64_t{b.y} - a.y;
    const std::int64_t dz = std::int64_t{b.z} - a.z;
    return std::max(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy)
           + (dz < 0 ? -dz : dz);
}

/// The distance squared from a to b in millimetres, for
/// sight and sound, compared without a square root. A
/// level counts as one storey's height.
[[nodiscard]] constexpr std::int64_t
distance_squared_mm(
    TileAbs a,
    TileAbs b,
    const Edges &e,
    std::int64_t cell_mm = 1000,
    std::int64_t storey_mm = 3000) noexcept
{
    const std::int64_t dx = delta_x(a.x, b.x, e) * cell_mm;
    const std::int64_t dy
        = (std::int64_t{b.y} - a.y) * cell_mm;
    const std::int64_t dz
        = (std::int64_t{b.z} - a.z) * storey_mm;
    return dx * dx + dy * dy + dz * dz;
}

/// The four sides: north, east, south, west.
inline constexpr std::array<Delta, 4> sides{
    Delta{0, -1, 0},
    Delta{1, 0, 0},
    Delta{0, 1, 0},
    Delta{-1, 0, 0}};

/// The eight neighbours, clockwise from north: heading
/// 0 to 7, 45 degrees each (note 9).
inline constexpr std::array<Delta, 8> headings{
    Delta{0, -1, 0},
    Delta{1, -1, 0},
    Delta{1, 0, 0},
    Delta{1, 1, 0},
    Delta{0, 1, 0},
    Delta{-1, 1, 0},
    Delta{-1, 0, 0},
    Delta{-1, -1, 0}};

inline constexpr Delta up{0, 0, 1};
inline constexpr Delta down{0, 0, -1};

/// The neighbour of `t` at heading `h` (0 to 7), with
/// its x wrapped.
[[nodiscard]] constexpr TileAbs
neighbour(TileAbs t, int h, const Edges &e) noexcept
{
    return wrapped(
        t + headings[static_cast<std::size_t>(h & 7)],
        e);
}

} // namespace sqgame
