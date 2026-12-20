// Builds a TileMap from text.
//
//   ; a comment (outside level blocks)
//   [legend]
//   . floor  floor              glyph  name  flags...
//   # wall   blocks opaque
//   ~ water  blocks liquid
//   > stairs floor climb
//   # wall blocks opaque tex=0:16,0,16,16     optional texture region: atlas:x,y,w,h (the glyph stays the key)
//
//   [level 0]                   one block per z-level, rows top to bottom
//   #######
//   #..>..#
//   #######
//
//   [level -1]
//   ...
//
// Optional, written by saveWorld so a saved map comes back exactly:
//   [map]                       a minimum size, for maps whose last rows/columns are all air
//   width 18
//   height 8
//   [level 0 y=2]               the first row listed is row 2 (rows above it are air)
//   [anchors]                   named spots, so links never need coordinates lined up by hand
//   cellar_stairs 12 4 -1       name x y z
//   [triggers]                  things that happen on a tile:  x y z kind args [on=when]
//   13 3 0 link cellar_stairs   to an anchor in this map (stairs, doors); default on=use
//   9 2 0 exit town.map gate    to an anchor in another map; default on=enter
//   5 1 0 named creak           a name for the game to react to; default on=enter
//   [edges]                     where walking off a side of the map leads:  side map anchor
//   east town.map west_gate     (west east north south)
// `on=` is enter, leave or use. Names are single words. See the Trigger type in gridworld.
//
// A world file continues after the levels with [cells] and [entities] sections (see worldFile);
// parseMap reads the map part and stops there.
//
// Flags: blocks opaque liquid hazard floor climb. A space in a row is empty air.
// Levels may come in any order and may be skipped (skipped levels are air). Rows may be
// shorter than the widest row (padded with air). Blank lines at the start or end of a
// level are ignored; blank lines inside a level are rows of air.
//
// Errors come back as text with a line number, e.g. "line 7: unknown flag 'blokcs'".
export module mapLoader;

import std;
import gridworld;

export namespace sq
{
    using MapResult = std::expected<TileMap, std::string>;

    MapResult parseMap(std::string_view text);

    // Where parseMapPrefix stopped: the first line of a [cells] or [entities] section, or the end.
    struct MapEnd
    {
        std::size_t offset{0}; // byte offset of that line in the text
        int line{1};           // its 1-based line number
    };
    MapResult parseMapPrefix(std::string_view text, MapEnd &end);

    // A flag from its lower-case name ("blocks", "climb"...), or nothing.
    std::optional<TileFlag> flagByName(std::string_view name);

    // Texture regions are written "atlas:x,y,w,h", for example "0:16,0,16,16".
    std::optional<TextureRegion> parseTexture(std::string_view text);
    std::string textureText(const TextureRegion &region);

    // Reads a file and parses it. The error text says if the file cannot be opened.
    MapResult loadMapFile(const std::string &path);
}

namespace
{
    using sq::TileFlag;

    std::string_view trim(std::string_view s)
    {
        while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r'))
            s.remove_prefix(1);
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r'))
            s.remove_suffix(1);
        return s;
    }

    std::vector<std::string_view> words(std::string_view s)
    {
        std::vector<std::string_view> out;
        for (s = trim(s); !s.empty(); s = trim(s))
        {
            const std::size_t e = s.find_first_of(" \t");
            out.push_back(s.substr(0, e));
            s = e == std::string_view::npos ? std::string_view{} : s.substr(e);
        }
        return out;
    }

    std::string_view stripCR(std::string_view s)
    {
        if (!s.empty() && s.back() == '\r')
            s.remove_suffix(1);
        return s;
    }

}

namespace sq
{
    std::optional<TextureRegion> parseTexture(std::string_view text)
    {
        std::array<int, 5> n{};
        for (std::size_t i = 0; i < n.size(); ++i)
        {
            const char sep = i == 0 ? ':' : ',';
            const std::size_t end = i + 1 == n.size() ? text.size() : text.find(sep);
            if (end == std::string_view::npos || end == 0)
                return std::nullopt;
            const std::string_view part = text.substr(0, end);
            const auto [p, ec] = std::from_chars(part.data(), part.data() + part.size(), n[i]);
            if (ec != std::errc{} || p != part.data() + part.size() || n[i] < 0 || n[i] > 65535)
                return std::nullopt;
            text = i + 1 == n.size() ? std::string_view{} : text.substr(end + 1);
        }
        const auto u = [&](std::size_t i) { return static_cast<std::uint16_t>(n[i]); };
        return TextureRegion{u(0), u(1), u(2), u(3), u(4)};
    }

    std::string textureText(const TextureRegion &r)
    {
        return std::format("{}:{},{},{},{}", r.atlas, r.x, r.y, r.w, r.h);
    }

    std::optional<TileFlag> flagByName(std::string_view w)
    {
        std::string lower(w);
        std::ranges::transform(lower, lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (lower == "blocks")
            return TileFlag::Blocks;
        if (lower == "opaque")
            return TileFlag::Opaque;
        if (lower == "liquid")
            return TileFlag::Liquid;
        if (lower == "hazard")
            return TileFlag::Hazard;
        if (lower == "floor")
            return TileFlag::Floor;
        if (lower == "climb")
            return TileFlag::Climb;
        return std::nullopt;
    }
}

namespace
{
    using sq::TileFlag;

    struct Level
    {
        int z{0};
        int firstLine{0};
        int yOffset{0}; // [level N y=K]
        std::vector<std::string> rows;
    };

    std::string fail(int line, const std::string &what) { return std::format("line {}: {}", line, what); }
}

namespace sq
{
    MapResult parseMap(std::string_view text)
    {
        MapEnd ignored;
        return parseMapPrefix(text, ignored);
    }

    MapResult parseMapPrefix(std::string_view text, MapEnd &end)
    {
        enum class Section { None, Legend, Level, Size, Anchors, Triggers, Edges };
        struct Placed
        {
            int line;
            Coord at;
            Trigger trigger;
        };
        struct NamedAnchor
        {
            int line;
            std::string name;
            Coord at;
        };
        struct EdgeLine
        {
            int line;
            Side side;
            EdgeExit exit;
        };
        std::vector<NamedAnchor> anchorLines;
        std::vector<Placed> triggerLines;
        std::vector<EdgeLine> edgeLines;
        int minWidth = 0;
        int minHeight = 0;
        end = {text.size(), 1};
        Section section = Section::None;

        TileSet tileSet; // the legend's tile kinds, moved into the map once its size is known
        std::map<char, TileId> legend;
        std::vector<Level> levels;

        int lineNo = 0;
        std::size_t pos = 0;
        while (pos <= text.size())
        {
            const std::size_t lineStart = pos;
            std::size_t lineEnd = text.find('\n', pos);
            if (lineEnd == std::string_view::npos)
                lineEnd = text.size();
            const std::string_view raw = stripCR(text.substr(pos, lineEnd - pos));
            pos = lineEnd + 1;
            ++lineNo;
            const std::string_view line = trim(raw);

            // section headers
            if (!line.empty() && line.front() == '[' && line.back() == ']')
            {
                const std::string_view head = trim(line.substr(1, line.size() - 2));
                if (head == "legend")
                {
                    section = Section::Legend;
                    continue;
                }
                if (head == "map")
                {
                    section = Section::Size;
                    continue;
                }
                if (head == "anchors" || head == "triggers" || head == "edges")
                {
                    section = head == "anchors" ? Section::Anchors : head == "triggers" ? Section::Triggers : Section::Edges;
                    continue;
                }
                if (head == "cells" || head == "entities")
                {
                    end = {lineStart, lineNo}; // the rest of the file belongs to worldFile
                    break;
                }
                if (head.starts_with("level"))
                {
                    std::string_view num = trim(head.substr(5));
                    int yOffset = 0;
                    bool bad = false;
                    if (const std::size_t sp = num.find_first_of(" \t"); sp != std::string_view::npos)
                    {
                        const std::string_view attr = trim(num.substr(sp));
                        num = num.substr(0, sp);
                        if (!attr.starts_with("y="))
                            bad = true;
                        else
                        {
                            const auto [yp, yec] = std::from_chars(attr.data() + 2, attr.data() + attr.size(), yOffset);
                            bad = yec != std::errc{} || yp != attr.data() + attr.size() || yOffset < 0;
                        }
                    }
                    int z = 0;
                    const auto [p, ec] = std::from_chars(num.data(), num.data() + num.size(), z);
                    if (bad || num.empty() || ec != std::errc{} || p != num.data() + num.size())
                        return std::unexpected(
                            fail(lineNo, std::format("bad level header '[{}]'; expected [level N] or [level N y=K]", head)));
                    for (const Level &l : levels)
                        if (l.z == z)
                            return std::unexpected(fail(lineNo, std::format("level {} appears twice", z)));
                    levels.push_back({z, lineNo, yOffset, {}});
                    section = Section::Level;
                    continue;
                }
                if (section != Section::Level) // inside a level, '[' may be a tile glyph
                    return std::unexpected(fail(lineNo, std::format("unknown section '[{}]'", head)));
            }

            if (section == Section::Level)
            {
                levels.back().rows.emplace_back(raw);
                continue;
            }

            if (line.empty() || line.front() == ';')
                continue;

            if (section == Section::None)
                return std::unexpected(fail(lineNo, "expected [legend] or [level N]"));

            if (section == Section::Anchors || section == Section::Triggers || section == Section::Edges)
            {
                const std::vector<std::string_view> w = words(line);
                auto number = [&](std::string_view s, int &out) {
                    const auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
                    return ec == std::errc{} && p == s.data() + s.size();
                };
                if (section == Section::Anchors)
                {
                    NamedAnchor a{lineNo, std::string(w[0]), {}};
                    if (w.size() != 4 || !number(w[1], a.at.x) || !number(w[2], a.at.y) || !number(w[3], a.at.z))
                        return std::unexpected(fail(lineNo, "an anchor is: name x y z"));
                    for (const NamedAnchor &other : anchorLines)
                        if (other.name == a.name)
                            return std::unexpected(fail(lineNo, std::format("anchor '{}' is defined twice", a.name)));
                    anchorLines.push_back(std::move(a));
                }
                else if (section == Section::Edges)
                {
                    EdgeLine e{lineNo, Side::West, {}};
                    const bool known = w[0] == "west" || w[0] == "east" || w[0] == "north" || w[0] == "south";
                    if (w.size() != 3 || !known)
                        return std::unexpected(fail(lineNo, "an edge is: west|east|north|south map anchor"));
                    e.side = w[0] == "west" ? Side::West : w[0] == "east" ? Side::East : w[0] == "north" ? Side::North : Side::South;
                    e.exit = {std::string(w[1]), std::string(w[2])};
                    for (const EdgeLine &other : edgeLines)
                        if (other.side == e.side)
                            return std::unexpected(fail(lineNo, std::format("edge '{}' is defined twice", w[0])));
                    edgeLines.push_back(std::move(e));
                }
                else
                {
                    const char *usage = "a trigger is: x y z link|exit|named args [on=enter|leave|use]";
                    Placed p{lineNo, {}, {}};
                    if (w.size() < 5 || !number(w[0], p.at.x) || !number(w[1], p.at.y) || !number(w[2], p.at.z))
                        return std::unexpected(fail(lineNo, usage));
                    std::optional<TriggerWhen> when;
                    std::vector<std::string_view> args;
                    for (std::size_t i = 4; i < w.size(); ++i)
                    {
                        if (w[i].starts_with("on="))
                        {
                            const std::string_view v = w[i].substr(3);
                            if (v == "enter")
                                when = TriggerWhen::Enter;
                            else if (v == "leave")
                                when = TriggerWhen::Leave;
                            else if (v == "use")
                                when = TriggerWhen::Use;
                            else
                                return std::unexpected(fail(lineNo, std::format("unknown moment 'on={}' (enter, leave or use)", v)));
                        }
                        else
                            args.push_back(w[i]);
                    }
                    if (w[3] == "link" && args.size() == 1)
                        p.trigger = {TriggerKind::Link, when.value_or(TriggerWhen::Use), std::string(args[0]), {}, p.at};
                    else if (w[3] == "exit" && args.size() == 2)
                        p.trigger = {TriggerKind::Exit, when.value_or(TriggerWhen::Enter), std::string(args[1]), std::string(args[0]), p.at};
                    else if (w[3] == "named" && args.size() == 1)
                        p.trigger = {TriggerKind::Named, when.value_or(TriggerWhen::Enter), std::string(args[0]), {}, p.at};
                    else
                        return std::unexpected(fail(lineNo, usage));
                    triggerLines.push_back(std::move(p));
                }
                continue;
            }

            if (section == Section::Size)
            {
                const std::size_t sp = line.find_first_of(" \t");
                const std::string_view key = line.substr(0, sp);
                const std::string_view val = sp == std::string_view::npos ? std::string_view{} : trim(line.substr(sp));
                int n = 0;
                const auto [p, ec] = std::from_chars(val.data(), val.data() + val.size(), n);
                if ((key != "width" && key != "height") || val.empty() || ec != std::errc{} || p != val.data() + val.size() ||
                    n < 0)
                    return std::unexpected(fail(lineNo, "[map] takes 'width N' and 'height N'"));
                (key == "width" ? minWidth : minHeight) = n;
                continue;
            }

            // legend line: glyph name flags...
            const char glyph = line.front();
            std::string_view rest = trim(line.substr(1));
            if (rest.empty() || line.size() < 2 || (line[1] != ' ' && line[1] != '\t'))
                return std::unexpected(fail(lineNo, "legend line needs: glyph name [flags...]"));
            if (glyph == ' ')
                return std::unexpected(fail(lineNo, "a space is always empty air and cannot be redefined"));
            if (legend.contains(glyph))
                return std::unexpected(fail(lineNo, std::format("glyph '{}' is defined twice", glyph)));

            const std::size_t nameEnd = rest.find_first_of(" \t");
            std::string name(rest.substr(0, nameEnd));
            std::ranges::replace(name, '_', ' ');
            TileFlag flags = TileFlag::None;
            std::optional<TextureRegion> texture;
            if (nameEnd != std::string_view::npos)
            {
                std::string_view words = trim(rest.substr(nameEnd));
                while (!words.empty())
                {
                    const std::size_t e = words.find_first_of(" \t");
                    const std::string_view word = words.substr(0, e);
                    if (word.starts_with("tex="))
                    {
                        texture = parseTexture(word.substr(4));
                        if (!texture)
                            return std::unexpected(
                                fail(lineNo, std::format("bad texture '{}'; expected tex=atlas:x,y,w,h", word.substr(4))));
                        words = e == std::string_view::npos ? std::string_view{} : trim(words.substr(e));
                        continue;
                    }
                    const auto flag = flagByName(word);
                    if (!flag)
                        return std::unexpected(fail(lineNo, std::format("unknown flag '{}'", word)));
                    flags |= *flag;
                    words = e == std::string_view::npos ? std::string_view{} : trim(words.substr(e));
                }
            }
            legend[glyph] = tileSet.add({std::move(name), texture ? Glyph::textured(glyph, *texture) : Glyph(glyph), flags});
        }

        if (levels.empty())
            return std::unexpected("no [level N] blocks found");

        // Trim blank rows at the start and end of each level, then find the overall size.
        int width = minWidth;
        int height = minHeight;
        int zMin = levels.front().z;
        int zMax = levels.front().z;
        for (Level &l : levels)
        {
            while (!l.rows.empty() && trim(l.rows.back()).empty())
                l.rows.pop_back();
            std::size_t lead = 0;
            while (lead < l.rows.size() && trim(l.rows[lead]).empty())
                ++lead;
            l.rows.erase(l.rows.begin(), l.rows.begin() + static_cast<std::ptrdiff_t>(lead));
            l.firstLine += 1 + static_cast<int>(lead);
            for (const std::string &r : l.rows)
                width = std::max(width, static_cast<int>(r.size()));
            height = std::max(height, l.yOffset + static_cast<int>(l.rows.size()));
            zMin = std::min(zMin, l.z);
            zMax = std::max(zMax, l.z);
        }
        if (width == 0 || height == 0)
            return std::unexpected("the levels have no rows");

        TileMap map(width, height, zMin, zMax);
        map.tiles() = std::move(tileSet);

        for (const Level &l : levels)
            for (std::size_t y = 0; y < l.rows.size(); ++y)
                for (std::size_t x = 0; x < l.rows[y].size(); ++x)
                {
                    const char g = l.rows[y][x];
                    if (g == ' ')
                        continue; // air
                    const auto it = legend.find(g);
                    if (it == legend.end())
                        return std::unexpected(
                            fail(l.firstLine + static_cast<int>(y),
                                 std::format("column {}: '{}' is not in the legend", x + 1, g)));
                    map.setTile({static_cast<int>(x), static_cast<int>(y) + l.yOffset, l.z}, it->second);
                }

        for (const NamedAnchor &a : anchorLines)
            if (!map.setAnchor(a.name, a.at))
                return std::unexpected(fail(a.line, std::format("anchor '{}' at {} is outside the map", a.name, a.at)));
        for (const Placed &p : triggerLines)
        {
            if (p.trigger.kind == TriggerKind::Link && !map.anchor(p.trigger.name))
                return std::unexpected(fail(p.line, std::format("link to unknown anchor '{}'", p.trigger.name)));
            if (!map.addTrigger(p.at, p.trigger))
                return std::unexpected(fail(p.line, std::format("trigger at {} is outside the map", p.at)));
        }
        for (const EdgeLine &e : edgeLines)
            map.setEdge(e.side, e.exit);
        return map;
    }

    MapResult loadMapFile(const std::string &path)
    {
        std::ifstream in(path);
        if (!in)
            return std::unexpected(std::format("cannot open '{}'", path));
        std::ostringstream text;
        text << in.rdbuf();
        return parseMap(text.str());
    }
}
