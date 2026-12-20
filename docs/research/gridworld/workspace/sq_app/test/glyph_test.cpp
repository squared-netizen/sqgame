// Glyph: a character, optionally with a texture region.
import gridworld;
import mapLoader;
import worldFile;
import view;
import inspector;
import terminal;
import std;
#include "check.h"

using namespace sq;

static void basics()
{
    const Glyph plain = '@';
    CHECK(plain.ch() == '@' && !plain.isTextured() && !plain.region());
    CHECK(plain == '@'); // a char converts
    CHECK(Glyph{}.ch() == '?');

    const TextureRegion r{.atlas = 2, .x = 16, .y = 32, .w = 8, .h = 8};
    const Glyph t = Glyph::textured('@', r);
    CHECK(t.ch() == '@' && t.isTextured() && *t.region() == r);
    CHECK(t != plain); // same character, different picture
    CHECK(t == Glyph::textured('@', r));
    CHECK(std::format("{}", t) == "@");
    CHECK(std::format("[{:>3}]", plain) == "[  @]");
}

static void onTilesAndEntities()
{
    const TextureRegion r{0, 0, 16, 16, 16};
    TileMap map(3, 3, 0, 0);
    const TileId wall = map.tiles().add({"wall", Glyph::textured('#', r), TileFlag::Blocks});
    const TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor}); // plain chars still work
    map.fillLevel(0, floor);
    map.setTile({1, 1, 0}, wall);
    World w(std::move(map));
    CHECK(w.map().terrain({1, 1, 0}).glyph.region() == r);
    CHECK(!w.map().terrain({0, 0, 0}).glyph.region());

    const EntityId a = w.spawn("a", Glyph::textured('a', r), {0, 0, 0});
    const EntityId b = w.spawn("b", 'b', {2, 2, 0});
    CHECK(w.find(a)->glyph().region() == r && w.find(b)->glyph() == 'b');

    // the view hands the whole glyph to whoever draws: a renderer can use the region,
    // the terminal prints the character
    CHECK(view::look(w, {0, 0, 0}).glyph.region() == r);
    CHECK(view::look(w, {1, 1, 0}).glyph.region() == r);
    CHECK(view::look(w, {2, 2, 0}).glyph.ch() == 'b');
    std::ostringstream os;
    terminal::setOutput(os);
    view::level(w, 0, {.color = false});
    terminal::resetOutput();
    CHECK(os.str().contains("a..") && os.str().contains(".#."));
}

static void textFormat()
{
    CHECK(textureText({1, 2, 3, 4, 5}) == "1:2,3,4,5");
    CHECK(parseTexture("1:2,3,4,5") == TextureRegion(1, 2, 3, 4, 5));
    CHECK(parseTexture("0:0,0,16,16").has_value());
    for (const char *bad : {"", "1", "1:2,3,4", "1:2,3,4,5,6", "a:2,3,4,5", "1:2,3,4,", "70000:0,0,1,1", "1:-2,3,4,5", "1 2 3 4 5"})
        CHECK(!parseTexture(bad));
}

static void inMapFiles()
{
    auto m = parseMap("[legend]\n. floor floor\n# wall blocks opaque tex=3:16,0,16,16\n[level 0]\n#.\n");
    CHECK(m.has_value());
    if (!m)
        return;
    CHECK(m->terrain({0, 0, 0}).glyph == Glyph::textured('#', {3, 16, 0, 16, 16}));
    CHECK(m->terrain({0, 0, 0}).flags == (TileFlag::Blocks | TileFlag::Opaque)); // the tex word is not a flag
    CHECK(!m->terrain({1, 0, 0}).glyph.region());
    auto bad = parseMap("[legend]\n# wall blocks tex=oops\n[level 0]\n#\n");
    CHECK(!bad && bad.error() == "line 2: bad texture 'oops'; expected tex=atlas:x,y,w,h");
}

static void inSavedWorlds()
{
    file::Registry reg;
    const TextureRegion r{1, 8, 16, 24, 32};
    TileMap map(3, 2, 0, 0);
    const TileId wall = map.tiles().add({"wall", Glyph::textured('#', r), TileFlag::Blocks});
    const TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor});
    map.fillLevel(0, floor);
    map.setTile({0, 0, 0}, wall);
    World w(std::move(map));
    w.spawn("hero", Glyph::textured('@', {0, 0, 0, 16, 16}), {1, 1, 0});
    w.spawn("rock", 'o', {2, 1, 0});

    auto text = file::saveWorld(w, reg);
    CHECK(text.has_value());
    if (!text)
        return;
    CHECK(text->contains("# wall blocks tex=1:8,16,24,32"));
    CHECK(text->contains("glyph=\"@\" tex=0:0,0,16,16 x=1"));
    CHECK(!text->contains("glyph=\"o\" tex"));

    auto back = file::parseWorld(*text, reg);
    CHECK(back.has_value());
    if (!back)
        return;
    CHECK(back->map().terrain({0, 0, 0}).glyph.region() == r);
    std::size_t textured = 0, plain = 0;
    back->forEachEntity([&](const Entity &e) { (e.glyph().isTextured() ? textured : plain)++; });
    CHECK(textured == 1 && plain == 1);
    auto again = file::saveWorld(*back, reg);
    CHECK(again.has_value() && *again == *text);

    // the glyph character stays the tile's key: two kinds may not share it, textured or not
    World dup(TileMap(2, 2, 0, 0));
    dup.map().tiles().add({"a", Glyph::textured('x', r), TileFlag::Floor});
    dup.map().tiles().add({"b", 'x', TileFlag::Floor});
    CHECK(!file::saveWorld(dup, reg));

    auto badEntity = file::parseWorld("[legend]\n. f floor\n[level 0]\n.\n[entities]\nentity 1 name=\"a\" glyph=\"a\" tex=1:2 x=0 y=0 z=0\n", reg);
    CHECK(!badEntity && badEntity.error().contains("line 6:"));
}

static void inInspector()
{
    World w(TileMap(3, 3, 0, 0));
    const EntityId a = w.spawn("a", Glyph::textured('a', {1, 2, 3, 4, 5}), {1, 1, 0});
    inspector::Context ctx{w};
    inspector::Machine m(ctx);
    std::ostringstream os;
    terminal::setOutput(os);
    m.push<inspector::EntityDetail>(a);
    m.draw();
    terminal::resetOutput();
    CHECK(os.str().contains("'a' with texture atlas 1, 2,3 size 4x5"));
}

int main()
{
    basics();
    onTilesAndEntities();
    textFormat();
    inMapFiles();
    inSavedWorlds();
    inInspector();
    return finish("glyph_test");
}
