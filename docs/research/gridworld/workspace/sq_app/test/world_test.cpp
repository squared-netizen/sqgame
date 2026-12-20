// World: spawning, the per-tile entity lists, movement, handles, neighbors.
import gridworld;
import std;
#include "check.h"

using namespace sq;

static std::string names(const World &w, Coord c)
{
    std::string s;
    for (const Entity &e : w.entitiesAt(c))
        s += e.name();
    return s;
}

static void spawnAndFind()
{
    World w(TileMap(5, 5, 0, 0));
    EntityId id = w.spawn("hero", '@', {1, 2, 0});
    CHECK(id);
    const Entity *e = w.find(id);
    CHECK(e != nullptr);
    CHECK(e->pos() == Coord{1, 2, 0});
    CHECK(e->name() == "hero" && e->glyph() == '@');
    CHECK(w.entityCount() == 1);

    EntityId nowhere = w.spawn("lost", '?', {9, 9, 0});
    CHECK(!nowhere);
    CHECK(w.entityCount() == 1);
    CHECK(w.find(NO_ENTITY) == nullptr);
}

// Three entities on one tile, removed from the head, middle and tail.
static void tileList()
{
    World w(TileMap(3, 3, 0, 0));
    const Coord c{1, 1, 0};
    EntityId a = w.spawn("a", 'a', c);
    EntityId b = w.spawn("b", 'b', c);
    EntityId d = w.spawn("c", 'c', c);
    EntityId other = w.spawn("z", 'z', {0, 0, 0});

    CHECK(names(w, c) == "cba"); // newest first

    CHECK(w.despawn(b)); // middle
    CHECK(names(w, c) == "ca");
    CHECK(w.despawn(d)); // head
    CHECK(names(w, c) == "a");
    CHECK(w.despawn(a)); // last one
    CHECK(names(w, c).empty());
    CHECK(w.at(c).empty());

    CHECK(names(w, {0, 0, 0}) == "z"); // other tiles are untouched
    CHECK(w.find(other) != nullptr);
    CHECK(w.entityCount() == 1);

    CHECK(names(w, {9, 9, 9}).empty()); // out of bounds: empty, not an error
}

static void movement()
{
    TileMap map(3, 3, 0, 0);
    TileId wall = map.tiles().add({"wall", '#', TileFlag::Blocks});
    map.setTile({2, 1, 0}, wall);
    World w(std::move(map));

    EntityId id = w.spawn("hero", '@', {0, 1, 0});
    CHECK(w.move(id, {1, 0, 0}));
    CHECK(w.find(id)->pos() == Coord{1, 1, 0});
    CHECK(names(w, {0, 1, 0}).empty());
    CHECK(names(w, {1, 1, 0}) == "hero");

    CHECK(!w.move(id, {1, 0, 0}));  // into a wall
    CHECK(!w.move(id, {-5, 0, 0})); // out of bounds
    CHECK(w.find(id)->pos() == Coord{1, 1, 0}); // failed moves change nothing
    CHECK(names(w, {1, 1, 0}) == "hero");
}

static void verticalMoves()
{
    TileMap map(3, 3, 0, 1);
    TileId floor = map.tiles().add({"floor", '.', TileFlag::Floor});
    TileId stairs = map.tiles().add({"stairs", '>', TileFlag::Floor | TileFlag::Climb});
    map.fillLevel(0, floor);
    map.setTile({2, 2, 0}, stairs);
    World w(std::move(map));

    EntityId id = w.spawn("hero", '@', {1, 1, 0});
    CHECK(!w.move(id, {0, 0, 1})); // not on stairs

    CHECK(w.moveTo(id, {2, 2, 0}));
    CHECK(w.move(id, {0, 0, 1})); // on stairs
    CHECK(w.find(id)->pos() == Coord{2, 2, 1});
}

static void handles()
{
    World w(TileMap(3, 3, 0, 0));
    EntityId a = w.spawn("a", 'a', {0, 0, 0});
    CHECK(w.despawn(a));
    CHECK(w.find(a) == nullptr);
    CHECK(!w.despawn(a)); // already gone

    EntityId b = w.spawn("b", 'b', {1, 1, 0}); // reuses a's slot
    CHECK(b.index == a.index);
    CHECK(!(b == a));              // but it is a different entity
    CHECK(w.find(a) == nullptr);   // the stale handle does not find it
    CHECK(w.find(b) != nullptr);
    CHECK(w.entityCount() == 1);
}

static void pointersStayPut()
{
    World w(TileMap(3, 3, 0, 0));
    EntityId first = w.spawn("first", 'f', {0, 0, 0});
    const Entity *p = w.find(first);
    for (int i = 0; i < 1000; ++i)
        w.spawn("junk", 'j', {1, 1, 0});
    CHECK(p == w.find(first));
    CHECK(p->name() == "first");
}

static void priorityPicksTop()
{
    World w(TileMap(3, 3, 0, 0));
    const Coord c{1, 1, 0};
    CHECK(w.at(c).top() == nullptr);
    w.spawn("floor item", 'i', c);       // priority 0
    EntityId hero = w.spawn("hero", '@', c, 10);
    w.spawn("another item", 'j', c);     // newest, but lower priority
    CHECK(w.at(c).top() != nullptr);
    CHECK(w.at(c).top()->id() == hero);

    // equal priority: the newest wins
    World v(TileMap(3, 3, 0, 0));
    v.spawn("old", 'o', c);
    EntityId newer = v.spawn("new", 'n', c);
    CHECK(v.at(c).top()->id() == newer);
}

static void everyEntity()
{
    World w(TileMap(3, 3, 0, 0));
    EntityId a = w.spawn("a", 'a', {0, 0, 0});
    w.spawn("b", 'b', {1, 1, 0});
    w.spawn("c", 'c', {2, 2, 0});
    w.despawn(a);
    std::string seen;
    w.forEachEntity([&](const Entity &e) { seen += e.name(); });
    CHECK(seen == "bc");
}

static std::ptrdiff_t count(const World &w, Coord c, Neighborhood n)
{
    auto v = w.neighbors(c, n);
    return std::ranges::distance(v);
}

static void neighbors()
{
    World w(TileMap(3, 3, 0, 2)); // a 3x3x3 block
    CHECK(count(w, {0, 0, 0}, Neighborhood::Four) == 2);
    CHECK(count(w, {0, 0, 0}, Neighborhood::Eight) == 3);
    CHECK(count(w, {0, 0, 0}, Neighborhood::Six) == 3);
    CHECK(count(w, {0, 0, 0}, Neighborhood::TwentySix) == 7);

    CHECK(count(w, {1, 1, 1}, Neighborhood::Four) == 4);
    CHECK(count(w, {1, 1, 1}, Neighborhood::Eight) == 8);
    CHECK(count(w, {1, 1, 1}, Neighborhood::Six) == 6);
    CHECK(count(w, {1, 1, 1}, Neighborhood::TwentySix) == 26);
}

static void radius()
{
    World w(TileMap(3, 3, 0, 2));
    int n = 0;
    w.forEachInRadius({0, 0, 0}, 1, [&](ConstTileRef) { ++n; });
    CHECK(n == 8); // clipped to the map, includes the center
    n = 0;
    w.forEachInRadius({1, 1, 1}, 1, [&](ConstTileRef) { ++n; });
    CHECK(n == 27);
    n = 0;
    w.forEachInRadius({1, 1, 1}, 5, [&](ConstTileRef) { ++n; });
    CHECK(n == 27);
}

static void formatting()
{
    CHECK(std::format("{}", Coord{1, 2, -3}) == "(1,2,-3)");
}

int main()
{
    spawnAndFind();
    tileList();
    movement();
    verticalMoves();
    handles();
    pointersStayPut();
    priorityPicksTop();
    everyEntity();
    neighbors();
    radius();
    formatting();
    return finish("world_test");
}
