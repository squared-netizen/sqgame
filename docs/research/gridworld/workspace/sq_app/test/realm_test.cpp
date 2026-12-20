// Map-file sections for anchors/triggers/edges, saving them, moving entities between worlds,
// and the realm that ties named maps together.
import realm;
import worldFile;
import mapLoader;
import gridworld;
import critters;
import caretaker;
import view;
import terminal;
import std;
#include "check.h"

using namespace sq;
namespace fs = std::filesystem;

static constexpr std::string_view HEADER = R"([legend]
. floor floor
# wall blocks opaque

[level 0]
######
#....#
#....#
######
)";

static std::string withTail(std::string_view tail) { return std::string(HEADER) + std::string(tail); }

static std::string errorOf(const std::string &text)
{
    auto r = parseMap(text);
    return r ? std::string("(no error)") : r.error();
}

static file::Registry registry()
{
    file::Registry r;
    r.add<view::Tint>("Tint", [](auto &io, auto &t) { io.field("color", t.color); });
    r.add<caretaker::Keeper>("Keeper");
    r.add<caretaker::Train>("Train", [](auto &io, auto &t) {
        io.field("maps", t.maps);
        io.field("anchors", t.anchors);
        io.field("next", t.next);
        io.field("dwell", t.dwell);
        io.field("timer", t.timer);
    });
    return r;
}

static void sections()
{
    auto r = parseMap(withTail(R"(
[anchors]
; where things go
door 1 1 0
back 4 2 0

[triggers]
1 1 0 link back
2 1 0 named bell on=leave
3 1 0 exit town.map gate
4 1 0 link door on=enter

[edges]
east town.map gate
north hills.map pass
)"));
    CHECK(r.has_value());
    if (!r)
    {
        std::println("  {}", r.error());
        return;
    }
    TileMap &m = *r;
    CHECK(m.anchor("door") == Coord(1, 1, 0) && m.anchor("back") == Coord(4, 2, 0) && m.anchors().size() == 2);
    CHECK(m.triggerCount() == 4);
    const Trigger &link = *m.triggersAt({1, 1, 0}).begin();
    CHECK(link.kind == TriggerKind::Link && link.when == TriggerWhen::Use && link.name == "back"); // link defaults to use
    const Trigger &bell = (*m.triggersAt({2, 1, 0}).begin());
    CHECK(bell.kind == TriggerKind::Named && bell.when == TriggerWhen::Leave && bell.name == "bell");
    const Trigger &exit = (*m.triggersAt({3, 1, 0}).begin());
    CHECK(exit.kind == TriggerKind::Exit && exit.when == TriggerWhen::Enter && exit.map == "town.map" && exit.name == "gate");
    CHECK((*m.triggersAt({4, 1, 0}).begin()).when == TriggerWhen::Enter);
    CHECK(m.edge(Side::East) && m.edge(Side::East)->map == "town.map" && m.edge(Side::East)->anchor == "gate");
    CHECK(m.edge(Side::North) && m.edge(Side::North)->map == "hills.map");
    CHECK(!m.edge(Side::West) && !m.edge(Side::South));
}

static void sectionErrors()
{
    CHECK(errorOf(withTail("\n[anchors]\ndoor 1 1\n")).starts_with("line "));
    CHECK(errorOf(withTail("\n[anchors]\ndoor 9 9 0\n")).contains("outside"));
    CHECK(errorOf(withTail("\n[anchors]\ndoor 1 1 0\ndoor 2 2 0\n")).contains("twice"));
    CHECK(errorOf(withTail("\n[triggers]\n1 1 0 link nowhere\n")).contains("unknown anchor 'nowhere'"));
    CHECK(errorOf(withTail("\n[anchors]\na 1 1 0\n[triggers]\n1 1 0 link a on=sometimes\n")).contains("sometimes"));
    CHECK(errorOf(withTail("\n[triggers]\n1 1 0 teleport x\n")).starts_with("line "));
    CHECK(errorOf(withTail("\n[triggers]\n9 9 0 named x\n")).contains("outside"));
    CHECK(errorOf(withTail("\n[edges]\nup town.map gate\n")).starts_with("line "));
    CHECK(errorOf(withTail("\n[edges]\neast a b\neast c d\n")).contains("twice"));
    // line numbers point at the offending line
    const std::string text = withTail("\n[anchors]\na 1 1 0\n[triggers]\n1 1 0 link zzz\n");
    const std::size_t lines = static_cast<std::size_t>(std::ranges::count(text, '\n'));
    CHECK(errorOf(text).starts_with(std::format("line {}:", lines)));
}

static void saveRoundTrip()
{
    const file::Registry reg = registry();
    auto parsed = parseMap(withTail("\n[anchors]\ndoor 1 1 0\nback 4 2 0\n[triggers]\n1 1 0 link back\n2 1 0 named bell on=leave\n3 1 0 exit town.map gate\n[edges]\nwest town.map gate\n"));
    CHECK(parsed.has_value());
    if (!parsed)
        return;
    World w(std::move(*parsed));
    w.spawn("thing", 't', {2, 2, 0});
    auto text = file::saveWorld(w, reg);
    CHECK(text.has_value());
    if (!text)
        return;
    auto again = file::parseWorld(*text, reg);
    CHECK(again.has_value());
    if (!again)
    {
        std::println("  {}", again.error());
        return;
    }
    const TileMap &m = again->map();
    CHECK(m.anchors().size() == 2 && m.anchor("back") == Coord(4, 2, 0));
    CHECK(m.triggerCount() == 3);
    CHECK((*m.triggersAt({1, 1, 0}).begin()).kind == TriggerKind::Link && (*m.triggersAt({2, 1, 0}).begin()).when == TriggerWhen::Leave);
    CHECK((*m.triggersAt({3, 1, 0}).begin()).map == "town.map");
    CHECK(m.edge(Side::West) && m.edge(Side::West)->anchor == "gate");
    auto third = file::saveWorld(*again, reg);
    CHECK(third.has_value() && *third == *text); // stable

    // a name with a space cannot be written back out, and says so
    World bad(TileMap(2, 2, 0, 0));
    bad.map().setAnchor("two words", {0, 0, 0});
    CHECK(!file::saveWorld(bad, reg).has_value());
}

static World small(const std::string &tag)
{
    TileMap m(6, 3, 0, 0);
    const TileId floor = m.tiles().add({"floor", '.', TileFlag::Floor});
    m.fillLevel(0, floor);
    (void)tag;
    return World(std::move(m));
}

static void transferring()
{
    const file::Registry reg = registry();
    World a = small("a");
    World b = small("b");
    const EntityId train = a.spawn("train", 'T', {1, 1, 0});
    const EntityId keeper = a.spawn("keeper", '@', {1, 1, 0});
    const EntityId stray = a.spawn("stray", 's', {1, 1, 0});
    a.add<caretaker::Train>(train, {.maps = {"a", "b"}, .anchors = {"x", "y"}});
    a.add<caretaker::Keeper>(keeper);
    a.add<view::Tint>(keeper, {terminal::Color::Green});
    a.pickUp(train, keeper);
    a.pickUp(keeper, stray);
    b.spawn("resident", 'r', {0, 0, 0}); // something already in the destination

    std::vector<EntityId> group{train, keeper, stray};
    auto moved = file::transfer(a, group, b, {4, 2, 0}, reg);
    CHECK(moved.has_value());
    if (!moved)
    {
        std::println("  {}", moved.error());
        return;
    }
    CHECK(moved->size() == 3);
    CHECK(a.find(train) == nullptr && a.find(keeper) == nullptr && a.find(stray) == nullptr); // originals gone
    const Entity *t = b.find((*moved)[0]);
    const Entity *k = b.find((*moved)[1]);
    const Entity *s = b.find((*moved)[2]);
    CHECK(t && k && s);
    if (!t || !k || !s)
        return;
    CHECK(t->name() == "train" && t->pos() == Coord(4, 2, 0) && k->pos() == Coord(4, 2, 0) && s->pos() == Coord(4, 2, 0));
    CHECK(k->carrier() == t->id() && s->carrier() == k->id());
    CHECK(b.has<caretaker::Train>(t->id()) && b.get<caretaker::Train>(t->id())->anchors[1] == "y");
    CHECK(b.has<caretaker::Keeper>(k->id()) && b.has<view::Tint>(k->id()));
    CHECK(b.entityCount() == 4 && a.entityCount() == 0);

    // outside the destination: refused, and nothing moves
    const EntityId solo = a.spawn("solo", 'o', {0, 0, 0});
    std::vector<EntityId> one{solo};
    CHECK(!file::transfer(a, one, b, {9, 9, 0}, reg).has_value());
    CHECK(a.find(solo) != nullptr);
}

// --- realm ----------------------------------------------------------------------------------

struct Temp
{
    fs::path dir;
    Temp()
    {
        dir = fs::temp_directory_path() / std::format("gw_realm_{}", std::chrono::steady_clock::now().time_since_epoch().count());
        fs::create_directories(dir);
    }
    ~Temp()
    {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
    void write(const std::string &name, const std::string &text) const { std::ofstream(dir / name) << text; }
};

static constexpr std::string_view LEFT = R"([legend]
. floor floor
# wall blocks opaque

[level 0]
######
#....#
......
######

[anchors]
spawn 1 1 0
east_gate 4 2 0

[edges]
east right.map west_gate

[cells]

[entities]
)";

static std::string rightMap(bool withTrain)
{
    std::string s = R"([legend]
. floor floor
# wall blocks opaque

[level 0]
######
#....#
......
######

[anchors]
west_gate 1 2 0
platform 4 1 0

[edges]
west left.map east_gate
)";
    (void)withTrain;
    return s;
}

static void realmCrossing()
{
    Temp t;
    t.write("left.map", std::string(LEFT));
    t.write("right.map", rightMap(false));
    const file::Registry reg = registry();
    World world{TileMap(1, 1, 0, 0)};
    realm::Realm realm(world, reg, t.dir);

    CHECK(!realm.start("nope.map").has_value());
    CHECK(realm.start("left.map").has_value());
    CHECK(realm.activeName() == "left.map" && world.map().width() == 6);
    const EntityId hero = world.spawn("hero", '@', {5, 2, 0});
    const EntityId rock = world.spawn("rock", '*', {2, 1, 0});
    world.add<view::Tint>(hero, {terminal::Color::Red});
    realm.setFocus(hero);

    World *address = &world;
    CHECK(world.move(hero, {1, 0, 0})); // off the east edge
    auto report = realm.process();
    CHECK(report.errors.empty() && report.mapChanged);
    CHECK(&world == address); // the game's world object is the same one
    CHECK(realm.activeName() == "right.map");
    CHECK(realm.focus() && world.find(realm.focus()) && world.find(realm.focus())->name() == "hero");
    CHECK(world.find(realm.focus())->pos() == Coord(1, 2, 0)); // at west_gate
    CHECK(world.has<view::Tint>(realm.focus()));
    CHECK(realm.resident("left.map") && realm.stored("left.map") && realm.stored("left.map")->find(rock));
    CHECK(realm.stored("left.map")->find(hero) == nullptr); // it left
    CHECK(realm.loaded().size() == 2 && realm.loaded()[0] == "right.map");

    // the left map keeps its changes while we are away
    // and walking back finds the rock where we left it
    CHECK(world.moveTo(realm.focus(), {0, 2, 0}));
    CHECK(world.move(realm.focus(), {-1, 0, 0}));
    report = realm.process();
    CHECK(report.mapChanged && realm.activeName() == "left.map");
    CHECK(world.find(realm.focus())->pos() == Coord(4, 2, 0)); // east_gate
    CHECK(world.find(rock) && world.find(rock)->pos() == Coord(2, 1, 0));

    CHECK(realm.unload("right.map") && !realm.resident("right.map") && !realm.unload("right.map"));
    CHECK(!realm.unload("left.map")); // the active one stays
}

static void realmErrors()
{
    Temp t;
    t.write("left.map", std::string(LEFT)); // right.map does not exist
    const file::Registry reg = registry();
    World world{TileMap(1, 1, 0, 0)};
    realm::Realm realm(world, reg, t.dir);
    CHECK(realm.start("left.map").has_value());
    const EntityId hero = world.spawn("hero", '@', {5, 2, 0});
    realm.setFocus(hero);

    CHECK(world.move(hero, {1, 0, 0}));
    auto report = realm.process();
    CHECK(report.errors.size() == 1 && report.errors[0].contains("right.map") && !report.mapChanged);
    CHECK(world.find(hero) != nullptr && realm.activeName() == "left.map"); // still here

    // the other map exists but has no such anchor
    t.write("right.map", rightMap(false));
    world.exitTo(hero, "right.map", "no_such_anchor");
    report = realm.process();
    CHECK(report.errors.size() == 1 && report.errors[0].contains("no_such_anchor"));
    CHECK(world.find(hero) != nullptr);

    // an exit to the same map is a teleport
    world.exitTo(hero, "", "spawn");
    report = realm.process();
    CHECK(report.errors.empty() && world.find(hero)->pos() == Coord(1, 1, 0));

    // named events come back to the caller
    world.map().addTrigger({2, 2, 0}, {.kind = TriggerKind::Named, .when = TriggerWhen::Enter, .name = "ding"});
    world.moveTo(hero, {1, 2, 0});
    CHECK(world.move(hero, {1, 0, 0}));
    report = realm.process();
    CHECK(report.events.size() == 1 && report.events[0].trigger.name == "ding");
}

static void realmTrain()
{
    Temp t;
    t.write("left.map", std::string(LEFT));
    t.write("right.map", rightMap(true));
    const file::Registry reg = registry();
    World world{TileMap(1, 1, 0, 0)};
    realm::Realm realm(world, reg, t.dir);
    CHECK(realm.start("left.map").has_value());

    const EntityId train = world.spawn("train", 'T', {2, 1, 0});
    const EntityId hero = world.spawn("hero", '@', {2, 1, 0});
    world.add<caretaker::Train>(train, {.maps = {"right.map", "left.map"}, .anchors = {"platform", "spawn"}, .dwell = 1, .timer = 1});
    world.pickUp(train, hero); // aboard
    realm.setFocus(hero);

    caretaker::trains(world); // timer 1 -> 0 ... may leave this turn or next
    caretaker::trains(world);
    auto report = realm.process();
    CHECK(report.errors.empty());
    CHECK(report.mapChanged && realm.activeName() == "right.map");
    const Entity *h = world.find(realm.focus());
    CHECK(h && h->name() == "hero" && h->carried());
    CHECK(h && world.find(h->carrier()) && world.find(h->carrier())->name() == "train");
    CHECK(h && h->pos() == Coord(4, 1, 0)); // at the platform
}

static void realmSaveRestore()
{
    Temp t;
    t.write("left.map", std::string(LEFT));
    t.write("right.map", rightMap(false));
    const file::Registry reg = registry();
    const fs::path saves = t.dir / "save";

    {
        World world{TileMap(1, 1, 0, 0)};
        realm::Realm realm(world, reg, t.dir);
        CHECK(realm.start("left.map").has_value());
        const EntityId hero = world.spawn("hero", '@', {5, 2, 0});
        world.spawn("rock", '*', {2, 1, 0});
        realm.setFocus(hero);
        world.move(hero, {1, 0, 0});
        CHECK(realm.process().mapChanged);
        world.spawn("flag", 'f', {3, 1, 0}); // a change in the map we are in
        CHECK(realm.saveAll(saves).has_value());
        CHECK(fs::exists(saves / "realm.txt") && fs::exists(saves / "left.map") && fs::exists(saves / "right.map"));
    }

    // a different process: the save is found, the unvisited map would come from the original folder
    World world{TileMap(1, 1, 0, 0)};
    realm::Realm realm(world, reg, t.dir);
    CHECK(realm.restore(saves).has_value());
    CHECK(realm.activeName() == "right.map");
    bool flag = false, hero = false;
    world.forEachEntity([&](const Entity &e) {
        flag |= e.name() == "flag";
        hero |= e.name() == "hero";
    });
    CHECK(flag && hero);
    CHECK(!realm.resident("left.map")); // maps load when something goes there
    EntityId heroId;
    world.forEachEntity([&](const Entity &e) {
        if (e.name() == "hero")
            heroId = e.id();
    });
    realm.setFocus(heroId);
    world.moveTo(heroId, {0, 2, 0});
    CHECK(world.move(heroId, {-1, 0, 0}));
    CHECK(realm.process().mapChanged && realm.activeName() == "left.map");
    bool rock = false;
    world.forEachEntity([&](const Entity &e) { rock |= e.name() == "rock"; });
    CHECK(rock); // from the saved game, not lost
    CHECK(!realm.restore(t.dir / "empty").has_value()); // nothing saved there
}

static void shippedMaps()
{
    file::Registry reg = registry();
    critters::registerComponents(reg);
    World world{TileMap(1, 1, 0, 0)};
    realm::Realm realm(world, reg, "sq_app/assets");
    CHECK(realm.start("test.map").has_value());
    EntityId who = world.spawn("tester", 't', {13, 3, 0});
    realm.setFocus(who);
    CHECK(world.use(who) && world.find(who)->pos() == Coord(12, 4, -1)); // the stairs, linked
    CHECK(world.use(who) && world.find(who)->pos() == Coord(13, 3, 0));
    world.moveTo(who, {4, 1, 0});
    CHECK(world.move(who, {1, 0, 0}));
    CHECK(world.takeEvents().at(0).trigger.name == "creak");

    // east doorway -> town -> west again
    world.moveTo(who, {17, 3, 0});
    CHECK(world.move(who, {1, 0, 0}));
    CHECK(realm.process().mapChanged && realm.activeName() == "town.map");
    CHECK(realm.process().errors.empty());
    who = realm.focus();
    CHECK(world.find(who)->pos() == Coord(1, 4, 0));
    world.moveTo(who, {0, 4, 0});
    CHECK(world.move(who, {-1, 0, 0}));
    CHECK(realm.process().mapChanged && realm.activeName() == "test.map");
    CHECK(world.find(realm.focus())->pos() == Coord(16, 3, 0));

    // every shipped map loads, and every anchor a link or edge names exists
    for (const char *name : {"test.map", "town.map", "harbor.map"})
        CHECK(file::loadWorldFile(std::format("sq_app/assets/{}", name), reg).has_value());
}

int main()
{
    sections();
    sectionErrors();
    saveRoundTrip();
    transferring();
    realmCrossing();
    realmErrors();
    realmTrain();
    realmSaveRestore();
    shippedMaps();
    return finish("realm_test");
}
