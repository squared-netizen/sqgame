import worldFile;
import mapLoader;
import gridworld;
import critters;
import caretaker;
import terminal;
import view;
import std;
#include "check.h"

using namespace sq;

enum class Mood : std::uint8_t
{
    Calm,
    Angry = 7
};

// One of everything a field can be.
struct Kitchen
{
    int count{1};
    double ratio{0.5};
    bool open{false};
    Mood mood{Mood::Calm};
    std::string note{"none"};
    EntityId friendId;
    Coord home;
    std::vector<EntityId> friends;
    std::vector<std::string> tags;
    std::optional<int> maybe;
    std::uint8_t small{0};
};

static file::Registry registry()
{
    file::Registry r;
    r.add<Kitchen>("Kitchen", [](auto &io, auto &k) {
        io.field("count", k.count);
        io.field("ratio", k.ratio);
        io.field("open", k.open);
        io.field("mood", k.mood);
        io.field("note", k.note);
        io.field("friend", k.friendId);
        io.field("home", k.home);
        io.field("friends", k.friends);
        io.field("tags", k.tags);
        io.field("maybe", k.maybe);
        io.field("small", k.small);
    });
    r.add<view::Tint>("Tint", [](auto &io, auto &t) { io.field("color", t.color); });
    r.add<caretaker::Keeper>("Keeper");
    critters::registerComponents(r);
    return r;
}

static World sample()
{
    TileMap map(6, 4, -1, 1);
    const TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor});
    const TileId wall = map.tiles().add({"stone wall", '#', TileFlag::Blocks | TileFlag::Opaque}); // no '_' in names
    map.fillLevel(0, floor);
    map.setTile({0, 0, 0}, wall);
    map.setTile({1, 1, -1}, floor); // level -1: only one tile, so its first rows are air
    map.at({2, 2, 0}).light = 200;
    map.at({3, 2, 0}).state = 513;
    map.at({4, 2, 0}).flags = map.at({4, 2, 0}).flags & ~TileFlag::Floor | TileFlag::Hazard; // diverges from its kind
    map.at({1, 1, 0}).flags |= TileFlag::Seen;
    return World(std::move(map));
}

static std::size_t count(const auto &range)
{
    std::size_t n = 0;
    for ([[maybe_unused]] const auto &e : range)
        ++n;
    return n;
}

static void roundTrip()
{
    const file::Registry reg = registry();
    World w = sample();
    const EntityId a = w.spawn("alice \"the\" first", '@', {1, 1, 0}, 10);
    const EntityId b = w.spawn("bag", 'b', {1, 1, 0}, 2);
    const EntityId c = w.spawn("coin", '$', {1, 1, 0});
    const EntityId d = w.spawn("lone", 'x', {4, 3, 0});
    const EntityId dead = w.spawn("temp", 't', {2, 2, 0});
    w.despawn(dead); // a freed slot in the middle must not matter

    w.add<caretaker::Keeper>(a);
    w.add<view::Tint>(a, {terminal::Color::Green});
    w.add<Kitchen>(d, {.count = -4,
                       .ratio = 0.1,
                       .open = true,
                       .mood = Mood::Angry,
                       .note = "line one\nline \"two\" \\ end, ]",
                       .friendId = a,
                       .home = {3, 2, -1},
                       .friends = {a, b, c},
                       .tags = {"x y", "a,b", ""},
                       .maybe = 5,
                       .small = 200});
    w.pickUp(a, b);
    w.pickUp(a, c); // held, newest first: c, b
    CHECK(count(w.held(a)) == 2);

    auto text = file::saveWorld(w, reg);
    CHECK(text.has_value());
    if (!text)
    {
        std::println("{}", text.error());
        return;
    }
    auto loaded = file::parseWorld(*text, reg);
    CHECK(loaded.has_value());
    if (!loaded)
    {
        std::println("{}\n{}", loaded.error(), *text);
        return;
    }
    World &w2 = *loaded;

    // saving what was loaded gives the same text
    auto again = file::saveWorld(w2, reg);
    CHECK(again.has_value() && *again == *text);

    // the map
    const TileMap &m = w2.map();
    CHECK(m.width() == 6 && m.height() == 4 && m.zMin() == -1 && m.zMax() == 1);
    CHECK(m.terrain({0, 0, 0}).name == "stone wall" && m.blocked({0, 0, 0}));
    CHECK(m.terrain({1, 1, -1}).name == "floor" && m.tileId({0, 0, -1}) == NO_TILE);
    CHECK(m.at({2, 2, 0}).light == 200);
    CHECK(m.at({3, 2, 0}).state == 513);
    CHECK(hasFlag(m.flags({4, 2, 0}), TileFlag::Hazard) && !hasFlag(m.flags({4, 2, 0}), TileFlag::Floor));
    CHECK(m.seen({1, 1, 0}) && !m.seen({2, 1, 0}));

    // the entities
    auto byName = [&](std::string_view name) {
        EntityId id;
        w2.forEachEntity([&](const Entity &e) {
            if (e.name() == name)
                id = e.id();
        });
        return id;
    };
    const EntityId a2 = byName("alice \"the\" first");
    const EntityId b2 = byName("bag");
    const EntityId c2 = byName("coin");
    const EntityId d2 = byName("lone");
    CHECK(a2 && b2 && c2 && d2);
    CHECK(!byName("temp"));
    CHECK(w2.find(a2)->glyph() == '@' && w2.find(a2)->priority() == 10 && w2.find(a2)->pos() == Coord(1, 1, 0));
    CHECK(w2.find(b2)->carrier() == a2 && w2.find(c2)->carrier() == a2);

    // inventory order survives: newest first, so c then b
    std::vector<EntityId> held;
    for (const Entity &h : w2.held(a2))
        held.push_back(h.id());
    CHECK((held == std::vector<EntityId>{c2, b2}));

    // components, including references that point at the NEW handles
    CHECK(w2.has<caretaker::Keeper>(a2));
    CHECK(w2.get<view::Tint>(a2) && w2.get<view::Tint>(a2)->color == terminal::Color::Green);
    const Kitchen *k = w2.get<Kitchen>(d2);
    CHECK(k != nullptr);
    if (k)
    {
        CHECK(k->count == -4 && k->ratio == 0.1 && k->open && k->mood == Mood::Angry);
        CHECK(k->note == "line one\nline \"two\" \\ end, ]");
        CHECK(k->friendId == a2);
        CHECK(k->home == Coord(3, 2, -1));
        CHECK((k->friends == std::vector<EntityId>{a2, b2, c2}));
        CHECK((k->tags == std::vector<std::string>{"x y", "a,b", ""}));
        CHECK(k->maybe == 5 && k->small == 200);
    }
    CHECK(!w2.has<Kitchen>(a2));
}

static void defaultsAndStrictness()
{
    const file::Registry reg = registry();
    const std::string head = "[legend]\n. floor floor\n[level 0]\n..\n..\n[entities]\n";

    // a field that is not in the file keeps its default
    auto w = file::parseWorld(head + "entity 1 name=\"k\" glyph=\"k\" x=0 y=0 z=0\n  Kitchen count=9\n", reg);
    CHECK(w.has_value());
    if (w)
    {
        const Kitchen *k = nullptr;
        w->each<Kitchen>([&](EntityId, Kitchen &kk) { k = &kk; });
        CHECK(k && k->count == 9 && k->note == "none" && k->ratio == 0.5);
    }

    auto err = [&](const std::string &body) {
        auto r = file::parseWorld(head + body, reg);
        return r ? std::string("(no error)") : r.error();
    };
    const std::string ent = "entity 1 name=\"k\" glyph=\"k\" x=0 y=0 z=0\n";
    CHECK(err(ent + "  Kitchn count=1\n") == "line 8: unknown component 'Kitchn' (register it with Registry::add)");
    CHECK(err(ent + "  Kitchen cont=1\n") == "line 8: Kitchen: unknown field 'cont'");
    CHECK(err(ent + "  Kitchen count=abc\n") == "line 8: Kitchen: bad value for field 'count'");
    CHECK(err(ent + "  Kitchen friend=99\n") == "line 8: Kitchen: bad value for field 'friend'");
    CHECK(err(ent + "  Kitchen note=\"open\n").contains("line 8:"));
    CHECK(err("entity 1 name=\"k\" glyph=\"k\" x=9 y=0 z=0\n") == "line 7: entity 1: (9,0,0) is outside the map");
    CHECK(err(ent + ent).contains("entity 1 appears twice"));
    CHECK(err("entity 1 glyph=\"k\" x=0 y=0 z=0\n").contains("needs name, glyph, x, y and z"));
    CHECK(err(ent + "entity 2 name=\"j\" glyph=\"j\" x=1 y=0 z=0 carrier=1 hold=0\n").contains("cannot be carried by entity 1"));
    CHECK(err("entity 1 name=\"j\" glyph=\"j\" x=0 y=0 z=0 carrier=5 hold=0\n").contains("carrier 5 does not exist"));
    CHECK(err("  Kitchen count=1\n").contains("must follow an entity line"));
    CHECK(err("nonsense\n").contains("expected: entity N"));
    CHECK(file::parseWorld("[legend]\n. floor floor\n[level 0]\n.\n[cells]\ncell 0 0 0 light=300\n", reg).error().contains("line 6:"));
    CHECK(file::parseWorld("[legend]\n. floor floor\n[level 0]\n.\n[cells]\ncell 5 5 0\n", reg).error().contains("outside the map"));
    CHECK(file::parseWorld("[legend]\n. floor floor\n[level 0]\n.\n[cells]\ncell 0 0 0 flags=bogus\n", reg).error().contains("unknown flag"));
    CHECK(file::parseWorld("[legend]\n. floor floor\n[level 0]\n.\n[wat]\n", reg).has_value() == false);
    CHECK(file::parseWorld("[legend]\n. a\n[level 0]\n.\n[level 0]\n.\n", reg).error().contains("appears twice")); // map errors pass through
}

static void unsavable()
{
    const file::Registry reg = registry();
    {
        World w(TileMap(2, 2, 0, 0));
        w.map().tiles().add({"a", '.', TileFlag::Floor});
        w.map().tiles().add({"b", '.', TileFlag::Floor});
        auto r = file::saveWorld(w, reg);
        CHECK(!r && r.error().contains("used by another tile kind"));
    }
    {
        World w(TileMap(2, 2, 0, 0));
        w.map().tiles().add({"my_floor", '.', TileFlag::Floor}); // the file cannot tell "_" from a space
        CHECK(!file::saveWorld(w, reg));
    }
    {
        World w(TileMap(2, 2, 0, 0));
        w.map().tiles().add({"semi", ';', TileFlag::Floor});
        CHECK(!file::saveWorld(w, reg));
    }
}

static void mapShapes()
{
    const file::Registry reg;
    // trailing air columns/rows and blank leading rows come back unchanged
    TileMap map(8, 6, 0, 1);
    const TileId f = map.tiles().add({"floor", '.', TileFlag::Floor});
    map.setTile({1, 3, 0}, f);
    map.setTile({2, 4, 1}, f);
    World w(std::move(map));
    auto text = file::saveWorld(w, reg);
    CHECK(text.has_value());
    auto back = file::parseWorld(*text, reg);
    CHECK(back.has_value());
    if (!back)
        return;
    CHECK(back->map().width() == 8 && back->map().height() == 6);
    CHECK(back->map().tileId({1, 3, 0}) == f && back->map().tileId({2, 4, 1}) == f);
    CHECK(back->map().tileId({1, 2, 0}) == NO_TILE);

    // parseMap alone reads a world file's map part and stops at [cells] / [entities]
    auto plain = parseMap(*text + "\n[entities]\nentity 1 whatever\n");
    CHECK(plain.has_value() && plain->width() == 8);
}

static void filesOnDisk()
{
    const file::Registry reg = registry();
    World w = sample();
    const std::string path = (std::filesystem::temp_directory_path() / "gridworld_worldfile_test.map").string();
    CHECK(file::saveWorldFile(w, reg, path).has_value());
    auto back = file::loadWorldFile(path, reg);
    CHECK(back.has_value());
    std::filesystem::remove(path);
    CHECK(!file::loadWorldFile(path, reg));
    CHECK(file::loadWorldFile(path, reg).error().contains("cannot open"));
    CHECK(!file::saveWorldFile(w, reg, "/definitely/not/here/x.map"));
}

// The shipped test world loads and survives a save/load cycle (skipped if the test is run from
// somewhere that cannot see sq_app/assets).
static void shippedTestMap()
{
    const file::Registry reg = registry();
    for (const char *p : {"sq_app/assets/test.map", "assets/test.map", "../sq_app/assets/test.map", "../../sq_app/assets/test.map",
                          "../assets/test.map"})
    {
        if (!std::filesystem::exists(p))
            continue;
        auto w = file::loadWorldFile(p, reg);
        CHECK(w.has_value());
        if (!w)
        {
            std::println("{}", w.error());
            return;
        }
        std::size_t keepers = 0, critters_ = 0;
        w->each<caretaker::Keeper>([&](EntityId, caretaker::Keeper &) { ++keepers; });
        w->each<critters::Hunger>([&](EntityId, critters::Hunger &) { ++critters_; });
        CHECK(keepers == 1 && critters_ == 2);
        w->each<caretaker::Keeper>([&](EntityId id, caretaker::Keeper &) { CHECK(w->find(id)->glyph().isTextured()); });
        CHECK(w->map().depth() == 3);
        auto text = file::saveWorld(*w, reg);
        CHECK(text.has_value());
        auto again = text ? file::parseWorld(*text, reg) : std::unexpected(std::string("save failed"));
        CHECK(again.has_value());
        return;
    }
    std::println("(test.map not found from here: skipped)");
}

int main()
{
    roundTrip();
    defaultsAndStrictness();
    unsavable();
    mapShapes();
    filesOnDisk();
    shippedTestMap();
    return finish("worldfile_test");
}
