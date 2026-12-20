// How the world looks in a terminal.
//
// The gridworld module knows nothing about screens. This module reads the world
// through its public queries and draws it with the terminal module.
//
//   Tint        a component: give an entity one to choose its color on screen.
//   look()      pure: what one tile looks like (glyph + color). No printing.
//   level()     draws one z-level using look().
//   tile()      one line of facts about one tile.
//   heading()   a section title.
export module view;

import std;
import gridworld;
import terminal;

export namespace sq::view
{
    // Attach with world.add<view::Tint>(id, {terminal::Color::Cyan}). No Tint: default color.
    struct Tint
    {
        terminal::Color color{terminal::Color::Default};
    };

    struct Look
    {
        Glyph glyph; // a graphical renderer reads glyph.region(); the terminal draws glyph.ch()
        terminal::Color color;
    };

    struct LevelStyle
    {
        bool fog{false};  // draw tiles the player has not seen as blanks
        bool color{true}; // false: plain text (for logs and pipes)
        std::optional<Coord> cursor{}; // draw this tile in reverse video (its z should be the level shown)
        // Draw only what `eye` can see within `eyeRadius`; everything else is its terrain, in gray.
        std::optional<Coord> eye{};
        int eyeRadius{5};
    };

    // What is drawn at c. The entity with the highest priority wins, else the terrain.
    // Terrain color comes from its flags, so new tile kinds are colored without touching
    // this function; an entity's color comes from its Tint component.
    Look look(const World &world, Coord c)
    {
        const auto here = world.at(c);

        if (const Entity *e = here.top())
        {
            const Tint *tint = world.get<Tint>(*e);
            return {e->glyph(), tint ? tint->color : terminal::Color::Default};
        }

        const TileFlag flags = here.flags();
        terminal::Color color = terminal::Color::Default;
        if (hasFlag(flags, TileFlag::Liquid))
            color = terminal::Color::Blue;
        else if (hasFlag(flags, TileFlag::Blocks))
            color = terminal::Color::Gray;
        else if (hasFlag(flags, TileFlag::Climb))
            color = terminal::Color::Magenta;
        return {here.terrain().glyph, color};
    }

    void heading(std::string_view title)
    {
        terminal::bold();
        std::println(terminal::out(), "\n== {}", title);
        terminal::resetColor();
    }

    // Is c within `radius` of the eye (on the same level) and in its line of sight?
    bool inSight(const TileMap &map, Coord eye, int radius, Coord c)
    {
        const int dx = c.x < eye.x ? eye.x - c.x : c.x - eye.x;
        const int dy = c.y < eye.y ? eye.y - c.y : c.y - eye.y;
        const int dz = c.z < eye.z ? eye.z - c.z : c.z - eye.z;
        return dx <= radius && dy <= radius && dz <= radius && map.canSee(eye, c);
    }

    // Draws one z-level, one row per line.
    void level(const World &world, int z, LevelStyle style = {})
    {
        const TileMap &map = world.map();
        std::ostream &out = terminal::out();
        for (int y = 0; y < map.height(); ++y)
        {
            for (int x = 0; x < map.width(); ++x)
            {
                const Coord c{x, y, z};
                if (style.fog && !map.seen(c))
                {
                    std::print(out, " ");
                    continue;
                }
                Look l = look(world, c);
                if (style.eye && !inSight(map, *style.eye, style.eyeRadius, c))
                    l = {map.terrain(c).glyph, terminal::Color::Gray};
                const bool atCursor = style.cursor && *style.cursor == c;
                if (style.color)
                    terminal::setColor(l.color);
                if (atCursor)
                    terminal::reverse();
                std::print(out, "{}", l.glyph.ch());
                if (atCursor)
                    terminal::resetColor();
            }
            if (style.color)
                terminal::resetColor();
            std::println(out, "");
        }
    }

    // "blocks, opaque, seen": the names of the flags that are set ("none" if no flag is set).
    std::string flagNames(TileFlag flags)
    {
        constexpr std::array<std::pair<TileFlag, std::string_view>, 7> names{{
            {TileFlag::Blocks, "blocks"},
            {TileFlag::Opaque, "opaque"},
            {TileFlag::Liquid, "liquid"},
            {TileFlag::Hazard, "hazard"},
            {TileFlag::Floor, "floor"},
            {TileFlag::Climb, "climb"},
            {TileFlag::Seen, "seen"},
        }};
        std::string text;
        for (const auto &[flag, name] : names)
            if (hasFlag(flags, flag))
                text += text.empty() ? std::string(name) : ", " + std::string(name);
        return text.empty() ? "none" : text;
    }

    // "(3,1,0) floor  [floor]  light 200  here: key, potion"
    void tile(const World &world, Coord c)
    {
        const auto here = world.at(c);

        std::string things;
        for (const Entity &e : here.entities())
            things += things.empty() ? e.name() : ", " + e.name();

        std::println(terminal::out(), "{} {}  [{}]  light {}  here: {}", c, here.terrain().name, flagNames(here.flags()),
                     here.light(), things.empty() ? "nothing" : things);
    }
}
