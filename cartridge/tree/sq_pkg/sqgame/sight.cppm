// sqgame.sight: what a being sees (bubble-view.md,
// sections 1 and 3).
//
// Symmetric shadowcasting (Albert Ford's), per level, in
// integers: a slope is a fraction, compared by cross
// multiplying, so no floating point is used. Light cuts
// sight: a dark cell is seen only within the viewer's night
// vision range (1 cell without it). Levels below are seen
// through open cells, down to four.

export module sqgame.sight;

import std;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.map;
import sqgame.units;

export namespace sqgame
{

/// The four light bands (bubble-view.md, section 3).
enum class LightBand : std::uint8_t
{
    dark,
    dim,
    lit,
    bright,
};

[[nodiscard]] constexpr LightBand
band_of(std::uint8_t light) noexcept
{
    return light < 16    ? LightBand::dark
           : light < 64  ? LightBand::dim
           : light < 192 ? LightBand::lit
                         : LightBand::bright;
}

/// Levels below the viewer's that are ever seen (ours).
inline constexpr std::int32_t max_levels_below = 4;

/// Daylight on a surface grid at or above level 0, by the
/// clock (ours): lit from 6:00 to 18:00, dim the hour
/// either side, dark at night. Vessels and levels below
/// ground have none.
[[nodiscard]] std::uint8_t
ambient_light(
    const Game &g,
    std::uint32_t grid,
    std::int8_t z);

/// A cell's light: its own light byte or the daylight,
/// whichever is brighter.
[[nodiscard]] std::uint8_t
light_at(const Game &g, std::uint32_t grid, TileAbs t);

/// Who looks, from where, how far.
struct Viewer
{
    std::uint32_t grid = 0;
    TileAbs at;
    /// sight range in cells
    std::int32_t range = 0;
    /// dark cells are seen within this many cells
    std::int32_t night = 1;
    std::int32_t levels_below = max_levels_below;
};

/// A being's viewer now: its senses' sight range (scaled by
/// its Perception), no night vision yet (ours).
[[nodiscard]] Viewer
viewer_of(const Game &g, Handle h);

/// What a viewer sees in a window of `width` by `height`
/// cells centred on it, its own level and the levels below.
class Sight
{
public:
    Sight() = default;
    Sight(
        std::uint32_t grid,
        TileAbs corner,
        std::int32_t width,
        std::int32_t height,
        std::int32_t levels);

    [[nodiscard]] std::uint32_t
    grid() const noexcept
    {
        return grid_;
    }

    /// The window's top left cell on the viewer's level.
    [[nodiscard]] TileAbs
    corner() const noexcept
    {
        return corner_;
    }

    [[nodiscard]] std::int32_t
    width() const noexcept
    {
        return width_;
    }

    [[nodiscard]] std::int32_t
    height() const noexcept
    {
        return height_;
    }

    /// 1 plus the levels below that are kept.
    [[nodiscard]] std::int32_t
    levels() const noexcept
    {
        return levels_;
    }

    [[nodiscard]] bool
    inside(TileAbs t) const noexcept;

    /// Seen now (false outside the window).
    [[nodiscard]] bool
    sees(TileAbs t) const noexcept;

    void
    mark(TileAbs t) noexcept;

    /// How many cells are seen.
    [[nodiscard]] std::int32_t
    count() const noexcept;

    /// Bytes it holds.
    [[nodiscard]] std::size_t
    bytes() const noexcept
    {
        return seen_.size();
    }

private:
    [[nodiscard]] std::optional<std::size_t>
    index(TileAbs t) const noexcept;

    std::uint32_t grid_ = 0;
    TileAbs corner_;
    std::int32_t width_ = 0;
    std::int32_t height_ = 0;
    std::int32_t levels_ = 1;
    std::vector<std::uint8_t> seen_;
};

/// Cast sight for `v` over a window of `width` by `height`
/// cells centred on it.
[[nodiscard]] Sight
look(
    const Game &g,
    const Viewer &v,
    std::int32_t width,
    std::int32_t height);

/// Whether `v` sees cell `t` on its own level, by the same
/// cast (for checks; casts a window just big enough).
[[nodiscard]] bool
can_see(const Game &g, const Viewer &v, TileAbs t);

} // namespace sqgame

namespace sqgame
{

namespace
{

/// A slope: num / den, den > 0.
struct Slope
{
    std::int64_t num = 0;
    std::int64_t den = 1;
};

/// floor(a / b) for b > 0.
std::int64_t
floor_div(std::int64_t a, std::int64_t b) noexcept
{
    std::int64_t q = a / b;
    if ((a % b != 0) && (a < 0))
    {
        --q;
    }
    return q;
}

/// ceil(a / b) for b > 0.
std::int64_t
ceil_div(std::int64_t a, std::int64_t b) noexcept
{
    return -floor_div(-a, b);
}

/// The column where `depth` meets `s`, rounding ties up:
/// floor(depth * s + 1/2).
std::int64_t
round_ties_up(std::int64_t depth, Slope s) noexcept
{
    return floor_div(2 * depth * s.num + s.den, 2 * s.den);
}

/// ceil(depth * s - 1/2).
std::int64_t
round_ties_down(std::int64_t depth, Slope s) noexcept
{
    return ceil_div(2 * depth * s.num - s.den, 2 * s.den);
}

/// The slope to a tile's near edge: (2 col - 1) / (2
/// depth).
Slope
edge_slope(std::int64_t depth, std::int64_t col) noexcept
{
    return Slope{2 * col - 1, 2 * depth};
}

/// col lies within [depth * start, depth * end].
bool
symmetric(
    std::int64_t depth,
    std::int64_t col,
    Slope start,
    Slope end) noexcept
{
    return col * start.den >= depth * start.num
           && col * end.den <= depth * end.num;
}

/// One quadrant's cast (north 0, east 1, south 2, west 3),
/// row by row, iterative.
template <class Opaque, class Reveal>
void
cast_quadrant(
    int quadrant,
    std::int32_t range,
    const Opaque &opaque,
    const Reveal &reveal)
{
    // A quadrant's (depth, col) to a delta from the origin.
    auto delta
        = [quadrant](
              std::int64_t depth,
              std::int64_t col) -> std::pair<int, int>
    {
        const int d = static_cast<int>(depth);
        const int c = static_cast<int>(col);
        switch (quadrant)
        {
            case 0:
                return {c, -d};
            case 1:
                return {d, c};
            case 2:
                return {c, d};
            default:
                return {-d, c};
        }
    };
    struct Row
    {
        std::int64_t depth;
        Slope start;
        Slope end;
    };
    std::vector<Row> rows;
    rows.push_back(Row{1, Slope{-1, 1}, Slope{1, 1}});
    while (!rows.empty())
    {
        Row row = rows.back();
        rows.pop_back();
        if (row.depth > range)
        {
            continue;
        }
        const std::int64_t min_col
            = round_ties_up(row.depth, row.start);
        const std::int64_t max_col
            = round_ties_down(row.depth, row.end);
        std::optional<bool> prev_wall;
        for (std::int64_t col = min_col; col <= max_col;
             ++col)
        {
            const auto [dx, dy] = delta(row.depth, col);
            const bool wall = opaque(dx, dy);
            if (wall
                || symmetric(
                    row.depth,
                    col,
                    row.start,
                    row.end))
            {
                reveal(dx, dy);
            }
            if (prev_wall && *prev_wall && !wall)
            {
                row.start = edge_slope(row.depth, col);
            }
            if (prev_wall && !*prev_wall && wall)
            {
                Row next{
                    row.depth + 1,
                    row.start,
                    edge_slope(row.depth, col)};
                rows.push_back(next);
            }
            prev_wall = wall;
        }
        if (prev_wall && !*prev_wall)
        {
            rows.push_back(
                Row{row.depth + 1, row.start, row.end});
        }
    }
}

/// A cell lets the eye down to the level below: an open
/// shape (air, a hole, a stairwell's top).
bool
see_down(const Game &g, std::uint32_t grid, TileAbs t)
{
    const Cell c = g.cell(grid, t);
    if (c == off_map_cell)
    {
        return false;
    }
    return g.terrain_of(c).open;
}

} // namespace

std::uint8_t
ambient_light(
    const Game &g,
    std::uint32_t grid,
    std::int8_t z)
{
    const Grid *gr = g.map.grid(grid);
    if (gr == nullptr || gr->kind() != GridKind::surface
        || z < 0)
    {
        return 0;
    }
    const std::int64_t second = floor_mod(g.turn, 86400);
    const std::int64_t hour = second / 3600;
    if (hour >= 6 && hour < 18)
    {
        return 160;
    }
    if (hour == 5 || hour == 18)
    {
        return 40;
    }
    return 4;
}

std::uint8_t
light_at(const Game &g, std::uint32_t grid, TileAbs t)
{
    const Cell c = g.cell(grid, t);
    return std::max(c.light, ambient_light(g, grid, t.z));
}

Viewer
viewer_of(const Game &g, Handle h)
{
    Viewer v;
    const Location &at
        = g.store.place(g.store.outermost(h));
    if (at.kind != PlaceKind::grid)
    {
        return v;
    }
    v.grid = at.grid;
    v.at = at.cell;
    v.range = g.senses(h).first;
    v.night = 1;
    return v;
}

Sight::Sight(
    std::uint32_t grid,
    TileAbs corner,
    std::int32_t width,
    std::int32_t height,
    std::int32_t levels)
    : grid_(grid)
    , corner_(corner)
    , width_(std::max(0, width))
    , height_(std::max(0, height))
    , levels_(std::clamp(levels, 1, 1 + max_levels_below))
    , seen_(
          static_cast<std::size_t>(width_)
              * static_cast<std::size_t>(height_)
              * static_cast<std::size_t>(levels_),
          0)
{
}

std::optional<std::size_t>
Sight::index(TileAbs t) const noexcept
{
    const std::int32_t x = t.x - corner_.x;
    const std::int32_t y = t.y - corner_.y;
    const std::int32_t d = corner_.z - t.z;
    if (x < 0 || y < 0 || x >= width_ || y >= height_
        || d < 0 || d >= levels_)
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(
        (d * height_ + y) * width_ + x);
}

bool
Sight::inside(TileAbs t) const noexcept
{
    return index(t).has_value();
}

bool
Sight::sees(TileAbs t) const noexcept
{
    const auto i = index(t);
    return i && seen_[*i] != 0;
}

void
Sight::mark(TileAbs t) noexcept
{
    if (const auto i = index(t))
    {
        seen_[*i] = 1;
    }
}

std::int32_t
Sight::count() const noexcept
{
    std::int32_t n = 0;
    for (const std::uint8_t s : seen_)
    {
        n += s;
    }
    return n;
}

Sight
look(
    const Game &g,
    const Viewer &v,
    std::int32_t width,
    std::int32_t height)
{
    const TileAbs corner{
        v.at.x - width / 2,
        v.at.y - height / 2,
        v.at.z};
    Sight s(
        v.grid,
        corner,
        width,
        height,
        1
            + std::clamp(
                v.levels_below,
                0,
                max_levels_below));
    if (g.map.grid(v.grid) == nullptr)
    {
        return s;
    }
    const std::int64_t range = std::max(0, v.range);
    const std::int64_t r2 = range * range + range;
    const std::int64_t night = std::max(1, v.night);
    const std::int64_t n2 = night * night + night;
    auto at = [&](int dx, int dy)
    {
        return TileAbs{v.at.x + dx, v.at.y + dy, v.at.z};
    };
    auto opaque = [&](int dx, int dy)
    {
        return !g.see_through(v.grid, at(dx, dy));
    };
    auto reveal = [&](int dx, int dy)
    {
        const std::int64_t d2
            = std::int64_t{dx} * dx + std::int64_t{dy} * dy;
        if (d2 > r2)
        {
            return;
        }
        const TileAbs t = at(dx, dy);
        if (d2 > n2
            && band_of(light_at(g, v.grid, t))
                   == LightBand::dark)
        {
            return;
        }
        s.mark(t);
    };
    s.mark(v.at);
    for (int q = 0; q < 4; ++q)
    {
        cast_quadrant(
            q,
            static_cast<std::int32_t>(range),
            opaque,
            reveal);
    }
    // Levels below, through open cells seen above (ours:
    // the eye drops straight down; a cell below is lit or
    // near enough as on the viewer's level).
    for (std::int32_t d = 1; d < s.levels(); ++d)
    {
        const auto z = static_cast<std::int8_t>(v.at.z - d);
        for (std::int32_t y = 0; y < height; ++y)
        {
            for (std::int32_t x = 0; x < width; ++x)
            {
                const TileAbs above{
                    corner.x + x,
                    corner.y + y,
                    static_cast<std::int8_t>(z + 1)};
                if (!s.sees(above)
                    || !see_down(g, v.grid, above))
                {
                    continue;
                }
                const TileAbs below{above.x, above.y, z};
                const std::int64_t dx = below.x - v.at.x;
                const std::int64_t dy = below.y - v.at.y;
                if (dx * dx + dy * dy > n2
                    && band_of(light_at(g, v.grid, below))
                           == LightBand::dark)
                {
                    continue;
                }
                s.mark(below);
            }
        }
    }
    return s;
}

bool
can_see(const Game &g, const Viewer &v, TileAbs t)
{
    if (t.z != v.at.z)
    {
        return false;
    }
    const std::int32_t dx = std::abs(t.x - v.at.x);
    const std::int32_t dy = std::abs(t.y - v.at.y);
    Viewer one = v;
    one.levels_below = 0;
    const Sight s = look(g, one, 2 * dx + 3, 2 * dy + 3);
    return s.sees(t);
}

} // namespace sqgame
