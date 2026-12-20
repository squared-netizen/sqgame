// Components: add / get / has / remove, systems with each<>, tile filters, lifetime.
import gridworld;
import std;
#include "check.h"

using namespace sq;

// Components are plain structs. gridworld has never heard of any of these.
struct Hunger
{
    int level{0};
};
struct Edible
{
    int nutrition{5};
};
struct Tag
{
};
struct Named
{
    std::string text;
};

static World makeWorld() { return World(TileMap(6, 6, 0, 0)); }

static void addGetRemove()
{
    World w = makeWorld();
    EntityId e = w.spawn("cat", 'c', {1, 1, 0});

    CHECK(!w.has<Hunger>(e));
    CHECK(w.get<Hunger>(e) == nullptr);

    Hunger *h = w.add<Hunger>(e, {.level = 3});
    CHECK(h != nullptr && h->level == 3);
    CHECK(w.has<Hunger>(e));
    CHECK(w.get<Hunger>(e) == h); // same storage, not a copy

    h->level = 7; // writing through the pointer is the entity's state
    CHECK(w.get<Hunger>(e)->level == 7);

    w.add<Tag>(e); // default-constructed, empty struct
    CHECK(w.has<Tag>(e));
    CHECK(!w.has<Edible>(e)); // other types are independent

    CHECK(w.remove<Hunger>(e));
    CHECK(!w.has<Hunger>(e));
    CHECK(!w.remove<Hunger>(e));
    CHECK(w.has<Tag>(e));
}

static void addReplaces()
{
    World w = makeWorld();
    EntityId e = w.spawn("x", 'x', {0, 0, 0});
    Hunger *a = w.add<Hunger>(e, {.level = 1});
    Hunger *b = w.add<Hunger>(e, {.level = 2});
    CHECK(a == b); // replaced in place
    CHECK(w.get<Hunger>(e)->level == 2);
}

static void withEntityOverloads()
{
    World w = makeWorld();
    EntityId e = w.spawn("x", 'x', {2, 2, 0});
    w.add<Named>(e, {"fluffy"});
    const Entity &ent = *w.find(e);
    CHECK(w.has<Named>(ent));
    CHECK(w.get<Named>(ent)->text == "fluffy");

    const World &cw = w; // const world: const access
    CHECK(cw.get<Named>(e)->text == "fluffy");
    CHECK(cw.has<Named>(e));
}

static void deadHandles()
{
    World w = makeWorld();
    EntityId e = w.spawn("x", 'x', {0, 0, 0});
    w.add<Hunger>(e);
    w.despawn(e);

    CHECK(!w.has<Hunger>(e));                // gone with the entity
    CHECK(w.add<Hunger>(e) == nullptr);      // cannot attach to a dead handle
    CHECK(w.add<Hunger>(NO_ENTITY) == nullptr);

    // the slot is reused by a new entity, which must not inherit the old state
    EntityId f = w.spawn("y", 'y', {0, 0, 0});
    CHECK(f.index == e.index);
    CHECK(!w.has<Hunger>(f));
    CHECK(!w.has<Hunger>(e));
}

static void pointersStayPut()
{
    World w = makeWorld();
    EntityId first = w.spawn("first", 'f', {0, 0, 0});
    Hunger *h = w.add<Hunger>(first, {.level = 42});
    for (int i = 0; i < 1000; ++i)
        w.add<Hunger>(w.spawn("n", 'n', {1, 1, 0}), {.level = i});
    CHECK(h == w.get<Hunger>(first));
    CHECK(h->level == 42);
}

static void eachSingle()
{
    World w = makeWorld();
    EntityId a = w.spawn("a", 'a', {0, 0, 0});
    EntityId b = w.spawn("b", 'b', {1, 0, 0});
    w.spawn("c", 'c', {2, 0, 0}); // no Hunger
    w.add<Hunger>(a, {.level = 1});
    w.add<Hunger>(b, {.level = 2});

    int visited = 0;
    w.each<Hunger>([&](EntityId, Hunger &h) {
        ++visited;
        h.level += 10; // edits stick
    });
    CHECK(visited == 2);
    CHECK(w.get<Hunger>(a)->level == 11 && w.get<Hunger>(b)->level == 12);

    // a type nobody ever added is not an error
    int none = 0;
    w.each<Named>([&](EntityId, Named &) { ++none; });
    CHECK(none == 0);
}

static void eachSeveral()
{
    World w = makeWorld();
    EntityId both = w.spawn("both", 'b', {0, 0, 0});
    EntityId onlyH = w.spawn("h", 'h', {1, 0, 0});
    EntityId onlyE = w.spawn("e", 'e', {2, 0, 0});
    w.add<Hunger>(both);
    w.add<Edible>(both, {9});
    w.add<Hunger>(onlyH);
    w.add<Edible>(onlyE);

    std::vector<EntityId> hit;
    w.each<Hunger, Edible>([&](EntityId id, Hunger &, Edible &e) {
        hit.push_back(id);
        CHECK(e.nutrition == 9);
    });
    CHECK(hit.size() == 1 && hit[0] == both);

    // the same entities come out whichever component leads
    int n = 0;
    w.each<Edible, Hunger>([&](EntityId, Edible &, Hunger &) { ++n; });
    CHECK(n == 1);
    (void)onlyH;
    (void)onlyE;
}

static void eachConst()
{
    World w = makeWorld();
    w.add<Hunger>(w.spawn("a", 'a', {0, 0, 0}), {.level = 4});
    const World &cw = w;
    int total = 0;
    cw.each<Hunger>([&](EntityId, const Hunger &h) { total += h.level; });
    CHECK(total == 4);
}

static void eachWhileChanging()
{
    World w = makeWorld();
    std::vector<EntityId> ids;
    for (int i = 0; i < 5; ++i)
    {
        ids.push_back(w.spawn("n", 'n', {i, 0, 0}));
        w.add<Hunger>(ids.back(), {.level = i});
    }

    // a system may despawn other entities and add components to anyone
    w.each<Hunger>([&](EntityId id, Hunger &) {
        if (id == ids[0])
            w.despawn(ids[3]);
        w.add<Tag>(id);
    });
    CHECK(!w.has<Tag>(ids[3]));
    CHECK(w.has<Tag>(ids[0]) && w.has<Tag>(ids[1]) && w.has<Tag>(ids[2]) && w.has<Tag>(ids[4]));
}

static void tileFilter()
{
    World w = makeWorld();
    const Coord c{2, 2, 0};
    EntityId apple = w.spawn("apple", 'a', c);
    w.spawn("rock", 'r', c);
    EntityId pear = w.spawn("pear", 'p', c);
    w.add<Edible>(apple);
    w.add<Edible>(pear);

    auto edible = w.at(c).with<Edible>();
    CHECK(std::ranges::distance(edible) == 2);

    std::string names;
    for (const Entity &e : w.at(c).with<Edible>())
        names += e.name() + ",";
    CHECK(names == "pear,apple,"); // newest first

    auto none = w.at(c).with<Hunger>();
    CHECK(none.empty());

    // works from a const world too
    const World &cw = w;
    CHECK(std::ranges::distance(cw.at(c).with<Edible>()) == 2);
}

int main()
{
    addGetRemove();
    addReplaces();
    withEntityOverloads();
    deadHandles();
    pointersStayPut();
    eachSingle();
    eachSeveral();
    eachConst();
    eachWhileChanging();
    tileFilter();
    return finish("component_test");
}
