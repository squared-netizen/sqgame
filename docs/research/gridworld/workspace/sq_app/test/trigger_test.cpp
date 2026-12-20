// Anchors, triggers, edge exits and linked stairs in gridworld itself.
import gridworld;
import std;
#include "check.h"

using namespace sq;

// 8 x 5 ground floor, a cellar below (z = -1) that is rock except a pocket.
static World house()
{
    TileMap m(8, 5, -1, 0);
    const TileId floor = m.tiles().add({"floor", '.', TileFlag::Floor});
    const TileId rock = m.tiles().add({"rock", '%', TileFlag::Blocks | TileFlag::Opaque});
    const TileId stairs = m.tiles().add({"stairs", '>', TileFlag::Floor | TileFlag::Climb});
    m.fillLevel(0, floor);
    m.fillLevel(-1, rock);
    m.setTile({1, 1, 0}, stairs);
    m.setTile({5, 3, -1}, stairs); // the stairs down there are NOT below the ones up here
    m.setTile({4, 3, -1}, floor);
    return World(std::move(m));
}

static std::size_t count(const auto &range)
{
    std::size_t n = 0;
    for ([[maybe_unused]] const auto &e : range)
        ++n;
    return n;
}

static void anchorsAndTriggers()
{
    TileMap m(4, 4, 0, 1);
    CHECK(m.setAnchor("door", {1, 1, 0}));
    CHECK(!m.setAnchor("nowhere", {9, 9, 0}));
    CHECK(m.anchor("door") == Coord(1, 1, 0) && !m.anchor("nope"));
    CHECK(m.setAnchor("door", {2, 2, 1})); // replaces
    CHECK(m.anchor("door") == Coord(2, 2, 1) && m.anchors().size() == 1);

    CHECK(count(m.triggersAt({1, 1, 0})) == 0);
    CHECK(m.addTrigger({1, 1, 0}, {.kind = TriggerKind::Named, .name = "a"}));
    CHECK(m.addTrigger({1, 1, 0}, {.kind = TriggerKind::Named, .name = "b"}));
    CHECK(m.addTrigger({3, 3, 1}, {.kind = TriggerKind::Named, .name = "c"}));
    CHECK(!m.addTrigger({4, 0, 0}, {.name = "out"}));
    CHECK(m.triggerCount() == 3);

    std::string names;
    for (const Trigger &t : m.triggersAt({1, 1, 0}))
    {
        names += t.name;
        CHECK(t.at == Coord(1, 1, 0)); // addTrigger records where it is
    }
    CHECK(names == "ab"); // in the order added
    CHECK(count(m.triggersAt({3, 3, 1})) == 1 && count(m.triggersAt({2, 2, 0})) == 0);
    CHECK(count(m.triggersAt({-1, 0, 0})) == 0 && count(m.triggersAt({0, 0, 5})) == 0); // outside: none
    CHECK(count(m.triggers()) == 3);
    m.clearTriggers({1, 1, 0});
    CHECK(m.triggerCount() == 1);

    CHECK(m.edge(Side::East) == nullptr);
    m.setEdge(Side::East, {"town.map", "gate"});
    CHECK(m.edge(Side::East) && m.edge(Side::East)->map == "town.map" && m.edge(Side::East)->anchor == "gate");
    m.clearEdge(Side::East);
    CHECK(m.edge(Side::East) == nullptr);

    CHECK(name(TriggerKind::Link) == "link" && name(TriggerWhen::Use) == "use" && name(Side::North) == "north");
}

static void enterLeaveAndNamed()
{
    World w = house();
    const EntityId e = w.spawn("e", 'e', {2, 2, 0});
    w.map().addTrigger({3, 2, 0}, {.kind = TriggerKind::Named, .when = TriggerWhen::Enter, .name = "plate"});
    w.map().addTrigger({2, 2, 0}, {.kind = TriggerKind::Named, .when = TriggerWhen::Leave, .name = "goodbye"});

    CHECK(!w.hasEvents());
    CHECK(w.move(e, {1, 0, 0}));
    CHECK(w.hasEvents());
    auto events = w.takeEvents();
    CHECK(events.size() == 2 && !w.hasEvents()); // drained
    CHECK(events[0].trigger.name == "goodbye" && events[1].trigger.name == "plate");
    CHECK(events[0].who == e && events[1].trigger.at == Coord(3, 2, 0));

    // placing is not walking: nothing fires
    CHECK(w.moveTo(e, {2, 2, 0}));
    CHECK(w.moveTo(e, {3, 2, 0}));
    CHECK(!w.hasEvents());
    w.spawn("late", 'l', {3, 2, 0});
    CHECK(!w.hasEvents());

    // a blocked step fires nothing either
    w.map().setTile({4, 2, 0}, 2); // rock
    CHECK(!w.move(e, {1, 0, 0}));
    CHECK(!w.hasEvents());
}

static void useTriggers()
{
    World w = house();
    const EntityId e = w.spawn("e", 'e', {2, 2, 0});
    CHECK(!w.use(e)); // nothing here
    w.map().addTrigger({2, 2, 0}, {.kind = TriggerKind::Named, .when = TriggerWhen::Use, .name = "lever"});
    w.map().addTrigger({2, 2, 0}, {.kind = TriggerKind::Named, .when = TriggerWhen::Enter, .name = "not-this"});
    CHECK(w.use(e));
    auto ev = w.takeEvents();
    CHECK(ev.size() == 1 && ev[0].trigger.name == "lever");

    // a carried entity cannot use anything; neither can a stranger
    const EntityId bag = w.spawn("bag", 'b', {2, 2, 0});
    w.pickUp(bag, e);
    CHECK(!w.use(e));
    CHECK(!w.use(EntityId{}));
}

static void links()
{
    World w = house();
    w.map().setAnchor("far", {6, 4, 0});
    w.map().setAnchor("start", {0, 0, 0});
    w.map().addTrigger({1, 2, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Enter, .name = "far"});
    w.map().addTrigger({6, 4, 0}, {.kind = TriggerKind::Named, .when = TriggerWhen::Enter, .name = "arrival-plate"});
    w.map().addTrigger({6, 3, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Use, .name = "start"});

    const EntityId e = w.spawn("e", 'e', {1, 1, 0});
    CHECK(w.move(e, {0, 1, 0})); // walks onto the portal tile
    CHECK(w.find(e)->pos() == Coord(6, 4, 0)); // and is carried to the anchor
    CHECK(!w.hasEvents());                      // arriving fires nothing: the plate there stays quiet

    CHECK(w.moveTo(e, {6, 3, 0}));
    CHECK(w.use(e)); // a link on use
    CHECK(w.find(e)->pos() == Coord(0, 0, 0));

    // a link to an anchor that does not exist does nothing
    w.map().addTrigger({0, 1, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Enter, .name = "missing"});
    CHECK(w.move(e, {0, 1, 0}));
    CHECK(w.find(e)->pos() == Coord(0, 1, 0));

    // a Leave link: relocated on the way out, and then nothing at the new tile fires either
    w.map().addTrigger({0, 1, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Leave, .name = "far"});
    CHECK(w.move(e, {1, 0, 0}));
    CHECK(w.find(e)->pos() == Coord(6, 4, 0) && !w.hasEvents());

    // two links pointing at each other cannot loop: each walk onto one relocates once
    w.map().setAnchor("a", {2, 4, 0});
    w.map().setAnchor("b", {3, 4, 0});
    w.map().addTrigger({2, 4, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Enter, .name = "b"});
    w.map().addTrigger({3, 4, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Enter, .name = "a"});
    w.moveTo(e, {1, 4, 0});
    CHECK(w.move(e, {1, 0, 0}));
    CHECK(w.find(e)->pos() == Coord(3, 4, 0));

    // carrying: what it holds goes with it
    const EntityId coin = w.spawn("coin", '$', {3, 4, 0});
    w.pickUp(e, coin);
    w.moveTo(e, {1, 2, 0}); // just left of... a portal tile at (1,2)
    w.moveTo(e, {1, 1, 0});
    CHECK(w.move(e, {0, 1, 0}));
    CHECK(w.find(coin)->pos() == Coord(6, 4, 0) && w.find(coin)->carrier() == e);
}

static void edges()
{
    World w = house();
    w.map().setEdge(Side::East, {"town.map", "gate"});
    w.map().setEdge(Side::North, {"hills.map", "pass"});
    const EntityId e = w.spawn("e", 'e', {7, 2, 0});

    CHECK(w.move(e, {1, 0, 0})); // off the east side
    auto ev = w.takeEvents();
    CHECK(ev.size() == 1 && ev[0].who == e);
    CHECK(ev[0].trigger.kind == TriggerKind::Exit && ev[0].trigger.map == "town.map" && ev[0].trigger.name == "gate");
    CHECK(ev[0].trigger.at == Coord(7, 2, 0));
    CHECK(w.find(e)->pos() == Coord(7, 2, 0)); // gridworld itself does not move it

    w.moveTo(e, {3, 0, 0});
    CHECK(w.move(e, {0, -1, 0}));
    CHECK(w.takeEvents().at(0).trigger.map == "hills.map");

    // no edge on the other sides, and a corner is not an edge
    w.moveTo(e, {0, 2, 0});
    CHECK(!w.move(e, {-1, 0, 0}));
    w.moveTo(e, {3, 4, 0});
    CHECK(!w.move(e, {0, 1, 0}));
    w.moveTo(e, {7, 0, 0});
    CHECK(!w.move(e, {1, -1, 0}));
    CHECK(!w.hasEvents());

    // a carried entity does not walk off anything
    const EntityId bag = w.spawn("bag", 'b', {7, 2, 0});
    w.moveTo(e, {7, 2, 0});
    w.pickUp(bag, e);
    CHECK(!w.move(e, {1, 0, 0}));
}

static void exitToAndExitTriggers()
{
    World w = house();
    const EntityId e = w.spawn("e", 'e', {2, 2, 0});
    w.exitTo(e, "harbor.map", "pier");
    w.exitTo(EntityId{}, "x", "y"); // a missing entity is ignored
    auto ev = w.takeEvents();
    CHECK(ev.size() == 1 && ev[0].trigger.kind == TriggerKind::Exit && ev[0].trigger.map == "harbor.map");
    CHECK(ev[0].trigger.name == "pier" && ev[0].trigger.at == Coord(2, 2, 0));

    w.map().addTrigger({3, 2, 0}, {.kind = TriggerKind::Exit, .when = TriggerWhen::Enter, .name = "gate", .map = "town.map"});
    CHECK(w.move(e, {1, 0, 0}));
    CHECK(w.find(e)->pos() == Coord(3, 2, 0)); // it did walk onto the tile
    ev = w.takeEvents();
    CHECK(ev.size() == 1 && ev[0].trigger.map == "town.map");
}

static void stairs()
{
    World w = house();
    const EntityId e = w.spawn("e", 'e', {1, 1, 0});

    // no link: the tile below is rock, so it finds the stairs on the level below (5,3,-1)
    CHECK(w.move(e, {0, 0, -1}));
    CHECK(w.find(e)->pos() == Coord(5, 3, -1));
    // and back up: nothing open straight above (1,... wait: above (5,3,-1) is floor (5,3,0)), so it just goes up
    CHECK(w.move(e, {0, 0, 1}));
    CHECK(w.find(e)->pos() == Coord(5, 3, 0));
    CHECK(!w.move(e, {0, 0, 1})); // not on stairs

    // an explicit link wins over "straight down"
    w.map().setAnchor("cellar", {4, 3, -1});
    w.map().addTrigger({1, 1, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Use, .name = "cellar"});
    w.moveTo(e, {1, 1, 0});
    CHECK(w.move(e, {0, 0, -1}));
    CHECK(w.find(e)->pos() == Coord(4, 3, -1));

    // a link that goes the other way is not taken: asking to go UP from stairs whose link goes down
    w.moveTo(e, {1, 1, 0});
    CHECK(!w.move(e, {0, 0, 1})); // above is out of the map, and there is nothing to find

    // no stairs anywhere on the level: stuck
    World bare = house();
    bare.map().setTile({5, 3, -1}, 2); // the lower stairs become rock
    const EntityId b = bare.spawn("b", 'b', {1, 1, 0});
    CHECK(!bare.move(b, {0, 0, -1}));

    // stairs far away (more than 8 tiles) are not found
    TileMap far(30, 3, 0, 1);
    const TileId floor = far.tiles().add({"floor", '.', TileFlag::Floor});
    const TileId rock = far.tiles().add({"rock", '%', TileFlag::Blocks});
    const TileId st = far.tiles().add({"stairs", '>', TileFlag::Floor | TileFlag::Climb});
    far.fillLevel(0, floor);
    far.fillLevel(1, rock);
    far.setTile({0, 1, 0}, st);
    far.setTile({20, 1, 1}, st);
    World fw(std::move(far));
    const EntityId f = fw.spawn("f", 'f', {0, 1, 0});
    CHECK(!fw.move(f, {0, 0, 1}));
}

int main()
{
    anchorsAndTriggers();
    enterLeaveAndNamed();
    useTriggers();
    links();
    edges();
    exitToAndExitTriggers();
    stairs();
    return finish("trigger_test");
}
