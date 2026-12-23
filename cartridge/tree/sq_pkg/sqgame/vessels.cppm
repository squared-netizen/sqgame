// sqgame.vessels: vehicles as vessel grids, their parts,
// motion, turning, skids and crashes, crossing between
// grids, local space and air (docs/specs/vehicles.md).
//
// Every vehicle, cart to starship, is an object with a
// Vehicle component and its own vessel grid of 1 m
// cells, placed in its parent grid at a position and one
// of eight headings. Its parts are items installed in its
// cells; a cell's terrain and furniture come from its
// stack. Riders stand on the vessel grid.

export module sqgame.vessels;

import std;
import sqgame.catalog;
import sqgame.combat;
import sqgame.coords;
import sqgame.entities;
import sqgame.game;
import sqgame.lists;
import sqgame.map;
import sqgame.records;
import sqgame.rules;
import sqgame.units;

export namespace sqgame
{

/// A vessel cell's parent cell at `facing` (section 6):
/// a quarter turn for even headings, a 45-degree shear
/// then a quarter turn for odd ones, so every vessel
/// cell lands on its own parent cell.
[[nodiscard]] Delta
placed(
    std::int32_t x,
    std::int32_t y,
    std::uint8_t facing) noexcept;

/// The vessel cell that lands on parent offset `d`, the
/// inverse of placed().
[[nodiscard]] std::pair<std::int32_t, std::int32_t>
unplaced(Delta d, std::uint8_t facing) noexcept;

/// The parent cell of vessel cell `c` of grid `vessel`.
[[nodiscard]] TileAbs
to_parent(const Grid &vessel, TileAbs c) noexcept;

/// A vehicle's totals from its working parts (section 2).
struct Totals
{
    std::int64_t mass_kg = 0;
    std::int64_t power_w = 0;
    /// the lowest max_velocity of its movers (0: none)
    std::int32_t max_velocity = 0;
    std::int32_t movers = 0;
    std::int32_t seats = 0;
    std::int64_t capacity = 0;
};

/// Build a vehicle from its record on `parent`, its
/// reference cell at `at`, heading `facing`. The vehicle
/// object.
Handle
build_vehicle(
    Game &g,
    std::uint32_t type,
    std::uint32_t parent,
    TileAbs at,
    std::uint8_t facing);

/// The vehicle's grid, or null.
[[nodiscard]] Grid *
vessel_grid(Game &g, Handle vehicle);

[[nodiscard]] Totals
totals(const Game &g, Handle vehicle);

/// Part entities installed in a vessel cell, frame first.
[[nodiscard]] std::vector<Handle>
parts_at(const Game &g, std::uint32_t grid, TileAbs c);

/// The vessel cell is part of the vessel (has a frame).
[[nodiscard]] bool
built(const Game &g, std::uint32_t grid, TileAbs c);

/// Recompute a cell's terrain and furniture from its
/// part stack (a part broken or removed).
void
refresh_cell(Game &g, std::uint32_t grid, TileAbs c);

/// The turning limit at the vehicle's speed (section 4).
[[nodiscard]] std::int32_t
turn_limit(const Game &g, Handle vehicle);

/// What one turn of motion did.
struct Motion
{
    std::int32_t turned = 0;
    bool checked = false;
    std::int32_t outcome = 0;
    bool skidded = false;
    std::int32_t moved = 0;
    bool crashed = false;
};

/// One turn of a vehicle: throttle, steering, drag, then
/// its velocity in tiles, one at a time, asking the
/// parent grid at each (sections 3 to 5).
Motion
drive_turn(Game &g, Handle vehicle);

/// The grid and cell a step from `from` toward heading
/// `h` lands on, across grids where it leaves a vessel or
/// enters one (entity-model.md, section 7). Nothing when
/// it stays on its grid.
[[nodiscard]] std::optional<Location>
crossing(
    Game &g,
    std::uint32_t grid,
    TileAbs from,
    std::int32_t h);

/// Make local space around a vessel in a space grid,
/// holding every vessel within 1 km (section 7). Its grid
/// number.
std::uint32_t
make_local_space(Game &g, Handle vehicle);

/// Fold local space away: vessels go back to their space
/// cells.
void
fold_local_space(Game &g);

/// Recompute a vessel's compartments (section 8), keeping
/// the air each cell held.
void
compartments(Game &g, std::uint32_t grid);

/// One turn of air: venting, decompression, pressure on
/// beings.
void
air_turn(Game &g, std::uint32_t grid);

/// The compartment holding a cell, or null.
[[nodiscard]] const Compartment *
compartment_at(Game &g, std::uint32_t grid, TileAbs c);

/// The vessel grids placed on `parent` whose cells cover
/// `c`, as (grid, vessel cell).
[[nodiscard]] std::optional<
    std::pair<std::uint32_t, TileAbs>>
vessel_over(const Game &g, std::uint32_t parent, TileAbs c);

} // namespace sqgame

namespace sqgame
{

Delta
placed(
    std::int32_t x,
    std::int32_t y,
    std::uint8_t facing) noexcept
{
    if ((facing & 1) != 0)
    {
        x = x - y;
    }
    for (int q = 0; q < (facing & 7) / 2; ++q)
    {
        const std::int32_t nx = -y;
        y = x;
        x = nx;
    }
    return Delta{x, y, 0};
}

std::pair<std::int32_t, std::int32_t>
unplaced(Delta d, std::uint8_t facing) noexcept
{
    std::int32_t x = d.x;
    std::int32_t y = d.y;
    for (int q = 0; q < (facing & 7) / 2; ++q)
    {
        // The inverse quarter turn: (x, y) -> (y, -x).
        const std::int32_t nx = y;
        y = -x;
        x = nx;
    }
    if ((facing & 1) != 0)
    {
        x = x + y;
    }
    return {x, y};
}

TileAbs
to_parent(const Grid &vessel, TileAbs c) noexcept
{
    const Delta d
        = placed(c.x, c.y, vessel.placement.facing);
    return TileAbs{
        vessel.placement.position.x + d.x,
        vessel.placement.position.y + d.y,
        static_cast<std::int8_t>(
            vessel.placement.position.z + c.z)};
}

Grid *
vessel_grid(Game &g, Handle vehicle)
{
    const Vehicle *v = g.store.get<Vehicle>(vehicle);
    return v ? g.map.grid(v->grid) : nullptr;
}

std::vector<Handle>
parts_at(const Game &g, std::uint32_t grid, TileAbs c)
{
    std::vector<std::pair<std::uint8_t, Handle>> found;
    const auto it = g.vessels.find(grid);
    if (it == g.vessels.end())
    {
        return {};
    }
    // Installed parts aren't in the cell index (they
    // aren't on a grid), so search the installed things
    // (ours: fine at Sprint 3's sizes; an index later).
    for (const Handle h : g.store.with<Item>())
    {
        const Location &p = g.store.place(h);
        if (p.kind == PlaceKind::installed && p.grid == grid
            && p.cell == c)
        {
            found.emplace_back(p.slot, h);
        }
    }
    std::ranges::sort(
        found,
        {},
        [](const auto &p) { return p.first; });
    std::vector<Handle> out;
    for (const auto &[slot, h] : found)
    {
        out.push_back(h);
    }
    return out;
}

bool
built(const Game &g, std::uint32_t grid, TileAbs c)
{
    for (const Handle h : parts_at(g, grid, c))
    {
        const ItemType *t = g.item_of(h);
        const Resist *r = g.store.get<Resist>(h);
        if (t && t->part && t->part->role == PartRole::frame
            && !(r && r->broken))
        {
            return true;
        }
    }
    return false;
}

void
refresh_cell(Game &g, std::uint32_t grid, TileAbs c)
{
    Grid *gr = g.map.grid(grid);
    if (gr == nullptr)
    {
        return;
    }
    std::uint32_t terrain = 0;
    std::uint32_t furniture = 0;
    bool frame = false;
    for (const Handle h : parts_at(g, grid, c))
    {
        const ItemType *t = g.item_of(h);
        const Resist *r = g.store.get<Resist>(h);
        if (t == nullptr || !t->part || (r && r->broken))
        {
            continue;
        }
        frame = frame || t->part->role == PartRole::frame;
        if (t->part->terrain != 0)
        {
            terrain = t->part->terrain;
        }
        if (t->part->furniture != 0)
        {
            furniture = t->part->furniture;
        }
    }
    if (!frame || terrain == 0)
    {
        const Cell d = gr->default_cell(c.z);
        terrain = d.terrain;
        furniture = 0;
    }
    g.set_cell(grid, c, terrain, furniture);
}

Handle
build_vehicle(
    Game &g,
    std::uint32_t type,
    std::uint32_t parent,
    TileAbs at,
    std::uint8_t facing)
{
    const VehicleType &vt = g.catalog.vehicle(type);
    const Grid *pg = g.map.grid(parent);
    std::int32_t w = 1;
    std::int32_t h = 1;
    std::int32_t z_min = 0;
    std::int32_t z_max = 0;
    for (const VehicleCell &c : vt.cells)
    {
        w = std::max(w, c.x + 1);
        h = std::max(h, c.y + 1);
        z_min = std::min(z_min, c.z);
        z_max = std::max(z_max, c.z);
    }
    // Outside its cells, a vessel grid holds what its
    // parent's open cells hold: vacuum in space, air on a
    // planet.
    const Cell outside = pg ? pg->default_cell(1) : Cell{};
    const std::uint32_t number = g.map.next_number();
    g.map.set_next_number(number + 1);
    auto grid = std::make_unique<Grid>(
        number,
        vt.id,
        GridKind::vessel,
        1000,
        Edges{w, h, false},
        static_cast<std::int8_t>(z_min),
        static_cast<std::int8_t>(z_max),
        outside,
        outside);
    grid->placement = Placement{
        parent,
        at,
        static_cast<std::uint8_t>(facing & 7)};
    g.map.put_grid(std::move(grid));

    const Handle v
        = g.store.create(EntityKind::object, type);
    g.store.identity(v).is_vehicle = true;
    Vehicle comp;
    comp.grid = number;
    g.store.add(v, comp);
    Footprint f;
    f.size = SizeClass::tiny;
    f.blocks = false;
    g.store.add(v, f);
    g.store.move(
        v,
        on_grid(
            parent,
            at,
            static_cast<std::uint8_t>(facing & 7)));
    VesselState vs;
    vs.vehicle = g.store.id(v);
    vs.type = type;
    g.vessels[number] = vs;

    for (const VehicleCell &c : vt.cells)
    {
        const TileAbs cell{
            c.x,
            c.y,
            static_cast<std::int8_t>(c.z)};
        std::uint8_t slot = 0;
        for (const std::uint32_t part : c.parts)
        {
            Location where;
            where.kind = PlaceKind::installed;
            where.grid = number;
            where.cell = cell;
            where.slot = slot++;
            where.holder = g.store.id(v);
            g.spawn_item(part, where);
        }
        refresh_cell(g, number, cell);
    }
    g.vessels[number].dirty = true;
    return v;
}

Totals
totals(const Game &g, Handle vehicle)
{
    Totals t;
    const Vehicle *v = g.store.get<Vehicle>(vehicle);
    if (v == nullptr)
    {
        return t;
    }
    std::int64_t grams = 0;
    std::int32_t lowest
        = std::numeric_limits<std::int32_t>::max();
    for (const Handle h : g.store.with<Item>())
    {
        const Location &p = g.store.place(h);
        if (p.kind != PlaceKind::installed
            || p.grid != v->grid)
        {
            continue;
        }
        const ItemType *it = g.item_of(h);
        const Resist *r = g.store.get<Resist>(h);
        grams += it ? it->mass_g : 0;
        if (it == nullptr || !it->part || (r && r->broken))
        {
            continue;
        }
        const PartSpec &ps = *it->part;
        switch (ps.role)
        {
            case PartRole::engine:
                t.power_w += ps.power_w;
                break;
            case PartRole::wheel:
            case PartRole::track:
            case PartRole::thruster:
                ++t.movers;
                lowest = std::min(lowest, ps.max_velocity);
                break;
            case PartRole::seat:
                t.seats += ps.seats;
                break;
            case PartRole::tank:
            case PartRole::battery:
                t.capacity += ps.capacity;
                break;
            default:
                break;
        }
    }
    t.mass_kg = grams / 1000;
    t.max_velocity = t.movers > 0 ? lowest : 0;
    return t;
}

std::int32_t
turn_limit(const Game &g, Handle vehicle)
{
    const Identity &id = g.store.identity(vehicle);
    const VehicleType &vt = g.catalog.vehicle(id.templ);
    const Vehicle *v = g.store.get<Vehicle>(vehicle);
    if (vt.snap_turn)
    {
        return vt.handling;
    }
    return std::max(
        0,
        vt.handling
            - std::abs(v->velocity)
                  / std::max(1, vt.handling_falls));
}

std::optional<std::pair<std::uint32_t, TileAbs>>
vessel_over(const Game &g, std::uint32_t parent, TileAbs c)
{
    for (const auto &[number, vs] : g.vessels)
    {
        const Grid *vg = g.map.grid(number);
        if (vg == nullptr || vg->placement.parent != parent)
        {
            continue;
        }
        const Delta d = c - vg->placement.position;
        const auto [x, y]
            = unplaced(d, vg->placement.facing);
        const TileAbs local{
            x,
            y,
            static_cast<std::int8_t>(
                c.z - vg->placement.position.z)};
        if (built(g, number, local))
        {
            return std::pair{number, local};
        }
    }
    return std::nullopt;
}

namespace
{

/// The driver's control check (resolution.md, section
/// 8): driving or piloting by the controls, against
/// 10 + 3 per step over the limit + velocity / 5.
std::int32_t
control_check(Game &g, Handle vehicle, std::int32_t over)
{
    const Vehicle *v = g.store.get<Vehicle>(vehicle);
    const Handle driver = g.store.find(v->driver);
    SkillId sk = skill::driving;
    std::uint8_t spec = 0;
    for (const Handle h : g.store.with<Item>())
    {
        const Location &p = g.store.place(h);
        const ItemType *t = g.item_of(h);
        if (p.kind == PlaceKind::installed
            && p.grid == v->grid && t && t->part
            && t->part->role == PartRole::controls)
        {
            sk = t->part->skill;
            spec = t->part->specialization;
        }
    }
    const std::int32_t difficulty
        = 10 + 3 * over + std::abs(v->velocity) / 5;
    std::int32_t total = -5;
    if (const Sheet *s = g.store.get<Sheet>(driver))
    {
        const CoreSkill *c = core_skill(sk);
        total = s->current.modifier(
                    c ? c->attribute : Attr::dexterity)
                + s->skills.level(sk, spec)
                + condition_term(g, driver);
    }
    const std::int32_t outcome = total - difficulty;
    if (Sheet *s = g.store.get<Sheet>(driver))
    {
        s->skills.practise(
            sk,
            spec,
            practice_xp(outcome, difficulty),
            g.day());
    }
    return outcome;
}

/// Everything the vehicle's cells land on, at its grid's
/// placement.
std::vector<std::pair<TileAbs, TileAbs>>
footprint_cells(const Game &g, std::uint32_t grid)
{
    std::vector<std::pair<TileAbs, TileAbs>> out;
    const Grid *vg = g.map.grid(grid);
    const auto it = g.vessels.find(grid);
    if (vg == nullptr || it == g.vessels.end())
    {
        return out;
    }
    const VehicleType &vt
        = g.catalog.vehicle(it->second.type);
    for (const VehicleCell &c : vt.cells)
    {
        const TileAbs cell{
            c.x,
            c.y,
            static_cast<std::int8_t>(c.z)};
        if (built(g, grid, cell))
        {
            out.emplace_back(cell, to_parent(*vg, cell));
        }
    }
    return out;
}

/// The first blocked parent cell the vehicle would cover
/// one step along `heading`, and the vessel cell that hits
/// it.
std::optional<std::pair<TileAbs, TileAbs>>
blocked_ahead(
    Game &g,
    std::uint32_t grid,
    std::int32_t heading)
{
    const Grid *vg = g.map.grid(grid);
    const std::uint32_t parent = vg->placement.parent;
    const Delta d
        = headings[static_cast<std::size_t>(heading & 7)];
    const Handle self
        = g.store.find(g.vessels[grid].vehicle);
    for (const auto &[cell, at] : footprint_cells(g, grid))
    {
        const TileAbs next = at + d;
        if (g.move_cost(parent, next) <= 0)
        {
            return std::pair{cell, next};
        }
        for (const Handle o : g.store.at(parent, next))
        {
            const Footprint *f = g.store.get<Footprint>(o);
            if (o != self && f && f->blocks)
            {
                return std::pair{cell, next};
            }
        }
        if (auto other = vessel_over(g, parent, next);
            other && other->first != grid)
        {
            return std::pair{cell, next};
        }
    }
    return std::nullopt;
}

/// A crash into `where` on the parent (section 5): both
/// take bash by mass and velocity. True if the thing hit
/// held.
bool
crash(Game &g, Handle vehicle, TileAbs front, TileAbs where)
{
    Vehicle *v = g.store.get<Vehicle>(vehicle);
    const Grid *vg = g.map.grid(v->grid);
    const std::uint32_t parent = vg->placement.parent;
    const Totals t = totals(g, vehicle);
    const std::int32_t speed = std::abs(v->velocity);
    const Hit hit{
        DamageType::bash,
        static_cast<std::int32_t>(t.mass_kg * speed / 100),
        speed / 10,
        false,
        false};
    const WorldId by = g.store.id(vehicle);
    g.note(
        Event{
            0,
            EventKind::crash,
            by,
            0,
            speed,
            hit.amount,
            PoolHit::none,
            -1,
            std::format("{},{}", where.x, where.y)});
    // The front part on that side: the outermost part of
    // the vessel cell that hit.
    const auto parts = parts_at(g, v->grid, front);
    if (!parts.empty())
    {
        hit_object(g, parts.back(), hit, 0);
        if (g.store.get<Resist>(parts.back())->broken)
        {
            refresh_cell(g, v->grid, front);
        }
    }
    // The thing hit: a being, an object, or the cell.
    bool held = true;
    std::int32_t sdc = 0;
    Handle struck;
    for (const Handle o : g.store.at(parent, where))
    {
        const Footprint *f = g.store.get<Footprint>(o);
        if (f && f->blocks)
        {
            struck = o;
        }
    }
    if (struck && g.is_living(struck))
    {
        const Harm h = hit_being(
            g,
            struck,
            pick_part(g, struck),
            hit,
            HitTier::hit,
            by);
        held = !h.killed;
        sdc = h.hp + h.pdc;
    }
    else if (struck)
    {
        hit_object(g, struck, hit, by);
        held = !g.store.get<Resist>(struck)->broken;
        sdc = g.store.get<Resist>(struck)->sdc.max;
    }
    else
    {
        const Cell before = g.cell(parent, where);
        sdc = g.catalog.terrain(before.terrain).sdc;
        hit_cell(g, parent, where, hit, by);
        held = g.move_cost(parent, where) <= 0;
    }
    // Riders take a tenth as bash, unless belted.
    const Hit jolt{
        DamageType::bash,
        hit.amount / 10,
        0,
        false,
        false};
    for (const Handle b : g.store.with<Pools>())
    {
        const Location &p = g.store.place(b);
        if (p.kind != PlaceKind::grid || p.grid != v->grid
            || jolt.amount <= 0)
        {
            continue;
        }
        bool belted = false;
        for (const Handle part :
             parts_at(g, v->grid, p.cell))
        {
            const ItemType *it = g.item_of(part);
            belted = belted
                     || (it && it->part
                         && it->part->role == PartRole::seat
                         && it->part->belt);
        }
        if (!belted)
        {
            hit_being(
                g,
                b,
                pick_part(g, b),
                jolt,
                HitTier::hit,
                by);
        }
    }
    if (held)
    {
        v->velocity = 0;
    }
    else
    {
        const std::int32_t slow = sdc / 10;
        v->velocity = v->velocity > 0
                          ? std::max(0, v->velocity - slow)
                          : std::min(0, v->velocity + slow);
    }
    return held;
}

void
shift(Game &g, std::uint32_t grid, Delta d)
{
    Grid *vg = g.map.grid(grid);
    vg->move(d);
    // The vehicle object rides with its grid's reference.
    const Handle v = g.store.find(g.vessels[grid].vehicle);
    if (v)
    {
        Location p = g.store.place(v);
        p.cell = vg->placement.position;
        p.facing = vg->placement.facing;
        g.store.move(v, p);
    }
}

} // namespace

Motion
drive_turn(Game &g, Handle vehicle)
{
    Motion m;
    Vehicle *v = g.store.get<Vehicle>(vehicle);
    Grid *vg = vessel_grid(g, vehicle);
    if (v == nullptr || vg == nullptr)
    {
        return m;
    }
    const VehicleType &vt = g.catalog.vehicle(
        g.store.identity(vehicle).templ);
    const Totals t = totals(g, vehicle);
    const std::int32_t accel = std::max<std::int32_t>(
        1,
        static_cast<std::int32_t>(
            t.mass_kg > 0 ? t.power_w / t.mass_kg / 50
                          : 1));
    const std::int32_t top = t.max_velocity;
    const bool driven
        = g.store.find(v->driver)
          && g.can_act(g.store.find(v->driver));

    // Throttle.
    if (driven && v->throttle > 0)
    {
        v->velocity = std::min(top, v->velocity + accel);
    }
    else if (driven && v->throttle < 0)
    {
        v->velocity = std::max(0, v->velocity - 2 * accel);
    }
    else if (!vt.space && v->velocity != 0)
    {
        // Coasting on the ground or water: drag.
        v->velocity += v->velocity > 0 ? -1 : 1;
    }
    if (top > 0)
    {
        v->velocity = std::min(v->velocity, top);
    }

    // Steering.
    std::int32_t heading = vg->placement.facing;
    std::int32_t slide_heading = -1;
    if (driven && v->steer != 0)
    {
        const std::int32_t want = std::abs(v->steer);
        const std::int32_t dir = v->steer > 0 ? 1 : -1;
        const std::int32_t limit = turn_limit(g, vehicle);
        std::int32_t steps = want;
        if (want > limit)
        {
            m.checked = true;
            m.outcome
                = control_check(g, vehicle, want - limit);
            if (m.outcome == 0)
            {
                steps = 0;
            }
            else if (m.outcome < 0)
            {
                // A skid: it spins one step further than
                // the turn tried, slides half its velocity
                // along its old heading, and halves its
                // velocity. No chance in it.
                m.skidded = true;
                slide_heading = heading;
                steps = want + 1;
                g.note(
                    Event{
                        0,
                        EventKind::skid,
                        g.store.id(vehicle),
                        0,
                        dir * steps,
                        v->velocity,
                        PoolHit::none,
                        -1,
                        {}});
            }
        }
        for (std::int32_t i = 0; i < steps; ++i)
        {
            vg->turn(dir);
        }
        m.turned = dir * steps;
        if (steps != 0)
        {
            const Handle vh = vehicle;
            Location p = g.store.place(vh);
            p.facing = vg->placement.facing;
            g.store.move(vh, p);
            g.note(
                Event{
                    0,
                    EventKind::turned,
                    g.store.id(vehicle),
                    0,
                    m.turned,
                    0,
                    PoolHit::none,
                    -1,
                    {}});
        }
        v->steer = 0;
    }

    // Moving: one tile at a time, asking at each.
    std::int32_t tiles = std::abs(v->velocity);
    std::int32_t along = vg->placement.facing;
    if (m.skidded)
    {
        tiles = std::abs(v->velocity) / 2;
        along = slide_heading;
        v->velocity /= 2;
    }
    if (v->velocity < 0)
    {
        along = (along + 4) & 7;
    }
    for (std::int32_t i = 0; i < tiles; ++i)
    {
        if (auto b = blocked_ahead(g, v->grid, along))
        {
            m.crashed = true;
            if (crash(g, vehicle, b->first, b->second))
            {
                break;
            }
            if (blocked_ahead(g, v->grid, along))
            {
                break;
            }
        }
        shift(
            g,
            v->grid,
            headings[static_cast<std::size_t>(along & 7)]);
        ++m.moved;
        if (v->velocity == 0)
        {
            break;
        }
    }
    return m;
}

std::optional<Location>
crossing(
    Game &g,
    std::uint32_t grid,
    TileAbs from,
    std::int32_t h)
{
    const Grid *gr = g.map.grid(grid);
    if (gr == nullptr)
    {
        return std::nullopt;
    }
    const TileAbs to
        = from + headings[static_cast<std::size_t>(h & 7)];
    if (g.vessels.contains(grid))
    {
        // Leaving a vessel: a step from a built cell to one
        // that isn't part of it.
        if (built(g, grid, to) || !built(g, grid, from))
        {
            return std::nullopt;
        }
        const TileAbs at = to_parent(*gr, to);
        std::uint32_t parent = gr->placement.parent;
        const Grid *pg = g.map.grid(parent);
        if (pg == nullptr)
        {
            return std::nullopt;
        }
        if (pg->kind() == GridKind::space
            && pg->cell_mm() > 1000)
        {
            // Out into coarse space: local space is made
            // around the vessel first.
            const Handle v
                = g.store.find(g.vessels[grid].vehicle);
            make_local_space(g, v);
            return crossing(g, grid, from, h);
        }
        return on_grid(parent, at);
    }
    // Entering a vessel from its parent.
    if (auto over = vessel_over(g, grid, to))
    {
        if (g.move_cost(over->first, over->second) > 0)
        {
            return on_grid(over->first, over->second);
        }
    }
    return std::nullopt;
}

std::uint32_t
make_local_space(Game &g, Handle vehicle)
{
    Grid *vg = vessel_grid(g, vehicle);
    if (vg == nullptr)
    {
        return 0;
    }
    if (g.local_space != 0
        && vg->placement.parent == g.local_space)
    {
        return g.local_space;
    }
    const std::uint32_t space = vg->placement.parent;
    const Grid *sg = g.map.grid(space);
    if (sg == nullptr || sg->kind() != GridKind::space)
    {
        return 0;
    }
    const Cell vacuum = sg->default_cell(0);
    const std::uint32_t number = g.map.next_number();
    g.map.set_next_number(number + 1);
    auto local = std::make_unique<Grid>(
        number,
        "local space",
        GridKind::space,
        1000,
        Edges{},
        sg->z_min(),
        sg->z_max(),
        vacuum,
        vacuum);
    local->placement
        = Placement{space, vg->placement.position, 0};
    g.map.put_grid(std::move(local));
    g.local_space = number;
    // Every vessel within 1 km of this one, in the same
    // space cell, placed by its offset (ours: one cell).
    const Vehicle *mine = g.store.get<Vehicle>(vehicle);
    const std::array<std::int64_t, 3> origin
        = mine->offset_mm;
    g.local_origin_mm = origin;
    const TileAbs cell = vg->placement.position;
    constexpr std::int64_t reach_mm = 1'000'000;
    for (auto &[n, vs] : g.vessels)
    {
        Grid *other = g.map.grid(n);
        const Handle oh = g.store.find(vs.vehicle);
        const Vehicle *ov = g.store.get<Vehicle>(oh);
        if (other == nullptr || ov == nullptr
            || other->placement.parent != space
            || other->placement.position != cell)
        {
            continue;
        }
        const std::int64_t dx
            = ov->offset_mm[0] - origin[0];
        const std::int64_t dy
            = ov->offset_mm[1] - origin[1];
        const std::int64_t dz
            = ov->offset_mm[2] - origin[2];
        if (dx * dx + dy * dy + dz * dz
            > reach_mm * reach_mm)
        {
            continue;
        }
        other->placement = Placement{
            number,
            TileAbs{
                static_cast<std::int32_t>(dx / 1000),
                static_cast<std::int32_t>(dy / 1000),
                static_cast<std::int8_t>(dz / 1000 / 3)},
            other->placement.facing};
        Location p = g.store.place(oh);
        p.grid = number;
        p.cell = other->placement.position;
        g.store.move(oh, p);
        vs.dirty = true;
    }
    return number;
}

void
fold_local_space(Game &g)
{
    if (g.local_space == 0)
    {
        return;
    }
    const Grid *lg = g.map.grid(g.local_space);
    const Placement where = lg->placement;
    for (auto &[n, vs] : g.vessels)
    {
        Grid *other = g.map.grid(n);
        const Handle oh = g.store.find(vs.vehicle);
        if (other == nullptr
            || other->placement.parent != g.local_space)
        {
            continue;
        }
        if (Vehicle *ov = g.store.get<Vehicle>(oh))
        {
            // Keep where it drifted, as an offset in the
            // space cell.
            ov->offset_mm[0]
                = g.local_origin_mm[0]
                  + std::int64_t{other->placement.position
                                     .x}
                        * 1000;
            ov->offset_mm[1]
                = g.local_origin_mm[1]
                  + std::int64_t{other->placement.position
                                     .y}
                        * 1000;
        }
        other->placement = Placement{
            where.parent,
            where.position,
            other->placement.facing};
        Location p = g.store.place(oh);
        p.grid = where.parent;
        p.cell = where.position;
        g.store.move(oh, p);
        vs.dirty = true;
    }
    g.local_space = 0;
}

namespace
{

bool
vacuum_outside(const Game &g, std::uint32_t grid)
{
    const Grid *gr = g.map.grid(grid);
    if (gr == nullptr)
    {
        return false;
    }
    const Grid *pg = g.map.grid(gr->placement.parent);
    return pg != nullptr && pg->kind() == GridKind::space;
}

bool
holds_air(const Game &g, std::uint32_t grid, TileAbs c)
{
    return built(g, grid, c) && g.move_cost(grid, c) > 0;
}

} // namespace

void
compartments(Game &g, std::uint32_t grid)
{
    auto it = g.vessels.find(grid);
    if (it == g.vessels.end())
    {
        return;
    }
    VesselState &vs = it->second;
    // The air each cell held, from the old compartments.
    std::map<TileAbs, std::int64_t> old_air;
    for (const Compartment &c : vs.compartments)
    {
        for (const TileAbs t : c.cells)
        {
            old_air[t]
                = c.cells.empty()
                      ? 0
                      : c.air_ml
                            / static_cast<std::int64_t>(
                                c.cells.size());
        }
    }
    const bool fresh = vs.compartments.empty();
    vs.compartments.clear();
    const VehicleType &vt = g.catalog.vehicle(vs.type);
    std::set<TileAbs> seen;
    const bool vacuum = vacuum_outside(g, grid);
    for (const VehicleCell &vc : vt.cells)
    {
        const TileAbs start{
            vc.x,
            vc.y,
            static_cast<std::int8_t>(vc.z)};
        if (seen.contains(start)
            || !holds_air(g, grid, start))
        {
            continue;
        }
        Compartment comp;
        std::vector<TileAbs> todo{start};
        seen.insert(start);
        while (!todo.empty())
        {
            const TileAbs c = todo.back();
            todo.pop_back();
            comp.cells.push_back(c);
            const Record *rec = g.catalog.content().find(
                "terrain",
                g.cell(grid, c).terrain);
            comp.volume_ml
                += rec ? open_volume_ml(*rec) : 0;
            bool breach = false;
            for (int h = 0; h < 8; h += 2)
            {
                const TileAbs n
                    = c
                      + headings[static_cast<std::size_t>(
                          h)];
                if (!built(g, grid, n))
                {
                    breach = breach || vacuum;
                    continue;
                }
                if (holds_air(g, grid, n)
                    && !seen.contains(n))
                {
                    seen.insert(n);
                    todo.push_back(n);
                }
            }
            if (breach)
            {
                comp.breaches.push_back(c);
            }
        }
        std::ranges::sort(comp.cells);
        if (fresh)
        {
            comp.air_ml = comp.volume_ml;
        }
        else
        {
            for (const TileAbs t : comp.cells)
            {
                const auto f = old_air.find(t);
                comp.air_ml
                    += f != old_air.end() ? f->second : 0;
            }
        }
        comp.pressure
            = comp.volume_ml > 0
                  ? static_cast<std::int32_t>(
                        comp.air_ml * 1000 / comp.volume_ml)
                  : 0;
        vs.compartments.push_back(std::move(comp));
    }
    vs.dirty = false;
}

const Compartment *
compartment_at(Game &g, std::uint32_t grid, TileAbs c)
{
    auto it = g.vessels.find(grid);
    if (it == g.vessels.end())
    {
        return nullptr;
    }
    if (it->second.dirty)
    {
        compartments(g, grid);
    }
    for (const Compartment &comp : it->second.compartments)
    {
        if (std::ranges::binary_search(comp.cells, c))
        {
            return &comp;
        }
    }
    return nullptr;
}

void
air_turn(Game &g, std::uint32_t grid)
{
    auto it = g.vessels.find(grid);
    if (it == g.vessels.end())
    {
        return;
    }
    if (it->second.dirty)
    {
        compartments(g, grid);
    }
    for (Compartment &comp : it->second.compartments)
    {
        if (comp.breaches.empty())
        {
            continue;
        }
        const bool venting = comp.air_ml > 0;
        const std::int64_t lost = std::min<std::int64_t>(
            comp.air_ml,
            2'000'000
                * static_cast<std::int64_t>(
                    comp.breaches.size()));
        comp.air_ml -= lost;
        comp.pressure
            = comp.volume_ml > 0
                  ? static_cast<std::int32_t>(
                        comp.air_ml * 1000 / comp.volume_ml)
                  : 0;
        if (lost > 0)
        {
            g.note(
                Event{
                    0,
                    EventKind::vent,
                    0,
                    0,
                    static_cast<std::int32_t>(
                        comp.breaches.size()),
                    static_cast<std::int32_t>(lost / 1000),
                    PoolHit::none,
                    -1,
                    {}});
        }
        if (!venting)
        {
            continue;
        }
        // Decompression: loose things and tiny or small
        // creatures within 3 cells of a breach are pulled
        // one cell toward it, and out through it.
        std::vector<Handle> movers;
        for (const Handle h : g.store.all())
        {
            const Location &p = g.store.place(h);
            if (p.kind != PlaceKind::grid || p.grid != grid)
            {
                continue;
            }
            const Footprint *f = g.store.get<Footprint>(h);
            const bool light
                = f
                  && (f->size == SizeClass::tiny
                      || f->size == SizeClass::small);
            if (light && !g.store.identity(h).is_vehicle)
            {
                movers.push_back(h);
            }
        }
        for (const Handle h : movers)
        {
            const Location p = g.store.place(h);
            const TileAbs *near = nullptr;
            std::int32_t best = 4;
            for (const TileAbs &b : comp.breaches)
            {
                const std::int32_t d
                    = Game::steps(p.cell, b);
                if (d < best)
                {
                    best = d;
                    near = &b;
                }
            }
            if (near == nullptr)
            {
                continue;
            }
            if (best == 0)
            {
                // Out through it, toward the open side.
                for (int hd = 0; hd < 8; hd += 2)
                {
                    if (!built(
                            g,
                            grid,
                            *near
                                + headings[static_cast<
                                    std::size_t>(hd)]))
                    {
                        if (auto to
                            = crossing(g, grid, *near, hd))
                        {
                            g.store.move(h, *to);
                            g.note(
                                Event{
                                    0,
                                    EventKind::pulled,
                                    0,
                                    g.store.id(h),
                                    1,
                                    0,
                                    PoolHit::none,
                                    -1,
                                    {}});
                        }
                        break;
                    }
                }
                continue;
            }
            const std::int32_t dx = (near->x > p.cell.x)
                                    - (near->x < p.cell.x);
            const std::int32_t dy = (near->y > p.cell.y)
                                    - (near->y < p.cell.y);
            Location to = p;
            to.cell = TileAbs{
                p.cell.x + dx,
                p.cell.y + dy,
                p.cell.z};
            if (g.move_cost(grid, to.cell) > 0)
            {
                g.store.move(h, to);
                g.note(
                    Event{
                        0,
                        EventKind::pulled,
                        0,
                        g.store.id(h),
                        0,
                        0,
                        PoolHit::none,
                        -1,
                        {}});
            }
        }
    }
    // Pressure on the beings inside.
    for (const Handle h : g.store.with<Pools>())
    {
        const Location &p = g.store.place(h);
        if (p.kind != PlaceKind::grid || p.grid != grid)
        {
            continue;
        }
        const Compartment *c
            = compartment_at(g, grid, p.cell);
        const std::int32_t pressure = c ? c->pressure : 0;
        Conditions *cond = g.store.get<Conditions>(h);
        if (cond == nullptr)
        {
            continue;
        }
        cond->set(
            Condition::hypoxia,
            pressure >= 300 && pressure < 800);
        cond->set(Condition::vacuum, pressure < 300);
        if (pressure < 300)
        {
            if (Pools *pl = g.store.get<Pools>(h);
                pl && g.is_living(h))
            {
                pl->hp.cur -= 1;
                g.note(
                    Event{
                        0,
                        EventKind::damage,
                        0,
                        g.store.id(h),
                        static_cast<std::int32_t>(
                            DamageType::cold),
                        1,
                        PoolHit::hp,
                        -1,
                        "vacuum"});
                if (pl->hp.cur <= 0)
                {
                    g.kill(h, 0);
                }
            }
        }
        else if (pressure < 800)
        {
            g.spend_pool(h, true, 1);
            g.spend_pool(h, false, 1);
        }
    }
}

} // namespace sqgame
