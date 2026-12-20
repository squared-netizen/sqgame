// Module interface unit.
//
// Discrete-3D tile map + entity world.
//
//   A "layer" is a z-level. z = 0 is the ground plane; z > 0 is height, z < 0 is depth.
//   A "tile" is one Cell at (x, y, z). Everything about that tile -- what it is,
//   whether it blocks, whether it has been seen, how bright it is -- lives IN the cell.
//   There are no side layers for properties.
//
//   Grid3<T>   dense x*y*z array of T. The one storage primitive.
//   Glyph      what a tile kind or entity looks like: a character, optionally with a texture region.
//   TileSet    shared definitions (name, glyph, default flags), indexed by TileId.
//   Cell       8 bytes: tile id + per-tile flags + small state + light.
//   TileMap    TileSet + Grid3<Cell>. Terrain/property questions. No entities.
//   World      TileMap + entity pool + per-tile occupancy. "What is here / around?"
//   TileRef    value handle (world, coord) for asking about one tile.
//   Components your own state: any struct, attached to an entity with world.add<T>(id).
//              Systems are plain functions over world.each<A, B>(...). See "components" below.
//
// Nothing allocates after setup except spawning an entity (and that reuses freed
// slots). Queries return values, references, pointers or lazy views.
export module gridworld;
import std;

export namespace sq
{

// ---------------------------------------------------------------- coordinates

struct Coord
{
    int x{0};
    int y{0};
    int z{0}; // 0 = ground plane, + up, - down

    friend constexpr bool operator==(Coord, Coord) = default;
    friend constexpr Coord operator+(Coord a, Coord b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    friend constexpr Coord operator-(Coord a, Coord b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
};

enum class Neighborhood
{
    Four,      // N E S W, same z
    Eight,     // plus diagonals, same z
    Six,       // N E S W + up + down
    TwentySix, // the full 3x3x3 shell
};

inline constexpr std::array<Coord, 4> OFFSETS_4{{{0, -1, 0}, {1, 0, 0}, {0, 1, 0}, {-1, 0, 0}}};
inline constexpr std::array<Coord, 8> OFFSETS_8{
    {{0, -1, 0}, {1, -1, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}, {-1, 1, 0}, {-1, 0, 0}, {-1, -1, 0}}};
inline constexpr std::array<Coord, 6> OFFSETS_6{
    {{0, -1, 0}, {1, 0, 0}, {0, 1, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}}};

constexpr std::array<Coord, 26> makeOffsets26()
{
    std::array<Coord, 26> a{};
    std::size_t i = 0;
    for (int dz = -1; dz <= 1; ++dz)
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx)
                if (dx || dy || dz)
                    a[i++] = {dx, dy, dz};
    return a;
}
inline constexpr std::array<Coord, 26> OFFSETS_26 = makeOffsets26();

constexpr std::span<const Coord> offsets(Neighborhood n) noexcept
{
    switch (n)
    {
    case Neighborhood::Four:
        return OFFSETS_4;
    case Neighborhood::Eight:
        return OFFSETS_8;
    case Neighborhood::Six:
        return OFFSETS_6;
    case Neighborhood::TwentySix:
        return OFFSETS_26;
    }
    return OFFSETS_8;
}

// ---------------------------------------------------------------------- grid

// Dense 3D array of T, x fastest, then y, then z (so one z-level is contiguous).
// z runs zMin .. zMin+depth-1. Fixed size: it never reallocates, so pointers and
// references into it stay valid for the life of the grid.
template <class T> class Grid3
{
    static_assert(!std::is_same_v<T, bool>, "use std::uint8_t; vector<bool> hands out proxies, not references");

    int m_w{0};
    int m_h{0};
    int m_zMin{0};
    int m_d{0};
    std::vector<T> m_cells;

    constexpr std::size_t index(Coord c) const noexcept
    {
        return (static_cast<std::size_t>(c.z - m_zMin) * static_cast<std::size_t>(m_h) + static_cast<std::size_t>(c.y)) *
                   static_cast<std::size_t>(m_w) +
               static_cast<std::size_t>(c.x);
    }

  public:
    Grid3() = default;
    Grid3(int w, int h, int zMin, int depth, const T &fill = T{})
        : m_w(w), m_h(h), m_zMin(zMin), m_d(depth),
          m_cells(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * static_cast<std::size_t>(depth), fill) {}

    int width() const noexcept { return m_w; }
    int height() const noexcept { return m_h; }
    int zMin() const noexcept { return m_zMin; }
    int zMax() const noexcept { return m_zMin + m_d - 1; } // inclusive
    int depth() const noexcept { return m_d; }

    constexpr bool inBounds(Coord c) const noexcept
    {
        return c.x >= 0 && c.y >= 0 && c.x < m_w && c.y < m_h && c.z >= m_zMin && c.z < m_zMin + m_d;
    }

    // Checked: nullptr when out of bounds. Use this from gameplay code.
    T *get(Coord c) noexcept { return inBounds(c) ? &m_cells[index(c)] : nullptr; }
    const T *get(Coord c) const noexcept { return inBounds(c) ? &m_cells[index(c)] : nullptr; }

    // Unchecked (aborts in debug builds). Use from loops that already checked bounds.
    T &at(Coord c) noexcept
    {
#ifndef NDEBUG
        if (!inBounds(c))
            std::abort();
#endif
        return m_cells[index(c)];
    }
    const T &at(Coord c) const noexcept
    {
#ifndef NDEBUG
        if (!inBounds(c))
            std::abort();
#endif
        return m_cells[index(c)];
    }

    // One whole z-level, row-major (y * width + x). Empty span if z is out of range.
    std::span<T> level(int z) noexcept
    {
        if (z < m_zMin || z >= m_zMin + m_d)
            return {};
        return std::span<T>(m_cells).subspan(index({0, 0, z}), static_cast<std::size_t>(m_w) * static_cast<std::size_t>(m_h));
    }
    std::span<const T> level(int z) const noexcept
    {
        if (z < m_zMin || z >= m_zMin + m_d)
            return {};
        return std::span<const T>(m_cells).subspan(index({0, 0, z}),
                                                   static_cast<std::size_t>(m_w) * static_cast<std::size_t>(m_h));
    }
};

// -------------------------------------------------------------------- terrain

enum class TileFlag : std::uint16_t
{
    None = 0,
    // from the tile definition
    Blocks = 1u << 0, // solid: cannot be entered
    Opaque = 1u << 1, // blocks line of sight
    Liquid = 1u << 2,
    Hazard = 1u << 3,
    Floor = 1u << 4, // has a walkable surface: you can stand in this cell
    Climb = 1u << 5, // stairs / ladder: you can move up/down from here
    // runtime, per tile instance (survive setTile)
    Seen = 1u << 8, // fog of war: has been revealed
};
constexpr TileFlag operator|(TileFlag a, TileFlag b) noexcept
{
    return static_cast<TileFlag>(std::to_underlying(a) | std::to_underlying(b));
}
constexpr TileFlag operator&(TileFlag a, TileFlag b) noexcept
{
    return static_cast<TileFlag>(std::to_underlying(a) & std::to_underlying(b));
}
constexpr TileFlag operator~(TileFlag a) noexcept { return static_cast<TileFlag>(~std::to_underlying(a)); }
constexpr TileFlag &operator|=(TileFlag &a, TileFlag b) noexcept { return a = a | b; }
constexpr TileFlag &operator&=(TileFlag &a, TileFlag b) noexcept { return a = a & b; }
constexpr bool hasFlag(TileFlag set, TileFlag f) noexcept { return (set & f) == f; }  // all of f
constexpr bool anyFlag(TileFlag set, TileFlag f) noexcept { return (set & f) != TileFlag::None; }
inline constexpr TileFlag RUNTIME_FLAGS = TileFlag::Seen;

using TileId = std::uint16_t;
inline constexpr TileId NO_TILE = 0; // empty space ("air")

// Where a picture lives in the game's texture atlas, in pixels. gridworld only carries it: loading
// textures and drawing them is the renderer's job. `atlas` is an index into your own table of atlases.
struct TextureRegion
{
    std::uint16_t atlas{0};
    std::uint16_t x{0};
    std::uint16_t y{0};
    std::uint16_t w{0};
    std::uint16_t h{0};

    friend constexpr bool operator==(const TextureRegion &, const TextureRegion &) = default;
};

// What a tile kind or an entity looks like. Always a character (the terminal view, the map files
// and the inspector use it); optionally also a texture region for a graphical renderer.
//
//   Glyph g = '@';                                              // a plain character
//   Glyph t = Glyph::textured('@', {.atlas = 0, .x = 16, .y = 0, .w = 16, .h = 16});
//   t.ch()      '@'     the character, always there
//   t.region()  the texture region, or nothing for a plain character
//
// A character converts to a Glyph, so code that passes 'k' keeps working.
class Glyph
{
    char m_ch{'?'};
    std::optional<TextureRegion> m_region{};

  public:
    constexpr Glyph() = default;
    constexpr Glyph(char c) noexcept : m_ch(c) {}
    static constexpr Glyph textured(char standIn, TextureRegion region) noexcept
    {
        Glyph g(standIn);
        g.m_region = region;
        return g;
    }

    constexpr char ch() const noexcept { return m_ch; }
    constexpr bool isTextured() const noexcept { return m_region.has_value(); }
    constexpr const std::optional<TextureRegion> &region() const noexcept { return m_region; }

    friend constexpr bool operator==(const Glyph &, const Glyph &) = default;
};

struct TileDef
{
    std::string name;
    Glyph glyph{' '};
    TileFlag flags{TileFlag::None};
};

// Shared per-kind data. A Cell holds an index into this, so "what is this?" is a
// table lookup and never a per-tile allocation.
class TileSet
{
    std::vector<TileDef> m_defs;

  public:
    TileSet() { m_defs.push_back({"air", ' ', TileFlag::None}); } // id 0 == NO_TILE
    TileId add(TileDef d)
    {
        m_defs.push_back(std::move(d));
        return static_cast<TileId>(m_defs.size() - 1);
    }
    const TileDef &operator[](TileId id) const { return m_defs[id]; }
    std::size_t size() const { return m_defs.size(); }
};

// Everything the map knows about one tile, 8 bytes.
//   flags : starts as the definition's flags and can then diverge per tile
//           (open a door -> clear Blocks on THAT cell only; set Seen when revealed).
//   state : small free-for-all for the game (door open/closed, hp, variant...).
//   light : 0..255.
struct Cell
{
    TileId tile{NO_TILE};
    TileFlag flags{TileFlag::None};
    std::uint16_t state{0};
    std::uint8_t light{0};
};
static_assert(sizeof(Cell) == 8);

// ------------------------------------------------------- triggers, anchors, edges
//
// A tile can carry triggers: small pieces of DATA that say "something happens here". gridworld
// never runs your game code; a trigger either relocates the entity inside this map (a Link) or
// becomes an event the game reads with World::takeEvents().
//
//   Link   to an anchor (a named spot) in the SAME map: stairs, ladders, doors, teleporters.
//   Exit   to an anchor in ANOTHER map: gridworld only reports it; the realm module carries it out.
//   Named  anything else (a pressure plate, a trap): the game decides what the name means.
//
// Triggers fire when an entity WALKS onto (Enter) or off (Leave) the tile with World::move, or
// when it uses the tile (Use, see World::use). Being placed by moveTo or spawn, or arriving through
// a Link or Exit, fires nothing, so links can never loop.
enum class TriggerKind : std::uint8_t
{
    Named,
    Link,
    Exit
};
enum class TriggerWhen : std::uint8_t
{
    Enter,
    Leave,
    Use
};
// Which edge of the map an entity walked off: West is x < 0, East is x >= width, North is y < 0, South is y >= height.
enum class Side : std::uint8_t
{
    West,
    East,
    North,
    South
};

constexpr std::string_view name(TriggerKind k) noexcept
{
    return k == TriggerKind::Link ? "link" : k == TriggerKind::Exit ? "exit" : "named";
}
constexpr std::string_view name(TriggerWhen w) noexcept
{
    return w == TriggerWhen::Leave ? "leave" : w == TriggerWhen::Use ? "use" : "enter";
}
constexpr std::string_view name(Side s) noexcept
{
    return s == Side::West ? "west" : s == Side::East ? "east" : s == Side::North ? "north" : "south";
}

struct Trigger
{
    TriggerKind kind{TriggerKind::Named};
    TriggerWhen when{TriggerWhen::Enter};
    std::string name{};  // Link: the anchor to go to. Exit: the anchor in the other map. Named: what the game calls it.
    std::string map{};  // Exit only: the other map's name (usually its file name)
    Coord at{};         // the tile it is on (set by TileMap::addTrigger)
};

// Where an entity ends up when it walks off the edge of a map.
struct EdgeExit
{
    std::string map;
    std::string anchor;
};

// A stack of z-levels of Cells. Out of bounds counts as solid, so callers never
// need a special case at the edges (including above the top and below the bottom).
class TileMap
{
    TileSet m_set;
    Grid3<Cell> m_cells;
    std::map<std::string, Coord, std::less<>> m_anchors;
    std::multimap<std::size_t, Trigger> m_triggers; // by tile; same tile keeps insertion order
    std::array<std::optional<EdgeExit>, 4> m_edges;

    std::size_t triggerKey(Coord c) const noexcept
    {
        return (static_cast<std::size_t>(c.z - zMin()) * static_cast<std::size_t>(height()) + static_cast<std::size_t>(c.y)) *
                   static_cast<std::size_t>(width()) +
               static_cast<std::size_t>(c.x);
    }

    static int &axis(Coord &c, int k) noexcept { return k == 0 ? c.x : k == 1 ? c.y : c.z; }

    // Can the line get from p to p + one step on each of the n listed axes? The steps may be
    // taken in any order and one clear order is enough. A step is not clear if it crosses the
    // floor of a non-stairs cell, or (unless `last`) lands in an opaque cell before the final one.
    bool routeClear(Coord p, int *axes, int n, const int d[3], bool last) const noexcept
    {
        do
        {
            Coord cur = p;
            bool ok = true;
            for (int i = 0; i < n && ok; ++i)
            {
                const int k = axes[i];
                const int dir = d[k] < 0 ? -1 : 1;
                Coord next = cur;
                axis(next, k) += dir;
                if (k == 2)
                {
                    const TileFlag upper = flags(dir > 0 ? next : cur); // the cell whose floor we cross
                    if (hasFlag(upper, TileFlag::Floor) && !hasFlag(upper, TileFlag::Climb))
                        ok = false;
                }
                if (ok && !last && i + 1 < n && opaque(next))
                    ok = false;
                cur = next;
            }
            if (ok)
                return true;
        } while (std::next_permutation(axes, axes + n));
        return false;
    }

  public:
    // z runs zMin..zMax inclusive; e.g. TileMap(10, 6, -2, 3) has 2 levels below ground, ground, 3 above.
    TileMap(int w, int h, int zMin, int zMax) : m_cells(w, h, zMin, zMax - zMin + 1) {}

    int width() const noexcept { return m_cells.width(); }
    int height() const noexcept { return m_cells.height(); }
    int zMin() const noexcept { return m_cells.zMin(); }
    int zMax() const noexcept { return m_cells.zMax(); }
    int depth() const noexcept { return m_cells.depth(); }
    bool inBounds(Coord c) const noexcept { return m_cells.inBounds(c); }

    TileSet &tiles() noexcept { return m_set; }
    const TileSet &tiles() const noexcept { return m_set; }

    // --- anchors, triggers, edges ---------------------------------------
    // Anchors are named spots ("cellar_stairs"). Links and exits refer to them by name, so nobody
    // has to line up coordinates by hand.

    // Names (or replaces) an anchor. False if c is outside the map.
    bool setAnchor(std::string name, Coord c)
    {
        if (!inBounds(c))
            return false;
        m_anchors.insert_or_assign(std::move(name), c);
        return true;
    }
    std::optional<Coord> anchor(std::string_view name) const
    {
        const auto it = m_anchors.find(name);
        return it == m_anchors.end() ? std::nullopt : std::optional<Coord>(it->second);
    }
    const std::map<std::string, Coord, std::less<>> &anchors() const noexcept { return m_anchors; }

    // Puts a trigger on a tile (a tile may have several). False if the tile is outside the map.
    bool addTrigger(Coord at, Trigger t)
    {
        if (!inBounds(at))
            return false;
        t.at = at;
        m_triggers.emplace(triggerKey(at), std::move(t));
        return true;
    }
    // The triggers on one tile, in the order they were added. Empty if there are none.
    auto triggersAt(Coord c) const
    {
        if (!inBounds(c))
            return std::views::values(std::ranges::subrange(m_triggers.end(), m_triggers.end()));
        const auto [lo, hi] = m_triggers.equal_range(triggerKey(c));
        return std::views::values(std::ranges::subrange(lo, hi));
    }
    // Every trigger in the map, grouped by tile.
    auto triggers() const { return std::views::values(std::ranges::subrange(m_triggers.begin(), m_triggers.end())); }
    std::size_t triggerCount() const noexcept { return m_triggers.size(); }
    // Removes every trigger from one tile.
    void clearTriggers(Coord c)
    {
        if (inBounds(c))
            m_triggers.erase(triggerKey(c));
    }

    // What lies beyond an edge of the map; walking off that side reports an Exit event.
    void setEdge(Side side, EdgeExit exit) { m_edges[static_cast<std::size_t>(side)] = std::move(exit); }
    void clearEdge(Side side) { m_edges[static_cast<std::size_t>(side)].reset(); }
    const EdgeExit *edge(Side side) const noexcept
    {
        const auto &e = m_edges[static_cast<std::size_t>(side)];
        return e ? &*e : nullptr;
    }

    // --- editing --------------------------------------------------------

    // Sets the tile and resets its flags to the definition's. Runtime flags (Seen) are kept.
    void setTile(Coord c, TileId id)
    {
        if (Cell *p = m_cells.get(c))
        {
            p->tile = id;
            p->flags = (p->flags & RUNTIME_FLAGS) | m_set[id].flags;
        }
    }
    void fillLevel(int z, TileId id)
    {
        for (int y = 0; y < height(); ++y)
            for (int x = 0; x < width(); ++x)
                setTile({x, y, z}, id);
    }

    // --- raw cell access (for per-tile properties) ----------------------

    Cell *get(Coord c) noexcept { return m_cells.get(c); }
    const Cell *get(Coord c) const noexcept { return m_cells.get(c); }
    Cell &at(Coord c) noexcept { return m_cells.at(c); }
    const Cell &at(Coord c) const noexcept { return m_cells.at(c); }
    std::span<const Cell> level(int z) const noexcept { return m_cells.level(z); }

    // --- queries --------------------------------------------------------

    TileId tileId(Coord c) const noexcept
    {
        const Cell *p = m_cells.get(c);
        return p ? p->tile : NO_TILE;
    }
    const TileDef &terrain(Coord c) const { return m_set[tileId(c)]; }

    TileFlag flags(Coord c) const noexcept
    {
        const Cell *p = m_cells.get(c);
        return p ? p->flags : (TileFlag::Blocks | TileFlag::Opaque);
    }
    bool blocked(Coord c) const noexcept { return hasFlag(flags(c), TileFlag::Blocks); }
    bool opaque(Coord c) const noexcept { return hasFlag(flags(c), TileFlag::Opaque); }
    bool seen(Coord c) const noexcept { return hasFlag(flags(c), TileFlag::Seen); }

    // Can something stand in this cell? It must be enterable, and either the cell
    // has its own floor/stairs, or the cell below is solid ground.
    bool standable(Coord c) const noexcept
    {
        if (blocked(c))
            return false;
        return anyFlag(flags(c), TileFlag::Floor | TileFlag::Climb) || blocked(c + Coord{0, 0, -1});
    }

    // Can someone standing in `from` see the tile `to`?
    //   - The line runs cell by cell between the two cell centers.
    //   - An Opaque cell in between blocks it. `to` itself may be opaque: you see the wall.
    //   - A floor is the bottom of its cell, so it blocks sight between that cell and the one
    //     below it, unless the cell is stairs/ladder (Climb).
    //   - A line that passes exactly through a corner gets past if either of the two cells it
    //     grazes is open; it is stopped only by a diagonal squeeze between two opaque cells.
    //     The last step into `to` ignores the cells it grazes, so room corners stay visible.
    //   - Out of bounds is never visible.
    bool canSee(Coord from, Coord to) const noexcept
    {
        if (!inBounds(from) || !inBounds(to))
            return false;

        const int d[3] = {to.x - from.x, to.y - from.y, to.z - from.z};
        const int a[3] = {d[0] < 0 ? -d[0] : d[0], d[1] < 0 ? -d[1] : d[1], d[2] < 0 ? -d[2] : d[2]};

        int left = a[0] + a[1] + a[2]; // cell boundaries still to cross
        int done[3] = {0, 0, 0};       // boundaries crossed so far on each axis
        Coord p = from;
        while (left > 0)
        {
            // The next boundary on axis k is hit at t = (2*done[k] + 1) / (2*a[k]).
            // Find the earliest (compared by cross-multiplying, so no division)...
            int first = -1;
            for (int k = 0; k < 3; ++k)
                if (a[k] > 0 && done[k] < a[k] &&
                    (first < 0 || (2 * done[k] + 1) * a[first] < (2 * done[first] + 1) * a[k]))
                    first = k;
            // ...and every axis that reaches its boundary at that same moment (a corner).
            int axes[3];
            int n = 0;
            for (int k = 0; k < 3; ++k)
                if (a[k] > 0 && done[k] < a[k] && (2 * done[k] + 1) * a[first] == (2 * done[first] + 1) * a[k])
                    axes[n++] = k;

            Coord q = p;
            for (int i = 0; i < n; ++i)
            {
                axis(q, axes[i]) += d[axes[i]] < 0 ? -1 : 1;
                ++done[axes[i]];
            }
            left -= n;
            const bool last = (left == 0);

            if (!routeClear(p, axes, n, d, last))
                return false;
            if (!last && opaque(q))
                return false;
            p = q;
        }
        return true;
    }
};

// ------------------------------------------------------------------- entities

// Generational handle: cheap to copy/store, and detects use-after-despawn.
inline constexpr std::uint32_t NO_INDEX = std::numeric_limits<std::uint32_t>::max();
struct EntityId
{
    std::uint32_t index{NO_INDEX};
    std::uint32_t gen{0};

    friend constexpr bool operator==(EntityId, EntityId) = default;
    explicit constexpr operator bool() const noexcept { return index != NO_INDEX; }
};
inline constexpr EntityId NO_ENTITY{};

// What World::move / use / exitTo hand the game, through World::takeEvents().
struct TriggerEvent
{
    EntityId who;
    Trigger trigger; // for an edge, `at` is the tile the entity left from
};

class World;

// What the grid itself knows about a thing standing on it. Everything else about an
// entity (hunger, a mind, hit points, "is edible"...) is a component you define yourself.
class Entity
{
    friend class World;
    EntityId m_id;
    std::string m_name;
    Glyph m_glyph;
    int m_priority{0}; // which entity is drawn when several share a tile: highest wins
    Coord m_pos;      // the tile it stands on; for a carried entity, its carrier's tile
    EntityId m_next;  // intrusive list link: next entity in the same container (a tile or a carrier)
    EntityId m_carrier; // who is carrying it; NO_ENTITY if it stands on a tile
    EntityId m_held;    // first entity it is carrying (a list, linked through m_next)

  public:
    EntityId id() const noexcept { return m_id; }
    const std::string &name() const noexcept { return m_name; }
    const Glyph &glyph() const noexcept { return m_glyph; }
    int priority() const noexcept { return m_priority; }
    Coord pos() const noexcept { return m_pos; } // a carried entity reports its carrier's position
    bool carried() const noexcept { return static_cast<bool>(m_carrier); }
    EntityId carrier() const noexcept { return m_carrier; }
    EntityId next() const noexcept { return m_next; } // next in the same tile or inventory; see World
};

// ----------------------------------------------------------------- components
//
// A component is any struct you write. You never register it: the first world.add<T>(...)
// is enough, and gridworld never needs to know the type.
//
//     struct Hunger { int level = 0; };
//     world.add<Hunger>(cat, {.level = 3});          // attach (or replace)
//     if (Hunger* h = world.get<Hunger>(cat)) ...    // nullptr if the entity has none
//     world.each<Hunger>([](EntityId id, Hunger& h) { ... });   // a system
//
// A pointer from get() stays valid until that component is removed or its entity despawns.
// Despawning an entity removes all its components.

namespace detail
{
inline std::size_t nextComponentIndex()
{
    static std::size_t n = 0;
    return n++;
}
template <class T> std::size_t componentIndex()
{
    static const std::size_t i = nextComponentIndex();
    return i;
}

class StoreBase
{
  public:
    virtual ~StoreBase() = default;
    virtual void erase(std::uint32_t index) noexcept = 0;
};

// One component type's values, indexed by entity slot. A deque, so a pointer to a value
// survives later adds (growth never moves existing elements).
template <class T> class Store final : public StoreBase
{
    struct Entry
    {
        std::uint32_t gen{0};
        std::optional<T> value;
    };
    std::deque<Entry> m_entries;

  public:
    T *get(EntityId id) noexcept
    {
        if (id.index >= m_entries.size())
            return nullptr;
        Entry &e = m_entries[id.index];
        return (e.value && e.gen == id.gen) ? &*e.value : nullptr;
    }
    const T *get(EntityId id) const noexcept
    {
        if (id.index >= m_entries.size())
            return nullptr;
        const Entry &e = m_entries[id.index];
        return (e.value && e.gen == id.gen) ? &*e.value : nullptr;
    }
    T *set(EntityId id, T value)
    {
        if (id.index >= m_entries.size())
            m_entries.resize(static_cast<std::size_t>(id.index) + 1);
        Entry &e = m_entries[id.index];
        e.gen = id.gen;
        e.value.emplace(std::move(value));
        return &*e.value;
    }
    bool remove(EntityId id) noexcept
    {
        if (!get(id))
            return false;
        m_entries[id.index].value.reset();
        return true;
    }
    void erase(std::uint32_t index) noexcept override
    {
        if (index < m_entries.size())
            m_entries[index].value.reset();
    }

    // Visits every stored value. Re-reads the size each step, so the callback may add components.
    template <class F> void forEachEntry(F &&f)
    {
        for (std::size_t i = 0; i < m_entries.size(); ++i)
            if (m_entries[i].value)
                f(EntityId{static_cast<std::uint32_t>(i), m_entries[i].gen}, *m_entries[i].value);
    }
    template <class F> void forEachEntry(F &&f) const
    {
        for (std::size_t i = 0; i < m_entries.size(); ++i)
            if (m_entries[i].value)
                f(EntityId{static_cast<std::uint32_t>(i), m_entries[i].gen}, *m_entries[i].value);
    }
};
} // namespace detail

// Lazy, allocation-free walk of the entities on one tile. A real forward range:
// it composes with std::views (filter, transform, ...) and range-for.
template <bool Const> class BasicEntityRange : public std::ranges::view_interface<BasicEntityRange<Const>>
{
    using W = std::conditional_t<Const, const World, World>;
    using E = std::conditional_t<Const, const Entity, Entity>;

    W *m_w{nullptr};
    EntityId m_head;

  public:
    class iterator
    {
        W *m_w{nullptr};
        EntityId m_cur;

      public:
        using value_type = Entity;
        using difference_type = std::ptrdiff_t;
        using iterator_concept = std::forward_iterator_tag;

        iterator() = default;
        iterator(W *w, EntityId id) : m_w(w), m_cur(id) {}

        E &operator*() const { return *m_w->find(m_cur); }
        iterator &operator++()
        {
            m_cur = m_w->find(m_cur)->next();
            return *this;
        }
        iterator operator++(int)
        {
            auto t = *this;
            ++*this;
            return t;
        }
        friend bool operator==(const iterator &a, const iterator &b) { return a.m_cur == b.m_cur; }
    };

    BasicEntityRange() = default;
    BasicEntityRange(W *w, EntityId head) : m_w(w), m_head(head) {}

    iterator begin() const { return iterator(m_w, m_head); }
    iterator end() const { return iterator(m_w, NO_ENTITY); }
};

// "Ask a tile." A (world, coord) pair; cheap to create, copy and throw away.
// Const world -> read-only answers; mutable world -> you can edit the cell and entities.
template <bool Const> class BasicTileRef
{
    using W = std::conditional_t<Const, const World, World>;

    template <bool> friend class BasicTileRef;

    W *m_w;
    Coord m_pos;

  public:
    BasicTileRef(W *w, Coord p) : m_w(w), m_pos(p) {}

    // A TileRef can be used wherever a ConstTileRef is expected, so a callback that only
    // reads (taking ConstTileRef) works on both const and non-const worlds.
    template <bool O>
        requires(Const && !O)
    BasicTileRef(const BasicTileRef<O> &o) : m_w(o.m_w), m_pos(o.m_pos) {}

    Coord pos() const { return m_pos; }
    bool valid() const { return m_w->map().inBounds(m_pos); }

    // the cell itself (precondition: valid()). Const ref from a const world.
    auto &cell() const { return m_w->map().at(m_pos); }

    // terrain & properties
    TileId tileId() const { return m_w->map().tileId(m_pos); }
    const TileDef &terrain() const { return m_w->map().terrain(m_pos); }
    TileFlag flags() const { return m_w->map().flags(m_pos); }
    bool has(TileFlag f) const { return hasFlag(flags(), f); }
    bool blocked() const { return m_w->map().blocked(m_pos); }
    bool standable() const { return m_w->map().standable(m_pos); }
    bool seen() const { return m_w->map().seen(m_pos); }
    int light() const { return valid() ? cell().light : 0; }

    // contents
    BasicEntityRange<Const> entities() const { return m_w->entitiesAt(m_pos); }

    // Only the entities here that have a T component:  for (const Entity& e : tile.with<Edible>())
    template <class T> auto with() const
    {
        W *w = m_w;
        return entities() | std::views::filter([w](const Entity &e) { return w->template has<T>(e); });
    }

    // The entity that would be drawn here (highest priority; newest wins a tie), or nullptr.
    auto *top() const
    {
        auto range = entities();
        std::remove_reference_t<decltype(*range.begin())> *best = nullptr;
        for (auto &e : range)
            if (!best || e.priority() > best->priority())
                best = &e;
        return best;
    }
    bool empty() const { return entities().begin() == entities().end(); }
};

using TileRef = BasicTileRef<false>;
using ConstTileRef = BasicTileRef<true>;

// ---------------------------------------------------------------------- world

class World
{
    struct Slot
    {
        Entity e;
        std::uint32_t gen{1};
        bool alive{false};
    };

    TileMap m_map;
    Grid3<EntityId> m_heads;  // per tile: first entity standing there (intrusive list); same shape as the map
    std::deque<Slot> m_slots; // deque: spawning never moves existing entities
    std::vector<std::uint32_t> m_free;
    std::vector<TriggerEvent> m_events; // triggers the game has not read yet
    std::size_t m_alive{0};
    std::vector<std::unique_ptr<detail::StoreBase>> m_stores; // one per component type used, found by type

    // --- triggers (private) -------------------------------------------------

    std::vector<Trigger> triggerCopies(Coord at, TriggerWhen when) const
    {
        std::vector<Trigger> out;
        for (const Trigger &t : m_map.triggersAt(at))
            if (t.when == when)
                out.push_back(t);
        return out;
    }

    // Does one trigger's work. True if it moved the entity (a Link).
    bool run(EntityId id, const Trigger &t)
    {
        if (t.kind == TriggerKind::Link)
        {
            const auto where = m_map.anchor(t.name);
            return where && moveTo(id, *where);
        }
        m_events.push_back({id, t});
        return false;
    }

    // Runs the triggers of one kind of moment on a tile. True if the entity was relocated.
    bool fire(EntityId id, Coord at, TriggerWhen when)
    {
        for (const Trigger &t : triggerCopies(at, when))
            if (run(id, t))
                return true;
        return false;
    }

    bool walkOffEdge(EntityId id, Coord from, Coord to)
    {
        const bool outX = to.x < 0 || to.x >= m_map.width();
        const bool outY = to.y < 0 || to.y >= m_map.height();
        if (outX == outY) // outside in both directions (a corner) or only in z: no edge to cross
            return false;
        const Side side = outX ? (to.x < 0 ? Side::West : Side::East) : (to.y < 0 ? Side::North : Side::South);
        const EdgeExit *edge = m_map.edge(side);
        if (!edge)
            return false;
        m_events.push_back({id, {TriggerKind::Exit, TriggerWhen::Enter, edge->anchor, edge->map, from}});
        return true;
    }

    std::optional<Coord> nearestClimb(Coord from, int dz) const
    {
        constexpr int RADIUS = 8;
        const int z = from.z + dz;
        std::optional<Coord> best;
        int bestDistance = std::numeric_limits<int>::max();
        for (int y = from.y - RADIUS; y <= from.y + RADIUS; ++y)
            for (int x = from.x - RADIUS; x <= from.x + RADIUS; ++x)
            {
                const Coord c{x, y, z};
                if (!m_map.inBounds(c) || m_map.blocked(c) || !hasFlag(m_map.flags(c), TileFlag::Climb))
                    continue;
                const int d = (x - from.x) * (x - from.x) + (y - from.y) * (y - from.y);
                if (d < bestDistance)
                {
                    bestDistance = d;
                    best = c;
                }
            }
        return best;
    }

    bool climb(EntityId id, Coord from, int dz)
    {
        if (!hasFlag(m_map.flags(from), TileFlag::Climb))
            return false;
        // 1. a link on this tile that goes the way we want
        for (const Trigger &t : triggerCopies(from, TriggerWhen::Use))
        {
            if (t.kind != TriggerKind::Link)
                continue;
            const auto where = m_map.anchor(t.name);
            if (where && (where->z - from.z > 0) == (dz > 0) && where->z != from.z)
                return moveTo(id, *where);
        }
        // 2. straight up or down
        const Coord straight = from + Coord{0, 0, dz};
        if (m_map.inBounds(straight) && !m_map.blocked(straight))
            return moveTo(id, straight);
        // 3. the stairs on the other level
        if (const auto other = nearestClimb(from, dz))
            return moveTo(id, *other);
        return false;
    }

    template <class T> detail::Store<T> *store() noexcept
    {
        const std::size_t i = detail::componentIndex<T>();
        return i < m_stores.size() && m_stores[i] ? static_cast<detail::Store<T> *>(m_stores[i].get()) : nullptr;
    }
    template <class T> const detail::Store<T> *store() const noexcept
    {
        const std::size_t i = detail::componentIndex<T>();
        return i < m_stores.size() && m_stores[i] ? static_cast<const detail::Store<T> *>(m_stores[i].get()) : nullptr;
    }
    template <class T> detail::Store<T> &storeFor()
    {
        const std::size_t i = detail::componentIndex<T>();
        if (i >= m_stores.size())
            m_stores.resize(i + 1);
        if (!m_stores[i])
            m_stores[i] = std::make_unique<detail::Store<T>>();
        return *static_cast<detail::Store<T> *>(m_stores[i].get());
    }

    // `Self` is World or const World, so one body serves both const and mutable each().
    template <class Self, class A, class... Rest, class F> static void eachImpl(Self &self, F &f)
    {
        auto *first = self.template store<A>();
        if (!first)
            return;
        first->forEachEntry([&](EntityId id, auto &a) {
            if (!(self.template has<Rest>(id) && ...)) // entities missing any of the others are skipped
                return;
            f(id, a, *self.template get<Rest>(id)...);
        });
    }

    void link(Entity &e)
    {
        EntityId &head = m_heads.at(e.m_pos);
        e.m_next = head;
        head = e.m_id;
    }
    // Removes e from whichever list it is in: its tile's, or its carrier's inventory.
    void unlink(Entity &e)
    {
        EntityId *p = e.m_carrier ? &m_slots[e.m_carrier.index].e.m_held : &m_heads.at(e.m_pos);
        while (*p != e.m_id)
            p = &m_slots[p->index].e.m_next;
        *p = e.m_next;
        e.m_next = NO_ENTITY;
    }

    // Moves everything `holder` carries (and what that carries...) to holder's position.
    void syncHeld(const Entity &holder)
    {
        for (EntityId id = holder.m_held; id; id = m_slots[id.index].e.m_next)
        {
            Entity &h = m_slots[id.index].e;
            h.m_pos = holder.m_pos;
            syncHeld(h);
        }
    }

    template <class Self, class F> static void boxImpl(Self &s, Coord c, Coord half, F &f)
    {
        for (int z = c.z - half.z; z <= c.z + half.z; ++z)
            for (int y = c.y - half.y; y <= c.y + half.y; ++y)
                for (int x = c.x - half.x; x <= c.x + half.x; ++x)
                    if (s.m_map.inBounds({x, y, z}))
                        f(s.at({x, y, z}));
    }

  public:
    explicit World(TileMap map)
        : m_map(std::move(map)), m_heads(m_map.width(), m_map.height(), m_map.zMin(), m_map.depth(), NO_ENTITY) {}

    TileMap &map() noexcept { return m_map; }
    const TileMap &map() const noexcept { return m_map; }

    // --- entity lifetime ------------------------------------------------

    // Returns NO_ENTITY if pos is out of bounds. `priority` decides which entity is drawn
    // when several share a tile (highest wins).
    EntityId spawn(std::string name, Glyph glyph, Coord pos, int priority = 0)
    {
        if (!m_map.inBounds(pos))
            return NO_ENTITY;

        std::uint32_t idx;
        if (!m_free.empty())
        {
            idx = m_free.back();
            m_free.pop_back();
        }
        else
        {
            idx = static_cast<std::uint32_t>(m_slots.size());
            m_slots.emplace_back();
        }
        Slot &s = m_slots[idx];
        s.alive = true;

        Entity &e = s.e;
        e.m_id = {idx, s.gen};
        e.m_priority = priority;
        e.m_name = std::move(name);
        e.m_glyph = glyph;
        e.m_pos = pos;
        link(e);
        ++m_alive;
        return e.m_id;
    }

    bool despawn(EntityId id)
    {
        Entity *e = find(id);
        if (!e)
            return false;
        while (e->m_held) // what it was carrying is left on its tile
            drop(e->m_held);
        unlink(*e);
        for (auto &st : m_stores)
            if (st)
                st->erase(id.index);
        Slot &s = m_slots[id.index];
        s.e = Entity{};
        s.alive = false;
        ++s.gen; // old handles to this slot now fail find()
        m_free.push_back(id.index);
        --m_alive;
        return true;
    }

    std::size_t entityCount() const noexcept { return m_alive; }

    // Pointer stays valid until that entity is despawned.
    Entity *find(EntityId id) noexcept
    {
        if (id.index >= m_slots.size())
            return nullptr;
        Slot &s = m_slots[id.index];
        return (s.alive && s.gen == id.gen) ? &s.e : nullptr;
    }
    const Entity *find(EntityId id) const noexcept
    {
        if (id.index >= m_slots.size())
            return nullptr;
        const Slot &s = m_slots[id.index];
        return (s.alive && s.gen == id.gen) ? &s.e : nullptr;
    }

    // Visits every living entity.
    template <class F> void forEachEntity(F &&f)
    {
        for (std::size_t i = 0; i < m_slots.size(); ++i)
            if (m_slots[i].alive)
                f(m_slots[i].e);
    }
    template <class F> void forEachEntity(F &&f) const
    {
        for (std::size_t i = 0; i < m_slots.size(); ++i)
            if (m_slots[i].alive)
                f(m_slots[i].e);
    }

    // --- components -----------------------------------------------------

    // Attach a T to the entity (replacing any it already has). Returns a pointer to it,
    // or nullptr if the entity does not exist.
    template <class T> T *add(EntityId id, T value = T{})
    {
        if (!find(id))
            return nullptr;
        return storeFor<T>().set(id, std::move(value));
    }
    // nullptr if the entity has no T (or is gone).
    template <class T> T *get(EntityId id) noexcept
    {
        auto *s = store<T>();
        return s ? s->get(id) : nullptr;
    }
    template <class T> const T *get(EntityId id) const noexcept
    {
        auto *s = store<T>();
        return s ? s->get(id) : nullptr;
    }
    template <class T> T *get(const Entity &e) noexcept { return get<T>(e.id()); }
    template <class T> const T *get(const Entity &e) const noexcept { return get<T>(e.id()); }
    template <class T> bool has(EntityId id) const noexcept { return get<T>(id) != nullptr; }
    template <class T> bool has(const Entity &e) const noexcept { return get<T>(e.id()) != nullptr; }
    template <class T> bool remove(EntityId id) noexcept
    {
        auto *s = store<T>();
        return s && s->remove(id);
    }

    // A system in one call: f(EntityId, A&, B&, ...) for every entity that has all of A, B, ...
    //     world.each<Mind, Hunger>([&](EntityId id, Mind& m, Hunger& h) { ... });
    // The callback may add or remove components and despawn OTHER entities. Entities that
    // gain the first component during the call may or may not be visited.
    template <class A, class... Rest, class F> void each(F &&f) { eachImpl<World, A, Rest...>(*this, f); }
    template <class A, class... Rest, class F> void each(F &&f) const { eachImpl<const World, A, Rest...>(*this, f); }

    // --- movement -------------------------------------------------------
    // Game policy lives here and only here.

    // Raw placement: fails only for out-of-bounds or a Blocks cell. Can teleport. It fires no
    // triggers: use it to place things, and to carry out a transfer.
    bool moveTo(EntityId id, Coord to)
    {
        Entity *e = find(id);
        if (!e || e->m_carrier || !m_map.inBounds(to) || m_map.blocked(to))
            return false; // a carried entity must be dropped before it can move
        unlink(*e);
        e->m_pos = to;
        link(*e);
        syncHeld(*e); // whatever it carries goes with it
        return true;
    }

    // One step. True if the step was taken: it moved, or it crossed an edge / reached an Exit
    // (the event is waiting in takeEvents(); if nobody reads it, the entity stays where it is).
    //
    //   delta.z == 0   a walk. Fires the Leave triggers of the tile it left and the Enter triggers of
    //                  the tile it reached. Walking off a side of the map that has an edge exit reports it.
    //   delta.z != 0   a climb, only from a Climb tile. Goes where the tile's Link (when=use) says.
    //                  With no link it takes the tile directly above/below if that is open, else the
    //                  nearest Climb tile on the next level (within 8 tiles). So stairs find each other.
    bool move(EntityId id, Coord delta)
    {
        const Entity *e = find(id);
        if (!e || e->m_carrier)
            return false;
        const Coord from = e->pos();

        if (delta.z != 0)
            return climb(id, from, delta.z > 0 ? 1 : -1);

        const Coord to = from + delta;
        if (!m_map.inBounds(to))
            return walkOffEdge(id, from, to);
        if (!moveTo(id, to))
            return false;
        if (!fire(id, from, TriggerWhen::Leave))
            fire(id, to, TriggerWhen::Enter); // a Leave link moved it: it has arrived, nothing more fires
        return true;
    }

    // The entity uses the tile it stands on: fires its Use triggers. True if there were any.
    bool use(EntityId id)
    {
        const Entity *e = find(id);
        if (!e || e->m_carrier)
            return false;
        const Coord at = e->pos();
        bool any = false;
        for (const Trigger &t : triggerCopies(at, TriggerWhen::Use))
        {
            any = true;
            if (run(id, t))
                break; // it was relocated; the other triggers belonged to the tile it left
        }
        return any;
    }

    // Asks for `id` to be moved to an anchor in another map (a train pulling out, a trapdoor to a
    // dungeon). Like an Exit trigger, this only reports: the realm module carries it out.
    void exitTo(EntityId id, std::string map, std::string anchor)
    {
        const Entity *e = find(id);
        if (!e)
            return;
        m_events.push_back({id, {TriggerKind::Exit, TriggerWhen::Use, std::move(anchor), std::move(map), e->pos()}});
    }

    // The triggers that have fired since the last call (named plates, exits, edges), oldest first.
    // Links never appear: they are carried out at once.
    std::vector<TriggerEvent> takeEvents() { return std::exchange(m_events, {}); }
    bool hasEvents() const noexcept { return !m_events.empty(); }

    // --- carrying -------------------------------------------------------
    // A carried entity is in its carrier's inventory, not on a tile: it is not drawn, not found
    // by tile queries, and it moves with its carrier. Components stay attached.

    // `carrier` picks up `item`. They must be on the same tile and the item must be free
    // (not carried), not the carrier itself, and not something that carries the carrier.
    bool pickUp(EntityId carrier, EntityId item)
    {
        Entity *c = find(carrier);
        Entity *it = find(item);
        if (!c || !it || carrier == item || it->m_carrier || !(it->m_pos == c->m_pos))
            return false;
        for (const Entity *x = c; x; x = x->m_carrier ? find(x->m_carrier) : nullptr)
            if (x->m_id == item)
                return false;
        unlink(*it);
        it->m_carrier = carrier;
        it->m_next = c->m_held;
        c->m_held = item;
        return true;
    }

    // Puts a carried entity on its carrier's tile. False if it was not being carried.
    bool drop(EntityId item)
    {
        Entity *it = find(item);
        if (!it || !it->m_carrier)
            return false;
        unlink(*it); // needs m_carrier to find the inventory it is in
        it->m_carrier = NO_ENTITY;
        link(*it);
        return true;
    }

    // What `carrier` is carrying, newest first. Empty if it carries nothing (or does not exist).
    BasicEntityRange<true> held(EntityId carrier) const
    {
        const Entity *e = find(carrier);
        return BasicEntityRange<true>(this, e ? e->m_held : NO_ENTITY);
    }
    BasicEntityRange<false> held(EntityId carrier)
    {
        const Entity *e = find(carrier);
        return BasicEntityRange<false>(this, e ? e->m_held : NO_ENTITY);
    }

    // --- queries --------------------------------------------------------

    TileRef at(Coord c) { return TileRef(this, c); }
    ConstTileRef at(Coord c) const { return ConstTileRef(this, c); }

    // Everything standing on c, newest first. Empty (not an error) if out of bounds.
    BasicEntityRange<true> entitiesAt(Coord c) const
    {
        const EntityId *h = m_heads.get(c);
        return BasicEntityRange<true>(this, h ? *h : NO_ENTITY);
    }
    BasicEntityRange<false> entitiesAt(Coord c)
    {
        const EntityId *h = m_heads.get(c);
        return BasicEntityRange<false>(this, h ? *h : NO_ENTITY);
    }

    // The in-bounds tiles adjacent to c, as a lazy view of TileRefs.
    auto neighbors(Coord c, Neighborhood n = Neighborhood::Eight) const
    {
        return offsets(n) | std::views::transform([c](Coord d) { return c + d; }) |
               std::views::filter([this](Coord p) { return m_map.inBounds(p); }) |
               std::views::transform([this](Coord p) { return at(p); });
    }

    // Calls f(TileRef) for every in-bounds tile in the box c +/- half (x, y, z), c included.
    // The const overload hands out ConstTileRef; the mutable one lets f edit cells.
    // No allocation; f is inlined.
    template <class F> void forEachInBox(Coord c, Coord half, F &&f) const { boxImpl(*this, c, half, f); }
    template <class F> void forEachInBox(Coord c, Coord half, F &&f) { boxImpl(*this, c, half, f); }
    template <class F> void forEachInRadius(Coord c, int r, F &&f) const { boxImpl(*this, c, {r, r, r}, f); }
    template <class F> void forEachInRadius(Coord c, int r, F &&f) { boxImpl(*this, c, {r, r, r}, f); }

    // What lies within r of the entity `id`.
    template <class F> void forEachAround(EntityId id, int r, F &&f) const
    {
        if (const Entity *e = find(id))
            boxImpl(*this, e->pos(), {r, r, r}, f);
    }
    template <class F> void forEachAround(EntityId id, int r, F &&f)
    {
        if (const Entity *e = find(id))
            boxImpl(*this, e->pos(), {r, r, r}, f);
    }

    // Like forEachAround, but only the tiles the entity can actually see (see TileMap::canSee).
    template <class F> void forEachVisible(EntityId id, int r, F &&f) const
    {
        if (const Entity *e = find(id))
        {
            const Coord eye = e->pos();
            auto visible = [&](auto t) { if (m_map.canSee(eye, t.pos())) f(t); };
            boxImpl(*this, eye, {r, r, r}, visible);
        }
    }
    template <class F> void forEachVisible(EntityId id, int r, F &&f)
    {
        if (const Entity *e = find(id))
        {
            const Coord eye = e->pos();
            auto visible = [&](auto t) { if (m_map.canSee(eye, t.pos())) f(t); };
            boxImpl(*this, eye, {r, r, r}, visible);
        }
    }

    // The common case: mark everything the entity can see within r as Seen (fog of war).
    void reveal(EntityId id, int r)
    {
        forEachVisible(id, r, [](TileRef t) { t.cell().flags |= TileFlag::Seen; });
    }
};

} // namespace sq

// Lets std::format / std::println print a Glyph as its character.
template <> struct std::formatter<sq::Glyph> : std::formatter<char>
{
    auto format(const sq::Glyph &g, std::format_context &ctx) const { return std::formatter<char>::format(g.ch(), ctx); }
};

// Lets std::format / std::println print a Coord as (x,y,z).
template <> struct std::formatter<sq::Coord>
{
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }
    auto format(sq::Coord c, std::format_context &ctx) const
    {
        return std::format_to(ctx.out(), "({},{},{})", c.x, c.y, c.z);
    }
};
