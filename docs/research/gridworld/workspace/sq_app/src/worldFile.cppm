// Save and load a whole World as text: the map (see mapLoader), what the cells remember, and
// every entity with its components. The same format is what you write by hand for a level.
//
//   [map] / [legend] / [level N]   exactly as in mapLoader
//
//   [cells]                        only cells that differ from their tile kind's defaults
//   cell 3 1 0 light=200 seen=1 flags=floor,climb state=2
//
//   [entities]
//   entity 1 name="keeper" glyph="@" tex=0:16,0,16,16 x=1 y=1 z=0 priority=10
//     Keeper
//     Tint color=32
//   entity 2 name="fish" glyph="f" x=2 y=3 z=0 priority=1 carrier=1 hold=0
//     Edible nutrition=6
//
// `tex=atlas:x,y,w,h` is optional: the texture region of a Glyph (the character is always there too).
//
// Entities are numbered in the file (1, 2, ...). Components that hold an EntityId (a Mind that
// remembers food) write that number, and loading turns it back into the new entity's handle.
// `carrier=` says who carries the entity; `hold=` is its place in that inventory, oldest first.
//
// Components are your own structs, so the file needs to be told how to read and write each one.
// Do that once, with one function that lists the fields; it is used for both directions:
//
//     file::Registry reg;
//     reg.add<Hunger>("Hunger", [](auto &io, auto &h) {
//         io.field("level", h.level);
//         io.field("hungryAt", h.hungryAt);
//     });
//     reg.add<Keeper>("Keeper");               // a component with no fields
//
//     auto text = file::saveWorld(world, reg);              // std::expected<std::string, std::string>
//     auto again = file::parseWorld(*text, reg);            // std::expected<World, std::string>
//
// A field may be a bool, integer, floating point, enum, std::string, EntityId, Coord, or a
// std::vector / std::optional of those. A field missing from the file keeps its default (so old
// files still load after you add a field); an unknown field or component name is an error, which
// catches typos. Components you do not register are not saved.
//
// Errors are text with a line number: "line 12: Hunger: unknown field 'lvl'".
export module worldFile;

import std;
import gridworld;
import mapLoader;

export namespace sq::file
{
    class Writer;
    class Reader;

    namespace detail
    {
        template <class T> inline constexpr bool unsupported = false;

        template <class T> struct IsOptional : std::false_type
        {
        };
        template <class T> struct IsOptional<std::optional<T>> : std::true_type
        {
        };

        inline std::string quote(std::string_view s)
        {
            std::string out = "\"";
            for (const char c : s)
            {
                switch (c)
                {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\t': out += "\\t"; break;
                case '\r': out += "\\r"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20)
                        out += std::format("\\x{:02x}", static_cast<unsigned>(static_cast<unsigned char>(c)));
                    else
                        out += c;
                }
            }
            return out + '"';
        }

        inline bool unquote(std::string_view s, std::string &out)
        {
            if (s.size() < 2 || s.front() != '"' || s.back() != '"')
                return false;
            out.clear();
            for (std::size_t i = 1; i + 1 < s.size(); ++i)
            {
                if (s[i] != '\\')
                {
                    out += s[i];
                    continue;
                }
                if (++i + 1 > s.size() - 1)
                    return false;
                switch (s[i])
                {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                case 'x':
                {
                    unsigned v = 0;
                    if (i + 2 > s.size() - 2)
                        return false;
                    const auto [p, ec] = std::from_chars(s.data() + i + 1, s.data() + i + 3, v, 16);
                    if (ec != std::errc{} || p != s.data() + i + 3)
                        return false;
                    out += static_cast<char>(v);
                    i += 2;
                    break;
                }
                default:
                    return false;
                }
            }
            return true;
        }

        inline std::string_view trim(std::string_view s)
        {
            while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r'))
                s.remove_prefix(1);
            while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r'))
                s.remove_suffix(1);
            return s;
        }

        // Length of the value that starts at s[0]: a "string", a [list] (nesting allowed) or a word.
        inline std::size_t valueLength(std::string_view s)
        {
            if (s.empty())
                return 0;
            if (s[0] == '"')
            {
                for (std::size_t i = 1; i < s.size(); ++i)
                {
                    if (s[i] == '\\')
                        ++i;
                    else if (s[i] == '"')
                        return i + 1;
                }
                return std::string_view::npos; // unterminated
            }
            if (s[0] == '[')
            {
                int depth = 0;
                for (std::size_t i = 0; i < s.size(); ++i)
                {
                    if (s[i] == '"')
                    {
                        const std::size_t n = valueLength(s.substr(i));
                        if (n == std::string_view::npos)
                            return n;
                        i += n - 1;
                    }
                    else if (s[i] == '[')
                        ++depth;
                    else if (s[i] == ']' && --depth == 0)
                        return i + 1;
                }
                return std::string_view::npos;
            }
            const std::size_t e = s.find_first_of(" \t\r");
            return e == std::string_view::npos ? s.size() : e;
        }

        // Splits "[a,b,[c,d],\"e,f\"]" into its top-level elements.
        inline bool splitList(std::string_view s, std::vector<std::string_view> &out)
        {
            out.clear();
            if (s.size() < 2 || s.front() != '[' || s.back() != ']')
                return false;
            s = s.substr(1, s.size() - 2);
            if (trim(s).empty())
                return true;
            std::size_t start = 0;
            int depth = 0;
            for (std::size_t i = 0; i <= s.size(); ++i)
            {
                if (i < s.size() && s[i] == '"')
                {
                    const std::size_t n = valueLength(s.substr(i));
                    if (n == std::string_view::npos)
                        return false;
                    i += n - 1;
                }
                else if (i < s.size() && s[i] == '[')
                    ++depth;
                else if (i < s.size() && s[i] == ']')
                    --depth;
                else if (i == s.size() || (s[i] == ',' && depth == 0))
                {
                    out.push_back(trim(s.substr(start, i - start)));
                    start = i + 1;
                }
            }
            return depth == 0;
        }

        // "name=value name2=value2 flag" -> pairs; a bare word has an empty value and hasValue false.
        struct Token
        {
            std::string_view name;
            std::string_view value;
            bool hasValue{false};
        };

        inline bool scanTokens(std::string_view s, std::vector<Token> &out, std::string &error)
        {
            out.clear();
            for (s = trim(s); !s.empty(); s = trim(s))
            {
                const std::size_t stop = s.find_first_of("= \t\r");
                Token t;
                t.name = s.substr(0, stop);
                if (stop == std::string_view::npos || s[stop] != '=')
                {
                    s.remove_prefix(stop == std::string_view::npos ? s.size() : stop);
                    out.push_back(t);
                    continue;
                }
                s.remove_prefix(stop + 1);
                const std::size_t n = valueLength(s);
                if (n == std::string_view::npos || n == 0)
                {
                    error = std::format("bad value for '{}'", t.name);
                    return false;
                }
                t.value = s.substr(0, n);
                t.hasValue = true;
                s.remove_prefix(n);
                out.push_back(t);
            }
            return true;
        }
    }

    // Handed to your visit function while saving. Call field() for each member.
    class Writer
    {
        std::string m_text;
        const std::function<int(EntityId)> *m_refOf;

        template <class T> void put(const T &v)
        {
            if constexpr (std::same_as<T, bool>)
                m_text += v ? "true" : "false";
            else if constexpr (std::is_enum_v<T>)
                put(std::to_underlying(v));
            else if constexpr (std::is_integral_v<T> && std::is_signed_v<T>)
                m_text += std::format("{}", static_cast<long long>(v));
            else if constexpr (std::is_integral_v<T>)
                m_text += std::format("{}", static_cast<unsigned long long>(v));
            else if constexpr (std::is_floating_point_v<T>)
                m_text += std::format("{}", v);
            else if constexpr (std::convertible_to<const T &, std::string_view> && !std::same_as<T, EntityId>)
                m_text += detail::quote(std::string_view(v));
            else if constexpr (std::same_as<T, EntityId>)
                m_text += std::to_string((*m_refOf)(v));
            else if constexpr (std::same_as<T, Coord>)
                m_text += std::format("[{},{},{}]", v.x, v.y, v.z);
            else if constexpr (detail::IsOptional<T>::value)
            {
                m_text += '[';
                if (v)
                    put(*v);
                m_text += ']';
            }
            else if constexpr (std::ranges::range<T>)
            {
                m_text += '[';
                bool first = true;
                for (const auto &e : v)
                {
                    if (!first)
                        m_text += ',';
                    first = false;
                    put(e);
                }
                m_text += ']';
            }
            else
                static_assert(detail::unsupported<T>, "worldFile cannot write this field type");
        }

      public:
        explicit Writer(const std::function<int(EntityId)> &refOf) : m_refOf(&refOf) {}

        template <class T> void field(std::string_view name, const T &value)
        {
            m_text += ' ';
            m_text += name;
            m_text += '=';
            put(value);
        }
        const std::string &text() const { return m_text; }
    };

    // Handed to your visit function while loading: the same field() calls fill the struct.
    class Reader
    {
        std::vector<detail::Token> m_tokens;
        std::vector<bool> m_used;
        const std::function<std::optional<EntityId>(int)> *m_entityOf;
        std::string m_error;

        template <class T> bool get(std::string_view s, T &out)
        {
            if constexpr (std::same_as<T, bool>)
            {
                if (s != "true" && s != "false")
                    return false;
                out = s == "true";
                return true;
            }
            else if constexpr (std::is_enum_v<T>)
            {
                std::underlying_type_t<T> u{};
                if (!get(s, u))
                    return false;
                out = static_cast<T>(u);
                return true;
            }
            else if constexpr (std::is_arithmetic_v<T>)
            {
                T v{};
                const auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
                if (s.empty() || ec != std::errc{} || p != s.data() + s.size())
                    return false;
                out = v;
                return true;
            }
            else if constexpr (std::same_as<T, std::string>)
            {
                return detail::unquote(s, out);
            }
            else if constexpr (std::same_as<T, EntityId>)
            {
                int ref = 0;
                if (!get(s, ref))
                    return false;
                if (ref == 0)
                {
                    out = NO_ENTITY;
                    return true;
                }
                const auto id = (*m_entityOf)(ref);
                if (!id)
                    return false;
                out = *id;
                return true;
            }
            else if constexpr (std::same_as<T, Coord>)
            {
                std::vector<std::string_view> parts;
                if (!detail::splitList(s, parts) || parts.size() != 3)
                    return false;
                return get(parts[0], out.x) && get(parts[1], out.y) && get(parts[2], out.z);
            }
            else if constexpr (detail::IsOptional<T>::value)
            {
                std::vector<std::string_view> parts;
                if (!detail::splitList(s, parts) || parts.size() > 1)
                    return false;
                if (parts.empty())
                {
                    out.reset();
                    return true;
                }
                typename T::value_type v{};
                if (!get(parts[0], v))
                    return false;
                out = std::move(v);
                return true;
            }
            else if constexpr (requires { out.push_back(std::declval<typename T::value_type>()); })
            {
                std::vector<std::string_view> parts;
                if (!detail::splitList(s, parts))
                    return false;
                T result;
                for (const std::string_view part : parts)
                {
                    typename T::value_type v{};
                    if (!get(part, v))
                        return false;
                    result.push_back(std::move(v));
                }
                out = std::move(result);
                return true;
            }
            else
                static_assert(detail::unsupported<T>, "worldFile cannot read this field type");
        }

      public:
        Reader(std::vector<detail::Token> tokens, const std::function<std::optional<EntityId>(int)> &entityOf)
            : m_tokens(std::move(tokens)), m_used(m_tokens.size(), false), m_entityOf(&entityOf)
        {
        }

        template <class T> void field(std::string_view name, T &value)
        {
            for (std::size_t i = 0; i < m_tokens.size(); ++i)
            {
                if (m_tokens[i].name != name)
                    continue;
                m_used[i] = true;
                if (!m_tokens[i].hasValue || !get(m_tokens[i].value, value))
                    fail(std::format("bad value for field '{}'", name));
                return;
            }
        }

        // After the visit: the first problem found, including fields that nothing asked for.
        std::string error() const
        {
            if (!m_error.empty())
                return m_error;
            for (std::size_t i = 0; i < m_tokens.size(); ++i)
                if (!m_used[i])
                    return std::format("unknown field '{}'", m_tokens[i].name);
            return {};
        }

      private:
        void fail(std::string text)
        {
            if (m_error.empty())
                m_error = std::move(text);
        }
    };

    // Which components can be saved, and how.
    class Registry
    {
      public:
        struct Entry
        {
            std::string name;
            std::function<bool(const World &, EntityId)> has;
            std::function<void(const World &, EntityId, Writer &)> save;
            std::function<void(World &, EntityId, Reader &)> load;
        };

        // `visit(io, value)` calls io.field("name", value.member) for each member. Write it as a
        // generic lambda: [](auto &io, auto &v) { ... }
        template <class T, class Visit> void add(std::string name, Visit visit)
        {
            m_entries.push_back(
                {std::move(name), [](const World &w, EntityId id) { return w.has<T>(id); },
                 [visit](const World &w, EntityId id, Writer &io) { visit(io, *w.get<T>(id)); },
                 [visit](World &w, EntityId id, Reader &io) {
                     T value{};
                     visit(io, value);
                     w.add<T>(id, std::move(value));
                 }});
        }

        // A component with no fields (a tag such as Keeper).
        template <class T> void add(std::string name)
        {
            add<T>(std::move(name), [](auto &, auto &) {});
        }

        const std::vector<Entry> &entries() const { return m_entries; }
        const Entry *find(std::string_view name) const
        {
            for (const Entry &e : m_entries)
                if (e.name == name)
                    return &e;
            return nullptr;
        }

      private:
        std::vector<Entry> m_entries;
    };

    using SaveResult = std::expected<std::string, std::string>;
    using LoadResult = std::expected<World, std::string>;

    SaveResult saveWorld(const World &world, const Registry &registry);
    LoadResult parseWorld(std::string_view text, const Registry &registry);

    // Writes / reads a file. The error says if it cannot be opened or written.
    std::expected<void, std::string> saveWorldFile(const World &world, const Registry &registry, const std::string &path);
    LoadResult loadWorldFile(const std::string &path, const Registry &registry);

    // Moves entities from one World to another: each is created in `to` at the tile `at`, with its
    // registered components and who-carries-what among them, and then removed from `from`. Handles
    // that point at something outside `group` come back as none. Returns the new handles, in the
    // order of `group`. List a carrier before what it carries (a train, then its passengers).
    // Components that are not in the registry are lost, exactly as they are when saving.
    std::expected<std::vector<EntityId>, std::string> transfer(World &from, std::span<const EntityId> group, World &to, Coord at,
                                                              const Registry &registry);
}

namespace
{
    using namespace sq;
    namespace fd = sq::file::detail;

    constexpr std::array<std::pair<TileFlag, std::string_view>, 6> FLAG_NAMES{{
        {TileFlag::Blocks, "blocks"},
        {TileFlag::Opaque, "opaque"},
        {TileFlag::Liquid, "liquid"},
        {TileFlag::Hazard, "hazard"},
        {TileFlag::Floor, "floor"},
        {TileFlag::Climb, "climb"},
    }};

    // Flags without the runtime ones (Seen is written as seen=1).
    std::string flagList(TileFlag flags)
    {
        std::string text;
        for (const auto &[flag, name] : FLAG_NAMES)
            if (hasFlag(flags, flag))
                text += (text.empty() ? "" : ",") + std::string(name);
        return text.empty() ? "none" : text;
    }

    std::string fail(int line, const std::string &what)
    {
        return std::format("line {}: {}", line, what);
    }

    // ---------------------------------------------------------------------------- saving

    std::expected<std::string, std::string> saveMap(const TileMap &map)
    {
        std::string out = "[map]\n";
        out += std::format("width {}\nheight {}\n\n[legend]\n", map.width(), map.height());

        std::set<char> glyphs;
        for (std::size_t id = 1; id < map.tiles().size(); ++id)
        {
            const TileDef &d = map.tiles()[static_cast<TileId>(id)];
            const char g = d.glyph.ch(); // the character is the tile's key in the file; a texture region rides along
            if (g == ' ' || g == ';' || g == '[' || g == '\t' || g == '\r' || g == '\n')
                return std::unexpected(std::format("tile '{}': glyph '{}' cannot be written to a map file", d.name, g));
            if (!glyphs.insert(g).second)
                return std::unexpected(std::format("tile '{}': glyph '{}' is used by another tile kind", d.name, g));
            if (d.name.empty() || d.name.find_first_of("\t\r\n_") != std::string::npos)
                return std::unexpected(std::format("tile name '{}' cannot be written (it may not be empty or contain '_')", d.name));
            std::string name = d.name;
            std::ranges::replace(name, ' ', '_'); // the file format spells a space in a name as '_'
            out += std::format("{} {}", g, name);
            for (const auto &[flag, fname] : FLAG_NAMES)
                if (hasFlag(d.flags, flag))
                    out += std::format(" {}", fname);
            if (d.glyph.region())
                out += std::format(" tex={}", textureText(*d.glyph.region()));
            out += '\n';
        }

        for (int z = map.zMax(); z >= map.zMin(); --z)
        {
            std::vector<std::string> rows;
            for (int y = 0; y < map.height(); ++y)
            {
                std::string row;
                for (int x = 0; x < map.width(); ++x)
                    row += map.tiles()[map.tileId({x, y, z})].glyph.ch();
                while (!row.empty() && row.back() == ' ')
                    row.pop_back();
                rows.push_back(std::move(row));
            }
            std::size_t first = 0;
            while (first < rows.size() && rows[first].empty())
                ++first;
            std::size_t last = rows.size();
            while (last > first && rows[last - 1].empty())
                --last;
            out += first > 0 && first < rows.size() ? std::format("\n[level {} y={}]\n", z, first)
                                                    : std::format("\n[level {}]\n", z);
            for (std::size_t y = first; y < last; ++y)
                out += rows[y] + '\n';
        }

        // anchors, triggers and edges: single words only, so the file stays easy to read and write
        auto word = [](const std::string &s) { return !s.empty() && s.find_first_of(" \t\r\n;=") == std::string::npos; };
        if (!map.anchors().empty())
        {
            out += "\n[anchors]\n";
            for (const auto &[name, at] : map.anchors())
            {
                if (!word(name))
                    return std::unexpected(std::format("anchor name '{}' must be one word", name));
                out += std::format("{} {} {} {}\n", name, at.x, at.y, at.z);
            }
        }
        if (map.triggerCount() > 0)
        {
            out += "\n[triggers]\n";
            for (const Trigger &t : map.triggers())
            {
                if (!word(t.name) || (t.kind == TriggerKind::Exit && !word(t.map)))
                    return std::unexpected(std::format("trigger at {}: names must be one word", t.at));
                out += std::format("{} {} {} {}", t.at.x, t.at.y, t.at.z, name(t.kind));
                if (t.kind == TriggerKind::Exit)
                    out += std::format(" {}", t.map);
                out += std::format(" {} on={}\n", t.name, name(t.when));
            }
        }
        std::string edges;
        for (const Side side : {Side::West, Side::East, Side::North, Side::South})
            if (const EdgeExit *e = map.edge(side))
            {
                if (!word(e->map) || !word(e->anchor))
                    return std::unexpected(std::format("edge {}: names must be one word", name(side)));
                edges += std::format("{} {} {}\n", name(side), e->map, e->anchor);
            }
        if (!edges.empty())
            out += "\n[edges]\n" + edges;
        return out;
    }

    std::string saveCells(const TileMap &map)
    {
        std::string out;
        for (int z = map.zMin(); z <= map.zMax(); ++z)
            for (int y = 0; y < map.height(); ++y)
                for (int x = 0; x < map.width(); ++x)
                {
                    const Cell &c = map.at({x, y, z});
                    const TileFlag kind = map.tiles()[c.tile].flags;
                    const bool flagsChanged = (c.flags & ~RUNTIME_FLAGS) != kind;
                    const bool seen = hasFlag(c.flags, TileFlag::Seen);
                    if (!flagsChanged && !seen && c.light == 0 && c.state == 0)
                        continue;
                    out += std::format("cell {} {} {}", x, y, z);
                    if (c.light)
                        out += std::format(" light={}", c.light);
                    if (c.state)
                        out += std::format(" state={}", c.state);
                    if (seen)
                        out += " seen=1";
                    if (flagsChanged)
                        out += std::format(" flags={}", flagList(c.flags & ~RUNTIME_FLAGS));
                    out += '\n';
                }
        return out.empty() ? out : "\n[cells]\n" + out;
    }

    // ---------------------------------------------------------------------------- loading

    struct ComponentRec
    {
        int line;
        const file::Registry::Entry *entry;
        std::vector<fd::Token> tokens;
    };

    struct EntityRec
    {
        int line{0};
        int ref{0};
        std::string name;
        Glyph glyph;
        Coord pos;
        int priority{0};
        int carrierRef{0};
        int hold{0};
        EntityId id;
        std::vector<ComponentRec> components;
    };

    template <class T> bool toNumber(std::string_view s, T &out)
    {
        const auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
        return !s.empty() && ec == std::errc{} && p == s.data() + s.size();
    }

    std::expected<void, std::string> readCell(World &world, int line, std::string_view rest)
    {
        // "x y z key=value..."
        Coord c;
        std::array<int *, 3> axes{&c.x, &c.y, &c.z};
        for (int *axis : axes)
        {
            rest = fd::trim(rest);
            const std::size_t n = rest.find_first_of(" \t");
            if (!toNumber(rest.substr(0, n), *axis))
                return std::unexpected(fail(line, "cell needs three numbers: cell x y z [light=N] [state=N] [seen=1] [flags=a,b]"));
            rest = n == std::string_view::npos ? std::string_view{} : rest.substr(n);
        }
        if (!world.map().inBounds(c))
            return std::unexpected(fail(line, std::format("cell {} is outside the map", c)));
        std::vector<fd::Token> tokens;
        std::string err;
        if (!fd::scanTokens(rest, tokens, err))
            return std::unexpected(fail(line, err));
        Cell &cell = world.map().at(c);
        for (const fd::Token &t : tokens)
        {
            int n = 0;
            if (t.name == "light" && toNumber(t.value, n) && n >= 0 && n <= 255)
                cell.light = static_cast<std::uint8_t>(n);
            else if (t.name == "state" && toNumber(t.value, n) && n >= 0 && n <= 65535)
                cell.state = static_cast<std::uint16_t>(n);
            else if (t.name == "seen" && (t.value == "1" || t.value == "0"))
                cell.flags = t.value == "1" ? cell.flags | TileFlag::Seen : cell.flags & ~TileFlag::Seen;
            else if (t.name == "flags" && t.hasValue)
            {
                TileFlag flags = TileFlag::None;
                std::string_view v = t.value;
                while (!v.empty() && v != "none")
                {
                    const std::size_t comma = v.find(',');
                    const auto flag = flagByName(v.substr(0, comma));
                    if (!flag)
                        return std::unexpected(fail(line, std::format("unknown flag in '{}'", t.value)));
                    flags |= *flag;
                    v = comma == std::string_view::npos ? std::string_view{} : v.substr(comma + 1);
                }
                cell.flags = (cell.flags & RUNTIME_FLAGS) | flags;
            }
            else
                return std::unexpected(fail(line, std::format("bad cell field '{}'", t.name)));
        }
        return {};
    }

    std::expected<EntityRec, std::string> readEntity(int line, std::string_view rest)
    {
        EntityRec e;
        e.line = line;
        rest = fd::trim(rest);
        const std::size_t n = rest.find_first_of(" \t");
        if (!toNumber(rest.substr(0, n), e.ref) || e.ref < 1)
            return std::unexpected(fail(line, "entity needs a number 1 or more: entity 1 name=\"...\" glyph=\"..\" x=0 y=0 z=0"));
        std::vector<fd::Token> tokens;
        std::string err;
        if (!fd::scanTokens(n == std::string_view::npos ? std::string_view{} : rest.substr(n), tokens, err))
            return std::unexpected(fail(line, err));
        bool hasName = false, hasGlyph = false;
        std::optional<TextureRegion> texture;
        std::array<bool, 3> hasPos{};
        for (const fd::Token &t : tokens)
        {
            std::string text;
            if (t.name == "name" && fd::unquote(t.value, e.name))
                hasName = true;
            else if (t.name == "glyph" && fd::unquote(t.value, text) && text.size() == 1)
            {
                e.glyph = Glyph(text[0]);
                hasGlyph = true;
            }
            else if (t.name == "tex" && (texture = parseTexture(t.value)))
            {
            }
            else if (t.name == "x" && toNumber(t.value, e.pos.x))
                hasPos[0] = true;
            else if (t.name == "y" && toNumber(t.value, e.pos.y))
                hasPos[1] = true;
            else if (t.name == "z" && toNumber(t.value, e.pos.z))
                hasPos[2] = true;
            else if (t.name == "priority" && toNumber(t.value, e.priority))
            {
            }
            else if (t.name == "carrier" && toNumber(t.value, e.carrierRef) && e.carrierRef >= 1)
            {
            }
            else if (t.name == "hold" && toNumber(t.value, e.hold))
            {
            }
            else
                return std::unexpected(fail(line, std::format("bad entity field '{}'", t.name)));
        }
        if (!hasName || !hasGlyph || !hasPos[0] || !hasPos[1] || !hasPos[2])
            return std::unexpected(fail(line, "an entity needs name, glyph, x, y and z"));
        if (texture)
            e.glyph = Glyph::textured(e.glyph.ch(), *texture);
        return e;
    }
}

namespace sq::file
{
    SaveResult saveWorld(const World &world, const Registry &registry)
    {
        auto map = saveMap(world.map());
        if (!map)
            return map;
        std::string out = std::move(*map);
        out += saveCells(world.map());

        // Number the entities 1, 2, 3... in the order they are written.
        std::map<std::uint32_t, int> refs; // slot index -> number
        std::vector<const Entity *> order;
        world.forEachEntity([&](const Entity &e) {
            order.push_back(&e);
            refs[e.id().index] = static_cast<int>(order.size());
        });
        const std::function<int(EntityId)> refOf = [&](EntityId id) {
            const Entity *e = world.find(id);
            return e ? refs.at(id.index) : 0;
        };

        std::map<std::uint32_t, int> holdIndex; // carried entity -> position in its carrier's list, oldest = 0
        for (const Entity *carrier : order)
        {
            std::vector<EntityId> held;
            for (const Entity &h : world.held(carrier->id()))
                held.push_back(h.id());
            for (std::size_t i = 0; i < held.size(); ++i)
                holdIndex[held[i].index] = static_cast<int>(held.size() - 1 - i);
        }

        if (!order.empty())
            out += "\n[entities]\n";
        for (const Entity *e : order)
        {
            const Coord p = e->pos();
            const std::string tex = e->glyph().region() ? " tex=" + textureText(*e->glyph().region()) : std::string();
            out += std::format("entity {} name={} glyph={}{} x={} y={} z={} priority={}", refs.at(e->id().index),
                               fd::quote(e->name()), fd::quote(std::string(1, e->glyph().ch())), tex, p.x, p.y, p.z,
                               e->priority());
            if (e->carried())
                out += std::format(" carrier={} hold={}", refOf(e->carrier()), holdIndex[e->id().index]);
            out += '\n';
            for (const Registry::Entry &entry : registry.entries())
            {
                if (!entry.has(world, e->id()))
                    continue;
                Writer w(refOf);
                entry.save(world, e->id(), w);
                out += "  " + entry.name + w.text() + '\n';
            }
        }
        return out;
    }

    LoadResult parseWorld(std::string_view text, const Registry &registry)
    {
        MapEnd end;
        auto map = parseMapPrefix(text, end);
        if (!map)
            return std::unexpected(map.error());
        World world(std::move(*map));

        enum class Section { None, Cells, Entities };
        Section section = Section::None;
        std::vector<EntityRec> entities;
        std::set<int> usedRefs;

        int lineNo = end.line - 1;
        std::size_t pos = end.offset;
        while (pos < text.size())
        {
            std::size_t lineEnd = text.find('\n', pos);
            if (lineEnd == std::string_view::npos)
                lineEnd = text.size();
            const std::string_view raw = text.substr(pos, lineEnd - pos);
            pos = lineEnd + 1;
            ++lineNo;
            const std::string_view line = fd::trim(raw);
            if (line.empty() || line.front() == ';')
                continue;

            if (line.front() == '[' && line.back() == ']')
            {
                const std::string_view head = fd::trim(line.substr(1, line.size() - 2));
                if (head == "cells")
                    section = Section::Cells;
                else if (head == "entities")
                    section = Section::Entities;
                else
                    return std::unexpected(fail(lineNo, std::format("unknown section '[{}]' (after the levels only [cells] and [entities] are allowed)", head)));
                continue;
            }

            if (section == Section::Cells)
            {
                if (!line.starts_with("cell ") && !line.starts_with("cell\t"))
                    return std::unexpected(fail(lineNo, "expected: cell x y z [light=N] [state=N] [seen=1] [flags=a,b]"));
                if (auto r = readCell(world, lineNo, line.substr(5)); !r)
                    return std::unexpected(r.error());
            }
            else if (section == Section::Entities)
            {
                const bool indented = raw.front() == ' ' || raw.front() == '\t';
                if (!indented)
                {
                    if (!line.starts_with("entity ") && !line.starts_with("entity\t"))
                        return std::unexpected(fail(lineNo, "expected: entity N name=\"...\" glyph=\"..\" x=0 y=0 z=0"));
                    auto e = readEntity(lineNo, line.substr(7));
                    if (!e)
                        return std::unexpected(e.error());
                    if (!usedRefs.insert(e->ref).second)
                        return std::unexpected(fail(lineNo, std::format("entity {} appears twice", e->ref)));
                    entities.push_back(std::move(*e));
                }
                else
                {
                    if (entities.empty())
                        return std::unexpected(fail(lineNo, "a component line must follow an entity line"));
                    const std::size_t stop = line.find_first_of(" \t");
                    const std::string_view name = line.substr(0, stop);
                    const Registry::Entry *entry = registry.find(name);
                    if (!entry)
                        return std::unexpected(fail(lineNo, std::format("unknown component '{}' (register it with Registry::add)", name)));
                    std::vector<fd::Token> tokens;
                    std::string err;
                    if (!fd::scanTokens(stop == std::string_view::npos ? std::string_view{} : line.substr(stop), tokens, err))
                        return std::unexpected(fail(lineNo, std::format("{}: {}", name, err)));
                    entities.back().components.push_back({lineNo, entry, std::move(tokens)});
                }
            }
            else
                return std::unexpected(fail(lineNo, "expected [cells] or [entities]"));
        }

        // 1. every entity exists before any component is read, so references can point anywhere
        std::map<int, EntityId> byRef;
        for (EntityRec &e : entities)
        {
            e.id = world.spawn(e.name, e.glyph, e.pos, e.priority);
            if (!e.id)
                return std::unexpected(fail(e.line, std::format("entity {}: {} is outside the map", e.ref, e.pos)));
            byRef[e.ref] = e.id;
        }

        // 2. components
        const std::function<std::optional<EntityId>(int)> entityOf = [&](int ref) -> std::optional<EntityId> {
            const auto it = byRef.find(ref);
            if (it == byRef.end())
                return std::nullopt;
            return it->second;
        };
        for (const EntityRec &e : entities)
            for (const ComponentRec &c : e.components)
            {
                Reader r(c.tokens, entityOf);
                c.entry->load(world, e.id, r);
                if (const std::string err = r.error(); !err.empty())
                    return std::unexpected(fail(c.line, std::format("{}: {}", c.entry->name, err)));
            }

        // 3. inventories, oldest item first so the order comes back as it was
        std::vector<const EntityRec *> carried;
        for (const EntityRec &e : entities)
            if (e.carrierRef)
                carried.push_back(&e);
        std::ranges::stable_sort(carried, {}, &EntityRec::hold);
        for (const EntityRec *e : carried)
        {
            const auto it = byRef.find(e->carrierRef);
            if (it == byRef.end())
                return std::unexpected(fail(e->line, std::format("entity {}: carrier {} does not exist", e->ref, e->carrierRef)));
            if (!world.pickUp(it->second, e->id))
                return std::unexpected(fail(e->line, std::format("entity {} cannot be carried by entity {} (same tile needed, no cycles)", e->ref, e->carrierRef)));
        }
        return world;
    }

    std::expected<std::vector<EntityId>, std::string> transfer(World &from, std::span<const EntityId> group, World &to, Coord at,
                                                              const Registry &registry)
    {
        if (!to.map().inBounds(at))
            return std::unexpected(std::format("{} is outside the destination map", at));
        std::map<std::uint32_t, int> refs; // slot index -> position in the group, 1-based
        for (std::size_t i = 0; i < group.size(); ++i)
        {
            if (!from.find(group[i]))
                return std::unexpected("an entity to transfer no longer exists");
            refs[group[i].index] = static_cast<int>(i) + 1;
        }
        const std::function<int(EntityId)> refOf = [&](EntityId id) {
            const auto it = refs.find(id.index);
            return it != refs.end() && from.find(id) ? it->second : 0;
        };

        std::vector<EntityId> made;
        auto undo = [&] {
            for (auto it = made.rbegin(); it != made.rend(); ++it)
                to.despawn(*it);
        };
        for (const EntityId id : group)
        {
            const Entity *e = from.find(id);
            const EntityId copy = to.spawn(e->name(), e->glyph(), at, e->priority());
            if (!copy)
            {
                undo();
                return std::unexpected("could not create the entity in the destination map");
            }
            made.push_back(copy);
        }
        const std::function<std::optional<EntityId>(int)> entityOf = [&](int ref) -> std::optional<EntityId> {
            if (ref < 1 || static_cast<std::size_t>(ref) > made.size())
                return std::nullopt;
            return made[static_cast<std::size_t>(ref) - 1];
        };
        for (std::size_t i = 0; i < group.size(); ++i)
            for (const Registry::Entry &entry : registry.entries())
            {
                if (!entry.has(from, group[i]))
                    continue;
                Writer w(refOf);
                entry.save(from, group[i], w);
                std::vector<fd::Token> tokens;
                std::string err;
                if (!fd::scanTokens(w.text(), tokens, err))
                {
                    undo();
                    return std::unexpected(std::format("{}: {}", entry.name, err));
                }
                Reader r(std::move(tokens), entityOf);
                entry.load(to, made[i], r);
                if (const std::string problem = r.error(); !problem.empty())
                {
                    undo();
                    return std::unexpected(std::format("{}: {}", entry.name, problem));
                }
            }

        // who carries what, oldest item first so the order is kept
        for (std::size_t i = 0; i < group.size(); ++i)
        {
            std::vector<EntityId> held;
            for (const Entity &h : from.held(group[i]))
                held.push_back(h.id());
            for (auto it = held.rbegin(); it != held.rend(); ++it)
            {
                const auto ref = refs.find(it->index);
                if (ref != refs.end())
                    to.pickUp(made[i], made[static_cast<std::size_t>(ref->second) - 1]);
            }
        }

        // what a carrier holds would be dropped when it despawns, so remove the carried ones first
        for (auto it = group.rbegin(); it != group.rend(); ++it)
            from.despawn(*it);
        return made;
    }

    std::expected<void, std::string> saveWorldFile(const World &world, const Registry &registry, const std::string &path)
    {
        auto text = saveWorld(world, registry);
        if (!text)
            return std::unexpected(text.error());
        std::ofstream out(path, std::ios::binary);
        if (!out)
            return std::unexpected(std::format("cannot write '{}'", path));
        out << *text;
        out.flush();
        if (!out)
            return std::unexpected(std::format("cannot write '{}'", path));
        return {};
    }

    LoadResult loadWorldFile(const std::string &path, const Registry &registry)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in)
            return std::unexpected(std::format("cannot open '{}'", path));
        std::ostringstream text;
        text << in.rdbuf();
        return parseWorld(text.str(), registry);
    }
}
