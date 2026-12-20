// Screens for looking at every part of a gridworld World, built on the stateMachine module.
//
//   Menu           the entry point:  machine.push<inspector::Menu>();
//   Overview       sizes, per-level counts, entity and component totals
//   MapBrowser     one z-level with a cursor; move it, change level, toggle fog of war
//   TileDetail     one tile: kind, flags (and whether the cell differs from its kind), light, neighbours
//   TileKinds      the TileSet, with how many cells use each kind
//   Entities       a list of entities (all, or filtered), each opening EntityDetail
//   EntityDetail   one entity: handle, position, carrier / carried items, its components
//   Links          anchors, triggers and edge exits of the map, each opening its tile
//   Components     the component types registered below, each opening a filtered Entities list
//   Vision         what an eye at a tile can see, drawn on its level
//
// Components are your own structs, so the inspector cannot know them. Register the ones you want
// to see, with a function that turns one into text:
//
//     inspector::Context ctx{world};
//     ctx.addComponent<Hunger>("Hunger", [](const Hunger& h) { return std::format("{}/{}", h.level, h.hungryAt); });
//
// Other screens can jump here too: openEntity(m, id), openTile(m, coord), openVision(m, coord).
export module inspector;

import std;
import gridworld;
import stateMachine;
import terminal;
import view;
import realm;

export namespace sq::inspector
{
    struct ComponentInfo
    {
        std::string name;
        std::function<bool(const World &, EntityId)> has;
        std::function<std::string(const World &, EntityId)> describe;
    };

    // What every screen shares. The machine passes it to every state as m.ctx().
    struct Context
    {
        World &world;
        std::vector<ComponentInfo> components{}; // registered with addComponent
        Coord cursor{};                          // the map browser's cursor
        bool fog{false};                         // the map browser hides tiles never seen
        EntityId player{};                       // the entity the user controls (used by games, not by the inspector)
        realm::Realm *realm{nullptr};            // the maps in memory, if the game uses several

        // Teach the inspector about a component type. `describe` takes a const T& and returns text.
        template <class T, class Describe> void addComponent(std::string name, Describe describe)
        {
            components.push_back({std::move(name),
                                  [](const World &w, EntityId id) { return w.has<T>(id); },
                                  [describe](const World &w, EntityId id) { return std::string(describe(*w.get<T>(id))); }});
        }
    };

    using Machine = state::Machine<Context>;
    using Screen = state::State<Context>;
    using EntityFilter = std::function<bool(const World &, const Entity &)>;

    // Jump to a screen from anywhere (defined below, after the screens).
    void openEntity(Machine &m, EntityId id);
    void openTile(Machine &m, Coord c);
    void openVision(Machine &m, Coord eye, int radius = 5);
    void openEntities(Machine &m, std::string title, EntityFilter filter = {});

    namespace detail
    {
        inline void row(std::string_view name, const std::string &value)
        {
            std::println(terminal::out(), "  {:<14} {}", name, value);
        }
        inline std::string yesNo(bool b) { return b ? "yes" : "no"; }

        // "link cellar_stairs (use)", "exit town.map gate (enter)", "named creak (enter)"
        inline std::string triggerText(const Trigger &t)
        {
            std::string what = std::string(name(t.kind)) + " ";
            what += t.kind == TriggerKind::Exit ? t.map + " " + t.name : t.name;
            return std::format("{} (on {})", what, name(t.when));
        }

        // 'k'  or  'k' with texture atlas 0, 16,0 size 16x16
        inline std::string glyphText(const Glyph &g)
        {
            if (const auto &r = g.region())
                return std::format("'{}' with texture atlas {}, {},{} size {}x{}", g.ch(), r->atlas, r->x, r->y, r->w, r->h);
            return std::format("'{}'", g.ch());
        }
        inline std::string at(Coord c) { return std::format("{}", c); }
    }

    // ------------------------------------------------------------------ overview

    class Overview : public Screen
    {
      public:
        std::string title() const override { return "Overview"; }

        void show(Machine &m) override
        {
            using detail::row;
            std::ostream &out = terminal::out();
            const Context &ctx = m.ctx();
            const World &world = ctx.world;
            const TileMap &map = world.map();

            const std::size_t cells = static_cast<std::size_t>(map.width()) * static_cast<std::size_t>(map.height()) *
                                      static_cast<std::size_t>(map.depth());
            row("Map", std::format("{} x {} tiles, {} levels (z {}..{})", map.width(), map.height(), map.depth(),
                                   map.zMin(), map.zMax()));
            row("Cells", std::format("{} cells, {} bytes each", cells, sizeof(Cell)));
            row("Tile kinds", std::format("{} (including air)", map.tiles().size()));
            std::size_t edges = 0;
            for (const Side s : {Side::West, Side::East, Side::North, Side::South})
                edges += map.edge(s) != nullptr;
            row("Links", std::format("{} anchors, {} triggers, {} edge exits", map.anchors().size(), map.triggerCount(), edges));
            if (ctx.realm)
            {
                std::string maps;
                for (const std::string &n : ctx.realm->loaded())
                    maps += (maps.empty() ? "" : ", ") + n + (n == ctx.realm->activeName() ? " (here)" : "");
                row("Maps in memory", maps);
            }

            std::size_t total = 0;
            std::size_t carried = 0;
            world.forEachEntity([&](const Entity &e) {
                ++total;
                if (e.carried())
                    ++carried;
            });
            row("Entities", std::format("{} alive, {} of them carried", total, carried));

            std::println(out, "\n  Levels, top to bottom");
            for (int z = map.zMax(); z >= map.zMin(); --z)
            {
                std::size_t blocked = 0, seen = 0, lit = 0, air = 0;
                for (const Cell &c : map.level(z))
                {
                    blocked += hasFlag(c.flags, TileFlag::Blocks);
                    seen += hasFlag(c.flags, TileFlag::Seen);
                    lit += c.light > 0;
                    air += c.tile == NO_TILE;
                }
                std::println(out, "    z {:>3}: {} blocked, {} seen, {} lit, {} air", z, blocked, seen, lit, air);
            }

            std::println(out, "\n  Components registered with the inspector");
            if (ctx.components.empty())
                std::println(out, "    none");
            for (const ComponentInfo &info : ctx.components)
            {
                std::size_t n = 0;
                world.forEachEntity([&](const Entity &e) { n += info.has(world, e.id()); });
                std::println(out, "    {:<14} on {} entities", info.name, n);
            }
        }
    };

    // ----------------------------------------------------------------- tile kinds

    class TileKinds : public Screen
    {
      public:
        std::string title() const override { return "Tile kinds"; }

        void show(Machine &m) override
        {
            std::ostream &out = terminal::out();
            const TileMap &map = m.ctx().world.map();
            std::vector<std::size_t> used(map.tiles().size(), 0);
            for (int z = map.zMin(); z <= map.zMax(); ++z)
                for (const Cell &c : map.level(z))
                    ++used[c.tile];

            std::println(out, "  {:>3}  {:<5} {:<16} {:<24} {}", "id", "glyph", "name", "flags", "cells");
            for (std::size_t id = 0; id < map.tiles().size(); ++id)
            {
                const TileDef &def = map.tiles()[static_cast<TileId>(id)];
                std::println(out, "  {:>3}  '{}'   {:<16} {:<24} {}", id, def.glyph, def.name, view::flagNames(def.flags),
                             used[id]);
            }
        }
    };

    // -------------------------------------------------------------------- the map

    class MapBrowser : public Screen
    {
      public:
        std::string title() const override { return "Map"; }
        bool keys() const override { return true; }
        std::string keyHelp() const override
        {
            return "h j k l / arrows move the cursor   < > change level   f fog   i inspect tile   v vision   q back";
        }

        void onEnter(Machine &m) override
        {
            const TileMap &map = m.ctx().world.map();
            Coord &c = m.ctx().cursor;
            c.x = std::clamp(c.x, 0, map.width() - 1);
            c.y = std::clamp(c.y, 0, map.height() - 1);
            c.z = std::clamp(c.z, map.zMin(), map.zMax());
        }

        void show(Machine &m) override
        {
            const Context &ctx = m.ctx();
            const TileMap &map = ctx.world.map();
            std::println(terminal::out(), "Level z={} (levels {}..{})   cursor {}   fog of war {}\n", ctx.cursor.z,
                         map.zMin(), map.zMax(), ctx.cursor, ctx.fog ? "on" : "off");
            view::level(ctx.world, ctx.cursor.z, {.fog = ctx.fog, .cursor = ctx.cursor});
            std::println(terminal::out(), "");
            view::tile(ctx.world, ctx.cursor);
        }

        bool onKey(Machine &m, int key) override
        {
            Context &ctx = m.ctx();
            const TileMap &map = ctx.world.map();
            Coord &c = ctx.cursor;
            switch (key)
            {
            case 'h':
            case terminal::Key::Left:
                c.x = std::max(0, c.x - 1);
                return true;
            case 'l':
            case terminal::Key::Right:
                c.x = std::min(map.width() - 1, c.x + 1);
                return true;
            case 'k':
            case terminal::Key::Up:
                c.y = std::max(0, c.y - 1);
                return true;
            case 'j':
            case terminal::Key::Down:
                c.y = std::min(map.height() - 1, c.y + 1);
                return true;
            case '<':
                c.z = std::min(map.zMax(), c.z + 1);
                return true;
            case '>':
                c.z = std::max(map.zMin(), c.z - 1);
                return true;
            case 'f':
                ctx.fog = !ctx.fog;
                return true;
            case 'i':
            case terminal::Key::Enter:
                openTile(m, c);
                return true;
            case 'v':
                openVision(m, c);
                return true;
            default:
                return false;
            }
        }
    };

    // ------------------------------------------------------------------- one tile

    class TileDetail : public Screen
    {
        Coord m_c;

      public:
        explicit TileDetail(Coord c) : m_c(c) {}
        std::string title() const override { return std::format("Tile {}", m_c); }

        void show(Machine &m) override
        {
            using detail::row;
            using detail::yesNo;
            std::ostream &out = terminal::out();
            const World &world = m.ctx().world;
            const TileMap &map = world.map();

            if (!map.inBounds(m_c))
            {
                std::println(out, "  Outside the map. Anything out of bounds counts as solid: blocks and opaque.");
                return;
            }
            const Cell &cell = map.at(m_c);
            const TileDef &def = map.tiles()[cell.tile];
            row("Kind", std::format("{} (id {})", def.name, cell.tile));
            row("Glyph", detail::glyphText(def.glyph));
            row("Kind's flags", view::flagNames(def.flags));
            const bool changed = (cell.flags & ~RUNTIME_FLAGS) != def.flags;
            row("This cell's flags", view::flagNames(cell.flags) + (changed ? "   (changed from its kind)" : ""));
            row("Light", std::to_string(cell.light));
            row("State", std::to_string(cell.state));
            row("Blocked", yesNo(map.blocked(m_c)));
            row("Opaque", yesNo(map.opaque(m_c)));
            row("Standable", yesNo(map.standable(m_c)));
            row("Seen", yesNo(map.seen(m_c)));

            std::println(out, "\n  Neighbours");
            constexpr std::array<std::string_view, 6> names{"north", "east", "south", "west", "up", "down"};
            for (std::size_t i = 0; i < OFFSETS_6.size(); ++i)
            {
                const Coord n = m_c + OFFSETS_6[i];
                if (!map.inBounds(n))
                    std::println(out, "    {:<6} outside the map", names[i]);
                else
                    std::println(out, "    {:<6} {} [{}]", names[i], map.terrain(n).name, view::flagNames(map.flags(n)));
            }

            std::string anchors;
            for (const auto &[aname, at] : map.anchors())
                if (at == m_c)
                    anchors += (anchors.empty() ? "" : ", ") + aname;
            if (!anchors.empty())
                row("Anchors", anchors);
            for (const Trigger &t : map.triggersAt(m_c))
                row("Trigger", detail::triggerText(t));

            std::size_t here = 0;
            for ([[maybe_unused]] const Entity &e : world.at(m_c).entities())
                ++here;
            std::println(out, "\n  {} {} here", here, here == 1 ? "entity" : "entities");
        }

        void build(Machine &m) override
        {
            for (const Entity &e : m.ctx().world.at(m_c).entities())
            {
                const EntityId id = e.id();
                add(std::format("{} '{}' (draw priority {})", e.name(), e.glyph(), e.priority()),
                    [id](Machine &m) { openEntity(m, id); });
            }
            add("Vision from this tile", [c = m_c](Machine &m) { openVision(m, c); });
            add("Put the map cursor here", [c = m_c](Machine &m) {
                m.ctx().cursor = c;
                m.say(std::format("The map cursor is at {}.", c));
            });
        }
    };

    // --------------------------------------------------------------------- vision

    class Vision : public Screen
    {
        Coord m_eye;
        int m_radius;

      public:
        Vision(Coord eye, int radius) : m_eye(eye), m_radius(radius) {}
        std::string title() const override { return std::format("Vision from {}", m_eye); }

        void show(Machine &m) override
        {
            std::ostream &out = terminal::out();
            const World &world = m.ctx().world;
            const TileMap &map = world.map();

            view::level(world, m_eye.z, {.cursor = m_eye, .eye = m_eye, .eyeRadius = m_radius});

            std::size_t inRange = 0;
            std::size_t visible = 0;
            std::string seenThings;
            world.forEachInRadius(m_eye, m_radius, [&](ConstTileRef t) {
                ++inRange;
                if (!map.canSee(m_eye, t.pos()))
                    return;
                ++visible;
                for (const Entity &e : t.entities())
                    seenThings += (seenThings.empty() ? "" : ", ") + e.name();
            });
            std::println(out, "\n  Radius {}: {} of {} tiles in range are visible (all levels).", m_radius, visible, inRange);
            std::println(out, "  Gray tiles are out of sight. Entities in sight: {}",
                         seenThings.empty() ? "none" : seenThings);
        }

        void build(Machine &) override
        {
            add("Look farther (radius + 1)", [this](Machine &) { m_radius = std::min(30, m_radius + 1); });
            add("Look closer (radius - 1)", [this](Machine &) { m_radius = std::max(1, m_radius - 1); });
        }
    };

    // ----------------------------------------------------------------- one entity

    class EntityDetail : public Screen
    {
        EntityId m_id;

      public:
        explicit EntityDetail(EntityId id) : m_id(id) {}
        std::string title() const override { return std::format("Entity #{}", m_id.index); }

        void show(Machine &m) override
        {
            using detail::row;
            std::ostream &out = terminal::out();
            const Context &ctx = m.ctx();
            const World &world = ctx.world;
            const Entity *e = world.find(m_id);
            if (!e)
            {
                std::println(out, "  This entity no longer exists.");
                return;
            }
            row("Name", e->name());
            row("Glyph", detail::glyphText(e->glyph()));
            row("Draw priority", std::to_string(e->priority()));
            row("Handle", std::format("index {}, generation {}", m_id.index, m_id.gen));
            row("Position", detail::at(e->pos()));
            if (const Entity *carrier = e->carried() ? world.find(e->carrier()) : nullptr)
                row("Location", std::format("carried by {} (#{})", carrier->name(), carrier->id().index));
            else
                row("Location", "standing on its tile");

            std::string held;
            for (const Entity &h : world.held(m_id))
                held += (held.empty() ? "" : ", ") + h.name();
            row("Carrying", held.empty() ? "nothing" : held);

            std::println(out, "\n  Components");
            bool any = false;
            for (const ComponentInfo &info : ctx.components)
                if (info.has(world, m_id))
                {
                    row(info.name, info.describe(world, m_id));
                    any = true;
                }
            if (!any)
                std::println(out, "    none registered with the inspector");
        }

        void build(Machine &m) override
        {
            const World &world = m.ctx().world;
            const Entity *e = world.find(m_id);
            if (!e)
                return;
            add("Show its tile", [c = e->pos()](Machine &m) { openTile(m, c); });
            if (e->carried())
                if (const Entity *carrier = world.find(e->carrier()))
                    add(std::format("Carrier: {}", carrier->name()), [id = carrier->id()](Machine &m) { openEntity(m, id); });
            for (const Entity &h : world.held(m_id))
                add(std::format("Carrying: {}", h.name()), [id = h.id()](Machine &m) { openEntity(m, id); });
            add("Vision from here", [c = e->pos()](Machine &m) { openVision(m, c); });
            add("Put the map cursor on it", [c = e->pos()](Machine &m) {
                m.ctx().cursor = c;
                m.say(std::format("The map cursor is at {}.", c));
            });
        }
    };

    // ---------------------------------------------------------------- entity list

    class Entities : public Screen
    {
        std::string m_title;
        EntityFilter m_filter;

      public:
        explicit Entities(std::string title, EntityFilter filter = {}) : m_title(std::move(title)), m_filter(std::move(filter)) {}
        std::string title() const override { return m_title; }

        void show(Machine &m) override
        {
            std::size_t n = 0;
            const World &world = m.ctx().world;
            world.forEachEntity([&](const Entity &e) { n += !m_filter || m_filter(world, e); });
            std::println(terminal::out(), "  {} {}. Pick one for details.", n, n == 1 ? "entity" : "entities");
        }

        void build(Machine &m) override
        {
            const World &world = m.ctx().world;
            world.forEachEntity([&](const Entity &e) {
                if (m_filter && !m_filter(world, e))
                    return;
                std::string where = detail::at(e.pos());
                if (e.carried())
                    if (const Entity *carrier = world.find(e.carrier()))
                        where += std::format(" carried by {}", carrier->name());
                add(std::format("#{:<4} {:<10} '{}'  {}", e.id().index, e.name(), e.glyph(), where),
                    [id = e.id()](Machine &m) { openEntity(m, id); });
            });
        }
    };

    // ---------------------------------------------------------------------- links

    class Links : public Screen
    {
      public:
        std::string title() const override { return "Anchors, triggers and edges"; }

        void show(Machine &m) override
        {
            std::ostream &out = terminal::out();
            const TileMap &map = m.ctx().world.map();
            std::println(out, "  Anchors");
            if (map.anchors().empty())
                std::println(out, "    none");
            for (const auto &[aname, at] : map.anchors())
                std::println(out, "    {:<16} {}", aname, at);
            std::println(out, "\n  Triggers");
            if (map.triggerCount() == 0)
                std::println(out, "    none");
            for (const Trigger &t : map.triggers())
                std::println(out, "    {:<10} {}", detail::at(t.at), detail::triggerText(t));
            std::println(out, "\n  Edges (walking off a side of the map)");
            bool any = false;
            for (const Side s : {Side::West, Side::East, Side::North, Side::South})
                if (const EdgeExit *e = map.edge(s))
                {
                    std::println(out, "    {:<6} -> {} at {}", name(s), e->map, e->anchor);
                    any = true;
                }
            if (!any)
                std::println(out, "    none");
        }

        void build(Machine &m) override
        {
            const TileMap &map = m.ctx().world.map();
            for (const auto &[aname, at] : map.anchors())
                add(std::format("Anchor {} at {}", aname, at), [at](Machine &m) { openTile(m, at); });
            for (const Trigger &t : map.triggers())
                add(std::format("Trigger at {}: {}", t.at, detail::triggerText(t)), [at = t.at](Machine &m) { openTile(m, at); });
        }
    };

    // ----------------------------------------------------------------- components

    class Components : public Screen
    {
      public:
        std::string title() const override { return "Components"; }

        void show(Machine &m) override
        {
            std::println(terminal::out(),
                         "  Components are structs you attach to entities with world.add<T>().\n"
                         "  Only the ones registered with Context::addComponent are listed here.{}",
                         m.ctx().components.empty() ? "\n\n  None are registered." : "");
        }

        void build(Machine &m) override
        {
            const World &world = m.ctx().world;
            for (const ComponentInfo &info : m.ctx().components)
            {
                std::size_t n = 0;
                world.forEachEntity([&](const Entity &e) { n += info.has(world, e.id()); });
                add(std::format("{} ({} {})", info.name, n, n == 1 ? "entity" : "entities"),
                    [info](Machine &m) {
                        openEntities(m, std::format("Entities with {}", info.name),
                                     [has = info.has](const World &w, const Entity &e) { return has(w, e.id()); });
                    });
            }
        }
    };

    // ----------------------------------------------------------------- entry menu

    class Menu : public Screen
    {
      public:
        std::string title() const override { return "Inspect gridworld"; }

        void show(Machine &m) override
        {
            const TileMap &map = m.ctx().world.map();
            std::println(terminal::out(), "  A {} x {} map with {} levels. Choose what to look at.", map.width(), map.height(),
                         map.depth());
        }

        void build(Machine &) override
        {
            add("Overview", [](Machine &m) { m.push<Overview>(); });
            add("Map browser", [](Machine &m) { m.push<MapBrowser>(); });
            add("Tile kinds", [](Machine &m) { m.push<TileKinds>(); });
            add("Entities", [](Machine &m) { openEntities(m, "Entities"); });
            add("Anchors, triggers and edges", [](Machine &m) { m.push<Links>(); });
            add("Components", [](Machine &m) { m.push<Components>(); });
        }
    };

    // ------------------------------------------------------------------ the jumps

    void openEntity(Machine &m, EntityId id) { m.push<EntityDetail>(id); }
    void openTile(Machine &m, Coord c) { m.push<TileDetail>(c); }
    void openVision(Machine &m, Coord eye, int radius) { m.push<Vision>(eye, radius); }
    void openEntities(Machine &m, std::string title, EntityFilter filter)
    {
        m.push<Entities>(std::move(title), std::move(filter));
    }
}
