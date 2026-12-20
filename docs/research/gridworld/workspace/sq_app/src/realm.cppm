// Several maps, one active at a time, and the crossings between them.
//
// gridworld holds ONE map. A Realm keeps the others: it loads them by name when they are first
// needed, keeps them in memory (so a map you left is as you left it), and carries out the Exit
// events that gridworld only reports: walking off a map's edge, stepping on an exit tile,
// a train pulling out with passengers.
//
//     World world{TileMap(1, 1, 0, 0)};                  // the ACTIVE world; its address never changes
//     realm::Realm realm(world, registry, "sq_app/assets");
//     realm.start("test.map");                           // load the first map into `world`
//     realm.setFocus(player);                            // the entity the camera follows
//
//     // ...every turn, after anything moved:
//     realm::Report report = realm.process();            // carries out exits; hands back the rest
//     // report.events: named triggers (a pressure plate) for your game to handle
//     // report.mapChanged: the focus crossed into another map; `world` now holds it
//     // report.errors: text for a missing file, a missing anchor, ...
//
// An entity that crosses brings what it carries (a train brings its passengers) and its registered
// components; its handle changes, so keep track of the player with setFocus / focus(). Only the
// active map is simulated: the maps you are not in are frozen until you return.
//
// Map names are file names, looked up in the folders given (the saved-game folder first, if any).
export module realm;

import std;
import gridworld;
import worldFile;

export namespace sq::realm
{
    struct Report
    {
        std::vector<TriggerEvent> events; // everything that was not an Exit
        std::vector<std::string> errors;
        bool mapChanged{false};
    };

    class Realm
    {
        World &m_active;
        std::string m_name;
        const file::Registry &m_registry;
        std::vector<std::filesystem::path> m_dirs;
        std::map<std::string, World, std::less<>> m_stored; // loaded, not active
        EntityId m_focus;

        std::optional<std::filesystem::path> locate(const std::string &name) const
        {
            for (const auto &dir : m_dirs)
                if (std::filesystem::exists(dir / name))
                    return dir / name;
            return std::nullopt;
        }

        std::expected<World, std::string> loadFile(const std::string &name) const
        {
            const auto path = locate(name);
            if (!path)
                return std::unexpected(std::format("cannot find map '{}'", name));
            auto world = file::loadWorldFile(path->string(), m_registry);
            if (!world)
                return std::unexpected(std::format("{}: {}", name, world.error()));
            return world;
        }

        // The destination of a crossing: the active map, one in memory, or one loaded now.
        std::expected<World *, std::string> destination(const std::string &name)
        {
            if (name.empty() || name == m_name)
                return &m_active;
            if (const auto it = m_stored.find(name); it != m_stored.end())
                return &it->second;
            auto loaded = loadFile(name);
            if (!loaded)
                return std::unexpected(loaded.error());
            return &m_stored.emplace(name, std::move(*loaded)).first->second;
        }

        // Entity first, then everything it carries (and what that carries...).
        void collect(EntityId id, std::vector<EntityId> &out) const
        {
            out.push_back(id);
            for (const Entity &h : m_active.held(id))
                collect(h.id(), out);
        }

      public:
        // `active` is the world the game uses; the realm fills it. `assets` is where map names are found.
        Realm(World &active, const file::Registry &registry, std::filesystem::path assets)
            : m_active(active), m_registry(registry), m_dirs{std::move(assets)}
        {
        }

        // Forget every map in memory and load `name` fresh from its file as the active one.
        // (Maps are looked up in the original folder again, not in a saved game.)
        std::expected<void, std::string> start(const std::string &name)
        {
            m_dirs.erase(m_dirs.begin(), m_dirs.end() - 1);
            return begin(name);
        }

      private:
        std::expected<void, std::string> begin(const std::string &name)
        {
            auto loaded = loadFile(name);
            if (!loaded)
                return std::unexpected(loaded.error());
            m_stored.clear();
            m_active = std::move(*loaded);
            m_name = name;
            m_focus = NO_ENTITY;
            return {};
        }

      public:
        // Make `name` the active map: the one in memory, else its file. The old one stays in memory.
        std::expected<void, std::string> open(const std::string &name)
        {
            if (name == m_name)
                return {};
            auto next = destination(name);
            if (!next)
                return std::unexpected(next.error());
            auto it = m_stored.find(name);
            World incoming = std::move(it->second);
            m_stored.erase(it);
            m_stored.insert_or_assign(m_name, std::move(m_active));
            m_active = std::move(incoming);
            m_name = name;
            return {};
        }

        const std::string &activeName() const noexcept { return m_name; }
        World &active() noexcept { return m_active; }

        // Names of every map in memory, the active one first.
        std::vector<std::string> loaded() const
        {
            std::vector<std::string> out{m_name};
            for (const auto &[name, world] : m_stored)
                out.push_back(name);
            return out;
        }
        bool resident(std::string_view name) const { return name == m_name || m_stored.contains(name); }
        // A map in memory that is not active (nullptr if none): for tools that want to look at it.
        const World *stored(std::string_view name) const
        {
            const auto it = m_stored.find(name);
            return it == m_stored.end() ? nullptr : &it->second;
        }

        // Drops a map from memory, losing its changes. The active map cannot be unloaded.
        bool unload(std::string_view name)
        {
            const auto it = m_stored.find(name);
            if (it == m_stored.end())
                return false;
            m_stored.erase(it);
            return true;
        }

        // The entity whose map is "the map you are in". When it crosses, the realm follows it.
        void setFocus(EntityId id) noexcept { m_focus = id; }
        EntityId focus() const noexcept { return m_focus; }

        // Reads the active world's events: carries out every Exit and returns the rest. Call it after
        // anything moved (once a turn is enough).
        Report process()
        {
            Report report;
            std::string follow; // the map the focus entity went to
            EntityId followId;

            for (TriggerEvent &ev : m_active.takeEvents())
            {
                if (ev.trigger.kind != TriggerKind::Exit)
                {
                    report.events.push_back(std::move(ev));
                    continue;
                }
                const Entity *who = m_active.find(ev.who);
                if (!who || who->carried())
                    continue; // already gone, or it is a passenger
                auto dest = destination(ev.trigger.map);
                if (!dest)
                {
                    report.errors.push_back(dest.error());
                    continue;
                }
                const auto anchor = (*dest)->map().anchor(ev.trigger.name);
                if (!anchor)
                {
                    report.errors.push_back(std::format("map '{}' has no anchor '{}'",
                                                        ev.trigger.map.empty() ? m_name : ev.trigger.map, ev.trigger.name));
                    continue;
                }
                if (*dest == &m_active) // an exit to this same map is a teleport
                {
                    m_active.moveTo(ev.who, *anchor);
                    continue;
                }

                std::vector<EntityId> group;
                collect(ev.who, group);
                const auto focusAt = std::ranges::find(group, m_focus);
                auto moved = file::transfer(m_active, group, **dest, *anchor, m_registry);
                if (!moved)
                {
                    report.errors.push_back(moved.error());
                    continue;
                }
                if (focusAt != group.end())
                {
                    follow = ev.trigger.map;
                    followId = (*moved)[static_cast<std::size_t>(focusAt - group.begin())];
                }
            }

            if (followId)
            {
                if (auto opened = open(follow))
                {
                    m_focus = followId;
                    report.mapChanged = true;
                }
                else
                    report.errors.push_back(opened.error());
            }
            return report;
        }

        // --- saved games ---------------------------------------------------------------

        // Writes every map in memory into `folder` (one file per map, under its own name) plus
        // realm.txt saying which one is active.
        std::expected<void, std::string> saveAll(const std::filesystem::path &folder) const
        {
            std::error_code ec;
            std::filesystem::create_directories(folder, ec);
            if (ec)
                return std::unexpected(std::format("cannot create '{}'", folder.string()));
            auto save = [&](const std::string &name, const World &world) -> std::expected<void, std::string> {
                return file::saveWorldFile(world, m_registry, (folder / name).string());
            };
            if (auto r = save(m_name, m_active); !r)
                return r;
            for (const auto &[name, world] : m_stored)
                if (auto r = save(name, world); !r)
                    return r;
            std::ofstream index(folder / "realm.txt");
            index << "active " << m_name << '\n';
            if (!index)
                return std::unexpected(std::format("cannot write '{}'", (folder / "realm.txt").string()));
            return {};
        }

        // Loads a game written by saveAll. Maps that were not visited at the time of the save come
        // from the original folder, so the world picks up exactly where it was.
        std::expected<void, std::string> restore(const std::filesystem::path &folder)
        {
            std::ifstream index(folder / "realm.txt");
            std::string key, active;
            if (!(index >> key >> active) || key != "active")
                return std::unexpected(std::format("'{}' is not a saved game", folder.string()));
            std::vector<std::filesystem::path> dirs{folder, m_dirs.back()};
            std::swap(m_dirs, dirs); // look in the saved game first
            if (auto r = begin(active); !r)
            {
                std::swap(m_dirs, dirs);
                return r;
            }
            return {};
        }
    };
}
