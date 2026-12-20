import mapLoader;
import gridworld;
import std;
#include "check.h"

using namespace sq;

static constexpr std::string_view TWO_LEVELS = R"(
; a comment
[legend]
. floor floor
# wall   blocks opaque
> stairs floor climb
~ pool_water blocks liquid

[level 0]
#####
#.>~#
#####

[level -1]
..
)";

static void parses()
{
    auto r = parseMap(TWO_LEVELS);
    CHECK(r.has_value());
    if (!r)
        return;
    TileMap &m = *r;
    CHECK(m.width() == 5 && m.height() == 3);
    CHECK(m.zMin() == -1 && m.zMax() == 0);
    CHECK(m.terrain({0, 0, 0}).name == "wall");
    CHECK(m.blocked({0, 0, 0}) && m.opaque({0, 0, 0}));
    CHECK(m.terrain({2, 1, 0}).name == "stairs" && hasFlag(m.flags({2, 1, 0}), TileFlag::Climb));
    CHECK(m.terrain({3, 1, 0}).name == "pool water"); // '_' becomes a space
    CHECK(hasFlag(m.flags({3, 1, 0}), TileFlag::Liquid));
    CHECK(m.standable({1, 1, 0}));
    CHECK(m.terrain({0, 0, -1}).name == "floor" && m.terrain({1, 0, -1}).name == "floor");
    CHECK(m.tileId({4, 0, -1}) == NO_TILE); // padded with air
    CHECK(m.tileId({0, 2, -1}) == NO_TILE);
}

static void gapsAndOrder()
{
    auto r = parseMap("[legend]\n. floor floor\n[level 2]\n.\n[level -1]\n.\n");
    CHECK(r.has_value());
    if (!r)
        return;
    CHECK(r->zMin() == -1 && r->zMax() == 2);
    CHECK(r->tileId({0, 0, 0}) == NO_TILE && r->tileId({0, 0, 1}) == NO_TILE); // skipped levels are air
    CHECK(r->terrain({0, 0, 2}).name == "floor");
}

static std::string errorOf(std::string_view text)
{
    auto r = parseMap(text);
    return r ? std::string("(no error)") : r.error();
}

static void errors()
{
    CHECK(errorOf("") == "no [level N] blocks found");
    CHECK(errorOf("[legend]\n# wall blokcs\n[level 0]\n#\n") == "line 2: unknown flag 'blokcs'");
    CHECK(errorOf("[legend]\n. a\n. b\n[level 0]\n.\n") == "line 3: glyph '.' is defined twice");
    CHECK(errorOf("[legend]\n. floor floor\n[level 0]\n.\n[level 0]\n.\n") == "line 5: level 0 appears twice");
    CHECK(errorOf("[legend]\n. floor floor\n[level x]\n.\n").starts_with("line 3: bad level header"));
    CHECK(errorOf("[legend]\n. floor floor\n[level 0]\n..\n.?\n") == "line 5: column 2: '?' is not in the legend");
    CHECK(errorOf("[wat]\n").starts_with("line 1: unknown section"));
    CHECK(errorOf("stray\n").starts_with("line 1:"));
    CHECK(errorOf("[legend]\n.floor\n").starts_with("line 2:"));
}

static void windowsLineEndings()
{
    auto r = parseMap("[legend]\r\n. floor floor\r\n[level 0]\r\n..\r\n..\r\n");
    CHECK(r.has_value() && r->width() == 2 && r->height() == 2);
}

static void missingFile()
{
    auto r = loadMapFile("/definitely/not/here.map");
    CHECK(!r && r.error().contains("cannot open"));
}

static void sizeAndOffset()
{
    // [map] sets a minimum size; [level N y=K] says where the first row listed sits
    auto r = parseMap("[map]\nwidth 6\nheight 5\n[legend]\n. floor floor\n[level 0 y=2]\n..\n");
    CHECK(r.has_value());
    if (!r)
        return;
    CHECK(r->width() == 6 && r->height() == 5);
    CHECK(r->tileId({0, 2, 0}) != NO_TILE && r->tileId({0, 0, 0}) == NO_TILE);
    CHECK(errorOf("[legend]\n. f floor\n[level 0 y=-1]\n.\n").starts_with("line 3: bad level header"));
    CHECK(errorOf("[legend]\n. f floor\n[level 0 x=1]\n.\n").starts_with("line 3: bad level header"));
    CHECK(errorOf("[map]\nwidth wide\n").contains("[map] takes"));
}

static void stopsAtWorldSections()
{
    const std::string text = "[legend]\n. f floor\n[level 0]\n..\n[cells]\ncell 0 0 0 light=9\n";
    MapEnd end;
    auto r = parseMapPrefix(text, end);
    CHECK(r.has_value() && r->width() == 2);
    CHECK(end.line == 5 && text.substr(end.offset).starts_with("[cells]"));
    const std::string plain = "[legend]\n. f floor\n[level 0]\n.\n";
    auto none = parseMapPrefix(plain, end);
    CHECK(none.has_value() && end.offset == plain.size()); // no extra sections: it read everything
}

int main()
{
    parses();
    gapsAndOrder();
    errors();
    windowsLineEndings();
    missingFile();
    sizeAndOffset();
    stopsAtWorldSections();
    return finish("maploader_test");
}
