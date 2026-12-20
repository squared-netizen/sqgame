// Carrying: items held by an entity instead of standing on a tile.
import gridworld;
import std;
#include "check.h"

using namespace sq;

static World room()
{
    return World(TileMap(6, 6, 0, 0));
}

static std::size_t count(const auto &range)
{
    std::size_t n = 0;
    for ([[maybe_unused]] const auto &e : range)
        ++n;
    return n;
}

static void pickUpAndDrop()
{
    World w = room();
    EntityId me = w.spawn("me", '@', {1, 1, 0});
    EntityId key = w.spawn("key", 'k', {1, 1, 0});
    EntityId far = w.spawn("far", 'f', {3, 3, 0});

    CHECK(!w.pickUp(me, far));  // not on the same tile
    CHECK(!w.pickUp(me, me));   // not itself
    CHECK(w.pickUp(me, key));
    CHECK(w.find(key)->carried() && w.find(key)->carrier() == me);
    CHECK(count(w.held(me)) == 1);
    CHECK(count(w.at({1, 1, 0}).entities()) == 1); // only me; the key is not on the tile
    CHECK(!w.pickUp(me, key));                     // already carried

    CHECK(w.drop(key));
    CHECK(!w.find(key)->carried());
    CHECK(count(w.held(me)) == 0);
    CHECK(count(w.at({1, 1, 0}).entities()) == 2);
    CHECK(!w.drop(key)); // not carried any more
}

static void followsCarrier()
{
    World w = room();
    EntityId me = w.spawn("me", '@', {1, 1, 0});
    EntityId key = w.spawn("key", 'k', {1, 1, 0});
    EntityId bag = w.spawn("bag", 'b', {1, 1, 0});
    CHECK(w.pickUp(me, bag));
    CHECK(w.pickUp(bag, key)); // nesting: key in bag in my hands
    CHECK(w.move(me, {1, 0, 0}));
    CHECK(w.find(me)->pos() == Coord(2, 1, 0));
    CHECK(w.find(bag)->pos() == Coord(2, 1, 0));
    CHECK(w.find(key)->pos() == Coord(2, 1, 0));
    CHECK(!w.moveTo(key, {4, 4, 0})); // carried things cannot move on their own
    CHECK(!w.move(bag, {0, 1, 0}));
    CHECK(w.drop(bag));
    CHECK(w.find(key)->carrier() == bag); // still in the bag
    CHECK(w.move(bag, {0, 1, 0}));
    CHECK(w.find(key)->pos() == Coord(2, 2, 0));
}

static void cycles()
{
    World w = room();
    EntityId a = w.spawn("a", 'a', {1, 1, 0});
    EntityId b = w.spawn("b", 'b', {1, 1, 0});
    CHECK(w.pickUp(a, b));
    CHECK(!w.pickUp(b, a)); // would put a inside b inside a
}

static void despawning()
{
    World w = room();
    EntityId me = w.spawn("me", '@', {1, 1, 0});
    EntityId key = w.spawn("key", 'k', {1, 1, 0});
    EntityId coin = w.spawn("coin", '$', {1, 1, 0});
    w.pickUp(me, key);
    w.pickUp(me, coin);
    w.despawn(key); // a carried item leaves the carrier's list
    CHECK(count(w.held(me)) == 1);

    w.despawn(me); // a carrier drops what it holds on its tile
    CHECK(w.find(coin) && !w.find(coin)->carried());
    CHECK(w.find(coin)->pos() == Coord(1, 1, 0));
    CHECK(count(w.at({1, 1, 0}).entities()) == 1);
}

struct Weight
{
    int kg{1};
};

static void componentsSurvive()
{
    World w = room();
    EntityId me = w.spawn("me", '@', {1, 1, 0});
    EntityId rock = w.spawn("rock", 'o', {1, 1, 0});
    w.add<Weight>(rock, {9});
    w.pickUp(me, rock);
    CHECK(w.get<Weight>(rock) && w.get<Weight>(rock)->kg == 9);
    int n = 0;
    w.each<Weight>([&](EntityId, Weight &) { ++n; });
    CHECK(n == 1);
}

int main()
{
    pickUpAndDrop();
    followsCarrier();
    cycles();
    despawning();
    componentsSurvive();
    return finish("carry_test");
}
