// sqgame.map: grids of storey cells, their chunks, and
// the reality bubble (docs/specs/map-model.md).
//
// Every map is a grid with one cell size. A cell is 8
// bytes: terrain and furniture by integer id, flags,
// state and light. A chunk is 16 by 16 cells on every
// level of its grid; a level that is all one cell costs
// one cell, so the never-built sky and rock cost almost
// nothing. Fields and triggers sit in sparse lists beside
// the cells, only where present.

export module sqgame.map;

import std;
import sq.data;
import sqgame.coords;
import sqgame.kinds;
import sqgame.records;

export namespace sqgame
{

/// A cell's state (note 3).
enum class CellState : std::uint8_t
{
    intact = 0,
    marked = 1,
    damaged = 2,
    broken = 3,
    burnt = 4,
};

/// One storey cell: 1 m by 1 m by one storey.
struct Cell
{
    std::uint16_t terrain = 0;
    /// 0: none
    std::uint16_t furniture = 0;
    std::uint16_t flags = 0;
    std::uint8_t state = 0;
    std::uint8_t light = 0;

    friend constexpr bool
    operator==(const Cell &, const Cell &) = default;
};

static_assert(sizeof(Cell) == 8);

/// What a cell off the map reads as: solid and unseen.
inline constexpr Cell off_map_cell{
    0,
    0,
    static_cast<std::uint16_t>(1u << 0),
    0,
    0};

/// Fire, smoke or gas in a cell (note 3).
struct FieldAt
{
    TileLocal tile;
    /// the field record's integer id
    std::uint32_t kind = 0;
    std::uint8_t intensity = 0;
    /// turns since it formed
    std::uint32_t age = 0;

    friend constexpr bool
    operator==(const FieldAt &, const FieldAt &) = default;
};

/// A trigger placed on a cell (note 3); its causes and
/// effects are its record's.
struct TriggerAt
{
    TileLocal tile;
    /// the trigger record's integer id
    std::uint32_t kind = 0;
    /// gone off since it was placed
    bool fired = false;

    friend constexpr bool
    operator==(const TriggerAt &, const TriggerAt &)
        = default;
};

/// The cells of one level of a chunk: one cell for the
/// whole level, or all 256.
class Level
{
public:
    explicit Level(Cell fill = {})
        : uniform_(fill)
    {
    }

    Level(const Level &other);
    Level &
    operator=(const Level &other);
    Level(Level &&) noexcept = default;
    Level &
    operator=(Level &&) noexcept = default;

    [[nodiscard]] Cell
    at(std::int32_t x, std::int32_t y) const noexcept
    {
        return cells_ ? (*cells_)[index(x, y)] : uniform_;
    }

    void
    set(std::int32_t x, std::int32_t y, Cell c);

    /// One cell fills it.
    [[nodiscard]] bool
    is_uniform() const noexcept
    {
        return !cells_;
    }

    /// Its one cell, when uniform.
    [[nodiscard]] Cell
    uniform() const noexcept
    {
        return uniform_;
    }

    /// Fold it back to one cell if all 256 are the same.
    void
    compact();

    /// Bytes it holds beyond itself.
    [[nodiscard]] std::size_t
    heap_bytes() const noexcept
    {
        return cells_ ? sizeof(*cells_) : 0;
    }

    friend bool
    operator==(const Level &a, const Level &b);

private:
    static constexpr std::size_t
    index(std::int32_t x, std::int32_t y) noexcept
    {
        return static_cast<std::size_t>((y << 4) | x);
    }

    Cell uniform_;
    std::unique_ptr<std::array<Cell, 256>> cells_;
};

/// 16 by 16 cells on every level of a grid.
class Chunk
{
public:
    Chunk(
        ChunkAbs where,
        std::int8_t z_min,
        std::int8_t z_max,
        Cell above,
        Cell below);

    [[nodiscard]] ChunkAbs
    where() const noexcept
    {
        return where_;
    }

    [[nodiscard]] std::int8_t
    z_min() const noexcept
    {
        return z_min_;
    }

    [[nodiscard]] std::int8_t
    z_max() const noexcept
    {
        return z_max_;
    }

    [[nodiscard]] Cell
    at(TileLocal t) const noexcept;

    void
    set(TileLocal t, Cell c);

    [[nodiscard]] const Level &
    level(std::int8_t z) const;

    [[nodiscard]] Level &
    level(std::int8_t z);

    std::vector<FieldAt> fields;
    std::vector<TriggerAt> triggers;
    /// The turn it was made, and the layout it was made
    /// from (map generation, note 5): empty for none.
    std::int64_t made = 0;
    std::string layout;

    /// Bytes it holds, itself included.
    [[nodiscard]] std::size_t
    bytes() const noexcept;

    friend bool
    operator==(const Chunk &a, const Chunk &b);

private:
    ChunkAbs where_;
    std::int8_t z_min_;
    std::int8_t z_max_;
    std::vector<Level> levels_;
};

/// surface, vessel or space (map-model.md, section 2).
enum class GridKind : std::uint8_t
{
    surface,
    vessel,
    space,
};

/// Where a grid sits in its parent: a cell of the parent
/// and a facing, one of 8 headings (section 3).
struct Placement
{
    /// 0: none
    std::uint32_t parent = 0;
    TileAbs position;
    std::uint8_t facing = 0;

    friend constexpr bool
    operator==(const Placement &, const Placement &)
        = default;
};

/// A grid at play time.
class Grid
{
public:
    Grid(
        std::uint32_t number,
        std::string record,
        GridKind kind,
        std::int64_t cell_mm,
        Edges edges,
        std::int8_t z_min,
        std::int8_t z_max,
        Cell above,
        Cell below);

    /// Its number in the game: never reused in a save.
    [[nodiscard]] std::uint32_t
    number() const noexcept
    {
        return number_;
    }

    /// Its world record's full id.
    [[nodiscard]] const std::string &
    record() const noexcept
    {
        return record_;
    }

    [[nodiscard]] GridKind
    kind() const noexcept
    {
        return kind_;
    }

    [[nodiscard]] std::int64_t
    cell_mm() const noexcept
    {
        return cell_mm_;
    }

    [[nodiscard]] const Edges &
    edges() const noexcept
    {
        return edges_;
    }

    [[nodiscard]] std::int8_t
    z_min() const noexcept
    {
        return z_min_;
    }

    [[nodiscard]] std::int8_t
    z_max() const noexcept
    {
        return z_max_;
    }

    /// What a never-built cell at level z holds.
    [[nodiscard]] Cell
    default_cell(std::int8_t z) const noexcept
    {
        return z < 0 ? below_ : above_;
    }

    /// The cell at `t`: off the map is off_map_cell; a
    /// level outside the grid's range likewise; a chunk
    /// never made is its default.
    [[nodiscard]] Cell
    at(TileAbs t) const;

    /// Set the cell at `t`, making its chunk if needed.
    /// False if `t` is off the map.
    bool
    set(TileAbs t, Cell c);

    /// The chunk at `c` (x wrapped), or null if never
    /// made.
    [[nodiscard]] const Chunk *
    chunk(ChunkAbs c) const;

    [[nodiscard]] Chunk *
    chunk(ChunkAbs c);

    /// The chunk at `c`, made of default cells if it is
    /// not there.
    Chunk &
    make_chunk(ChunkAbs c);

    /// Take a chunk read from a save.
    void
    put_chunk(std::unique_ptr<Chunk> c);

    /// Drop a chunk (it has been written).
    void
    drop_chunk(ChunkAbs c);

    /// Every chunk made, sorted by y then x.
    [[nodiscard]] std::vector<const Chunk *>
    chunks() const;

    /// Mark a chunk changed since it was last saved
    /// (set() and make_chunk() do this themselves).
    void
    touch(ChunkAbs c);

    /// The chunks changed since the last call, sorted by
    /// y then x; they count as saved from now.
    [[nodiscard]] std::vector<ChunkAbs>
    take_changed();

    Placement placement;

    /// Move by whole cells in the parent (section 3).
    void
    move(Delta d) noexcept
    {
        placement.position = placement.position + d;
    }

    /// Turn one 45-degree step: +1 clockwise, -1 back.
    void
    turn(int step) noexcept
    {
        placement.facing = static_cast<std::uint8_t>(
            (placement.facing + (step < 0 ? 7 : 1)) & 7);
    }

    /// Bytes its chunks hold.
    [[nodiscard]] std::size_t
    bytes() const noexcept;

private:
    static std::uint64_t
    key(ChunkAbs c) noexcept
    {
        return (std::uint64_t{
                    static_cast<std::uint32_t>(c.x)}
                << 32)
               | static_cast<std::uint32_t>(c.y);
    }

    std::uint32_t number_;
    std::string record_;
    GridKind kind_;
    std::int64_t cell_mm_;
    Edges edges_;
    std::int8_t z_min_;
    std::int8_t z_max_;
    Cell above_;
    Cell below_;
    std::
        unordered_map<std::uint64_t, std::unique_ptr<Chunk>>
            chunks_;
    std::unordered_set<std::uint64_t> changed_;
};

/// The tile flags of each terrain and furniture record,
/// by integer id, so a cell's flags start from them.
class TileTypes
{
public:
    [[nodiscard]] static TileTypes
    of(const Content &content);

    /// A cell of terrain `t` and furniture `f`, its flags
    /// from both records.
    [[nodiscard]] Cell
    cell(std::uint16_t t, std::uint16_t f = 0) const;

    /// A terrain's integer id by full id (0: none).
    [[nodiscard]] std::uint16_t
    terrain(std::string_view id) const;

    [[nodiscard]] std::uint16_t
    furniture(std::string_view id) const;

private:
    const Content *content_ = nullptr;
    std::vector<std::uint16_t> terrain_flags_;
    std::vector<std::uint16_t> furniture_flags_;
};

/// The open volume of a cell of terrain `t`, in whole
/// millilitres, for fluids and gas (map-model.md,
/// section 4): what its shape leaves open of the
/// 3,000,000 ml.
[[nodiscard]] std::int64_t
open_volume_ml(const Record &terrain);

/// Every grid of a game, by number.
class Map
{
public:
    /// A grid from a world record (kind `world`): the
    /// next number, or `number` (a grid read from a save).
    [[nodiscard]] std::expected<Grid *, std::string>
    make_grid(
        const Record &world,
        const Content &content,
        std::optional<std::uint32_t> number = std::nullopt);

    /// A grid taken from a save, its number kept.
    Grid &
    put_grid(std::unique_ptr<Grid> grid);

    [[nodiscard]] Grid *
    grid(std::uint32_t number);

    [[nodiscard]] const Grid *
    grid(std::uint32_t number) const;

    /// Every grid, by number.
    [[nodiscard]] std::vector<const Grid *>
    grids() const;

    /// The number the next grid gets.
    [[nodiscard]] std::uint32_t
    next_number() const noexcept
    {
        return next_;
    }

    void
    set_next_number(std::uint32_t n) noexcept
    {
        next_ = n;
    }

private:
    std::map<std::uint32_t, std::unique_ptr<Grid>> grids_;
    std::uint32_t next_ = 1;
};

/// The chunks around the player character that are
/// simulated at full detail (map-model.md, section 7):
/// 9 by 9 chunks, 144 by 144 tiles, every level of the
/// grid, centred on the player character's chunk.
class Bubble
{
public:
    static constexpr std::int32_t side = 9;

    /// What a move asks of the map.
    struct Shift
    {
        /// Chunks that left: write and drop them.
        std::vector<ChunkAbs> leaving;
        /// Chunks that came in: read or make them.
        std::vector<ChunkAbs> entering;
    };

    Bubble(const Grid &grid, ChunkAbs centre);

    [[nodiscard]] ChunkAbs
    centre() const noexcept
    {
        return centre_;
    }

    /// Its north-west chunk.
    [[nodiscard]] ChunkAbs
    corner() const noexcept;

    /// Every chunk in it, row by row.
    [[nodiscard]] std::vector<ChunkAbs>
    chunks() const;

    [[nodiscard]] bool
    contains(ChunkAbs c) const noexcept;

    /// Centre it on the chunk holding `t`; what left and
    /// what came in.
    Shift
    follow(TileAbs t);

private:
    const Grid *grid_;
    ChunkAbs centre_;
};

} // namespace sqgame

namespace sqgame
{

Level::Level(const Level &other)
    : uniform_(other.uniform_)
{
    if (other.cells_)
    {
        cells_ = std::make_unique<std::array<Cell, 256>>(
            *other.cells_);
    }
}

Level &
Level::operator=(const Level &other)
{
    if (this != &other)
    {
        Level copy(other);
        *this = std::move(copy);
    }
    return *this;
}

void
Level::set(std::int32_t x, std::int32_t y, Cell c)
{
    if (!cells_)
    {
        if (c == uniform_)
        {
            return;
        }
        cells_ = std::make_unique<std::array<Cell, 256>>();
        cells_->fill(uniform_);
    }
    (*cells_)[index(x, y)] = c;
}

void
Level::compact()
{
    if (!cells_)
    {
        return;
    }
    const Cell first = (*cells_)[0];
    for (const Cell &c : *cells_)
    {
        if (!(c == first))
        {
            return;
        }
    }
    uniform_ = first;
    cells_.reset();
}

bool
operator==(const Level &a, const Level &b)
{
    for (std::int32_t y = 0; y < 16; ++y)
    {
        for (std::int32_t x = 0; x < 16; ++x)
        {
            if (!(a.at(x, y) == b.at(x, y)))
            {
                return false;
            }
        }
    }
    return true;
}

Chunk::Chunk(
    ChunkAbs where,
    std::int8_t z_min,
    std::int8_t z_max,
    Cell above,
    Cell below)
    : where_{where.x, where.y, 0}
    , z_min_(z_min)
    , z_max_(z_max)
{
    levels_.reserve(
        static_cast<std::size_t>(z_max - z_min + 1));
    for (int z = z_min; z <= z_max; ++z)
    {
        levels_.emplace_back(z < 0 ? below : above);
    }
}

Cell
Chunk::at(TileLocal t) const noexcept
{
    if (t.z < z_min_ || t.z > z_max_)
    {
        return off_map_cell;
    }
    return levels_[static_cast<std::size_t>(t.z - z_min_)]
        .at(t.x, t.y);
}

void
Chunk::set(TileLocal t, Cell c)
{
    if (t.z < z_min_ || t.z > z_max_)
    {
        return;
    }
    levels_[static_cast<std::size_t>(t.z - z_min_)].set(
        t.x,
        t.y,
        c);
}

const Level &
Chunk::level(std::int8_t z) const
{
    return levels_.at(static_cast<std::size_t>(z - z_min_));
}

Level &
Chunk::level(std::int8_t z)
{
    return levels_.at(static_cast<std::size_t>(z - z_min_));
}

std::size_t
Chunk::bytes() const noexcept
{
    std::size_t n
        = sizeof(Chunk) + levels_.capacity() * sizeof(Level)
          + fields.capacity() * sizeof(FieldAt)
          + triggers.capacity() * sizeof(TriggerAt)
          + layout.capacity();
    for (const Level &l : levels_)
    {
        n += l.heap_bytes();
    }
    return n;
}

bool
operator==(const Chunk &a, const Chunk &b)
{
    return a.where_ == b.where_ && a.z_min_ == b.z_min_
           && a.z_max_ == b.z_max_ && a.levels_ == b.levels_
           && a.fields == b.fields
           && a.triggers == b.triggers && a.made == b.made
           && a.layout == b.layout;
}

Grid::Grid(
    std::uint32_t number,
    std::string record,
    GridKind kind,
    std::int64_t cell_mm,
    Edges edges,
    std::int8_t z_min,
    std::int8_t z_max,
    Cell above,
    Cell below)
    : number_(number)
    , record_(std::move(record))
    , kind_(kind)
    , cell_mm_(cell_mm)
    , edges_(edges)
    , z_min_(z_min)
    , z_max_(z_max)
    , above_(above)
    , below_(below)
{
}

Cell
Grid::at(TileAbs t) const
{
    if (!on_map(t, edges_) || t.z < z_min_ || t.z > z_max_)
    {
        return off_map_cell;
    }
    t = wrapped(t, edges_);
    const Chunk *c = chunk(chunk_of(t));
    if (c == nullptr)
    {
        return default_cell(t.z);
    }
    return c->at(local_of(t));
}

bool
Grid::set(TileAbs t, Cell c)
{
    if (!on_map(t, edges_) || t.z < z_min_ || t.z > z_max_)
    {
        return false;
    }
    t = wrapped(t, edges_);
    make_chunk(chunk_of(t)).set(local_of(t), c);
    changed_.insert(key(chunk_of(t)));
    return true;
}

const Chunk *
Grid::chunk(ChunkAbs c) const
{
    c = wrapped(c, edges_);
    const auto it = chunks_.find(key(c));
    return it == chunks_.end() ? nullptr : it->second.get();
}

Chunk *
Grid::chunk(ChunkAbs c)
{
    c = wrapped(c, edges_);
    const auto it = chunks_.find(key(c));
    return it == chunks_.end() ? nullptr : it->second.get();
}

Chunk &
Grid::make_chunk(ChunkAbs c)
{
    c = wrapped(c, edges_);
    c.z = 0;
    auto &slot = chunks_[key(c)];
    if (!slot)
    {
        slot = std::make_unique<Chunk>(
            c,
            z_min_,
            z_max_,
            above_,
            below_);
    }
    return *slot;
}

void
Grid::put_chunk(std::unique_ptr<Chunk> c)
{
    const ChunkAbs where = c->where();
    chunks_[key(where)] = std::move(c);
}

void
Grid::drop_chunk(ChunkAbs c)
{
    chunks_.erase(key(wrapped(c, edges_)));
}

std::vector<const Chunk *>
Grid::chunks() const
{
    std::vector<const Chunk *> out;
    out.reserve(chunks_.size());
    for (const auto &[k, c] : chunks_)
    {
        out.push_back(c.get());
    }
    std::ranges::sort(
        out,
        [](const Chunk *a, const Chunk *b)
        {
            return std::pair{a->where().y, a->where().x}
                   < std::pair{b->where().y, b->where().x};
        });
    return out;
}

void
Grid::touch(ChunkAbs c)
{
    changed_.insert(key(wrapped(c, edges_)));
}

std::vector<ChunkAbs>
Grid::take_changed()
{
    std::vector<ChunkAbs> out;
    out.reserve(changed_.size());
    for (const std::uint64_t k : changed_)
    {
        out.push_back(
            ChunkAbs{
                static_cast<std::int32_t>(
                    static_cast<std::uint32_t>(k >> 32)),
                static_cast<std::int32_t>(
                    static_cast<std::uint32_t>(
                        k & 0xffff'ffffu)),
                0});
    }
    changed_.clear();
    std::ranges::sort(
        out,
        [](ChunkAbs a, ChunkAbs b)
        {
            return std::pair{a.y, a.x}
                   < std::pair{b.y, b.x};
        });
    return out;
}

std::size_t
Grid::bytes() const noexcept
{
    std::size_t n
        = sizeof(Grid) + record_.capacity()
          + chunks_.bucket_count() * sizeof(void *);
    for (const auto &[k, c] : chunks_)
    {
        n += c->bytes() + sizeof(k) + sizeof(c)
             + 2 * sizeof(void *);
    }
    return n;
}

namespace
{

std::uint16_t
flags_of(const Record &r)
{
    std::uint16_t bits = 0;
    if (const JsonValue *f = r.field("flags"))
    {
        for (const JsonValue &v : *f->array_if())
        {
            bits = static_cast<std::uint16_t>(
                bits | tile_flag_bit(*v.string_if()));
        }
    }
    return bits;
}

} // namespace

TileTypes
TileTypes::of(const Content &content)
{
    TileTypes t;
    t.content_ = &content;
    t.terrain_flags_.push_back(0);
    for (const Record &r : content.records("terrain"))
    {
        t.terrain_flags_.push_back(flags_of(r));
    }
    t.furniture_flags_.push_back(0);
    for (const Record &r : content.records("furniture"))
    {
        t.furniture_flags_.push_back(flags_of(r));
    }
    return t;
}

Cell
TileTypes::cell(std::uint16_t t, std::uint16_t f) const
{
    Cell c;
    c.terrain = t;
    c.furniture = f;
    c.flags = static_cast<std::uint16_t>(
        (t < terrain_flags_.size() ? terrain_flags_[t] : 0)
        | (f < furniture_flags_.size() ? furniture_flags_[f]
                                       : 0));
    return c;
}

std::uint16_t
TileTypes::terrain(std::string_view id) const
{
    return static_cast<std::uint16_t>(
        content_->number("terrain", id));
}

std::uint16_t
TileTypes::furniture(std::string_view id) const
{
    return static_cast<std::uint16_t>(
        content_->number("furniture", id));
}

std::int64_t
open_volume_ml(const Record &terrain)
{
    // A step is 1 m by 1 m by 250 mm: 250,000 ml.
    constexpr std::int64_t step_ml = 250'000;
    constexpr std::int64_t cell_ml = storey_steps * step_ml;
    const std::string_view shape = terrain.text("shape");
    const std::int64_t floor = terrain.integer("floor");
    const std::int64_t top = terrain.integer("top");
    std::int64_t solid = 0;
    if (shape == "open")
    {
        solid = 0;
    }
    else if (shape == "full")
    {
        solid = top * step_ml;
    }
    else if (shape == "half")
    {
        // Half the cell's floor, up to its top.
        solid = top * step_ml / 2;
    }
    else if (shape == "low_ceiling")
    {
        // Solid from its top to the ceiling, open from
        // its floor to its top.
        solid = (storey_steps - top) * step_ml
                + floor * step_ml;
    }
    else
    {
        // Ramps and stairs: a wedge rising from its floor
        // to its top across the cell.
        solid = (floor + top) * step_ml / 2;
    }
    return std::clamp<std::int64_t>(
        cell_ml - solid,
        0,
        cell_ml);
}

std::expected<Grid *, std::string>
Map::make_grid(
    const Record &world,
    const Content &content,
    std::optional<std::uint32_t> number)
{
    const std::string_view k = world.text("grid_kind");
    const GridKind kind
        = k == "surface"
              ? GridKind::surface
              : (k == "vessel" ? GridKind::vessel
                               : GridKind::space);
    Edges edges;
    if (kind == GridKind::surface)
    {
        edges.width = static_cast<std::int32_t>(
            world.integer("regions_x") * region_tiles);
        edges.height = static_cast<std::int32_t>(
            world.integer("regions_y") * region_tiles);
    }
    else
    {
        edges.width = static_cast<std::int32_t>(
            world.integer("cells_x"));
        edges.height = static_cast<std::int32_t>(
            world.integer("cells_y"));
    }
    edges.wraps_x = world.flag("wraps_x");
    if (edges.wraps_x
        && (edges.width <= 0 || edges.width % 16 != 0))
    {
        return std::unexpected(
            world.full_id
            + ": a wrapping grid needs a width in whole "
              "chunks");
    }
    const auto z_min
        = static_cast<std::int8_t>(world.integer("z_min"));
    const auto z_max
        = static_cast<std::int8_t>(world.integer("z_max"));
    if (z_min > z_max)
    {
        return std::unexpected(
            world.full_id + ": z_min is above z_max");
    }
    const TileTypes types = TileTypes::of(content);
    const JsonValue *dc = world.field("default_cell");
    const JsonValue *above_id = dc->find("terrain");
    const JsonValue *below_id = dc->find("below");
    const Cell above
        = types.cell(types.terrain(*above_id->string_if()));
    const Cell below = below_id == nullptr
                           ? above
                           : types.cell(types.terrain(
                                 *below_id->string_if()));
    if (number && grids_.contains(*number))
    {
        return std::unexpected(
            std::format(
                "grid {} is there already",
                *number));
    }
    const std::uint32_t n = number ? *number : next_;
    next_ = std::max(next_, n + 1);
    auto grid = std::make_unique<Grid>(
        n,
        world.full_id,
        kind,
        world.integer("cell_mm"),
        edges,
        z_min,
        z_max,
        above,
        below);
    Grid *out = grid.get();
    grids_.emplace(n, std::move(grid));
    return out;
}

Grid &
Map::put_grid(std::unique_ptr<Grid> grid)
{
    const std::uint32_t n = grid->number();
    next_ = std::max(next_, n + 1);
    auto &slot = grids_[n];
    slot = std::move(grid);
    return *slot;
}

Grid *
Map::grid(std::uint32_t number)
{
    const auto it = grids_.find(number);
    return it == grids_.end() ? nullptr : it->second.get();
}

const Grid *
Map::grid(std::uint32_t number) const
{
    const auto it = grids_.find(number);
    return it == grids_.end() ? nullptr : it->second.get();
}

std::vector<const Grid *>
Map::grids() const
{
    std::vector<const Grid *> out;
    for (const auto &[n, g] : grids_)
    {
        out.push_back(g.get());
    }
    return out;
}

Bubble::Bubble(const Grid &grid, ChunkAbs centre)
    : grid_(&grid)
    , centre_(wrapped(
          ChunkAbs{centre.x, centre.y, 0},
          grid.edges()))
{
}

ChunkAbs
Bubble::corner() const noexcept
{
    return ChunkAbs{
        centre_.x - side / 2,
        centre_.y - side / 2,
        0};
}

std::vector<ChunkAbs>
Bubble::chunks() const
{
    std::vector<ChunkAbs> out;
    out.reserve(side * side);
    const ChunkAbs c = corner();
    for (std::int32_t y = 0; y < side; ++y)
    {
        for (std::int32_t x = 0; x < side; ++x)
        {
            out.push_back(wrapped(
                ChunkAbs{c.x + x, c.y + y, 0},
                grid_->edges()));
        }
    }
    return out;
}

bool
Bubble::contains(ChunkAbs c) const noexcept
{
    Edges e = grid_->edges();
    e.width >>= 4;
    const std::int32_t dx = delta_x(centre_.x, c.x, e);
    const std::int32_t dy = c.y - centre_.y;
    return dx >= -side / 2 && dx <= side / 2
           && dy >= -side / 2 && dy <= side / 2;
}

Bubble::Shift
Bubble::follow(TileAbs t)
{
    const ChunkAbs to
        = wrapped(chunk_of(t), grid_->edges());
    Shift s;
    if (ChunkAbs{to.x, to.y, 0} == centre_)
    {
        return s;
    }
    const std::vector<ChunkAbs> before = chunks();
    centre_ = ChunkAbs{to.x, to.y, 0};
    const std::vector<ChunkAbs> after = chunks();
    for (const ChunkAbs &c : before)
    {
        if (!contains(c))
        {
            s.leaving.push_back(c);
        }
    }
    for (const ChunkAbs &c : after)
    {
        if (std::ranges::find(before, c) == before.end())
        {
            s.entering.push_back(c);
        }
    }
    return s;
}

} // namespace sqgame
