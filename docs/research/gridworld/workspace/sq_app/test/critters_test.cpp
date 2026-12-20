// The critters module, tested through gridworld's public API only.
import critters;
import gridworld;
import terminal;
import std;
#include "check.h"

using namespace sq;
using namespace critters;

static void speciesInheritance()
{
    CHECK(inherited(CAT, &Species::glyph, '?') == 'c');
    CHECK(inherited(KITTEN, &Species::glyph, '?') == 'k');                      // its own
    CHECK(inherited(KITTEN, &Species::hungryAt, 99) == 3);                       // its own
    CHECK(inherited(KITTEN, &Species::sight, 99) == 7);                          // from CAT
    CHECK(inherited(KITTEN, &Species::color, terminal::Color::Default) == terminal::Color::Yellow);
    Species blank{.name = "blank"};
    CHECK(inherited(blank, &Species::sight, 99) == 99);                          // nobody set it
}

static void spawnAttachesComponents()
{
    World w(TileMap(5, 5, 0, 0));
    EntityId k = critters::spawn(w, KITTEN, {1, 1, 0});
    CHECK(k);
    CHECK(w.find(k)->glyph() == 'k' && w.find(k)->name() == "kitten");
    CHECK(w.has<Hunger>(k) && w.has<Senses>(k) && w.has<Mind>(k));
    CHECK(w.get<Hunger>(k)->hungryAt == 3);
    CHECK(w.get<Senses>(k)->radius == 7);
    CHECK(!critters::spawn(w, CAT, {9, 9, 0})); // out of bounds
}

static void hungerGrows()
{
    World w(TileMap(5, 5, 0, 0));
    EntityId c = critters::spawn(w, CAT, {1, 1, 0});
    for (int i = 0; i < 3; ++i)
        hunger(w);
    CHECK(w.get<Hunger>(c)->level == 3);
    CHECK(!w.get<Hunger>(c)->hungry());
    hunger(w);
    hunger(w);
    CHECK(w.get<Hunger>(c)->hungry());
}

// A hungry cat finds food in a room and eats it.
static void eatsFood()
{
    World w(TileMap(8, 1, 0, 0));
    EntityId cat = critters::spawn(w, CAT, {1, 0, 0});
    EntityId fish = spawnFood(w, "fish", 'f', {5, 0, 0}, 20); // big: it gets hungrier while walking
    w.get<Hunger>(cat)->level = 5;                            // already hungry

    for (int i = 0; i < 20 && w.find(fish); ++i)
        tick(w);
    CHECK(w.find(fish) == nullptr);                // eaten
    CHECK(w.get<Hunger>(cat)->level < 5);          // and it helped
    CHECK(w.find(cat)->pos() == (Coord{5, 0, 0})); // it walked to where the fish was
}

static void ignoresFoodWhenNotHungry()
{
    World w(TileMap(8, 1, 0, 0));
    EntityId cat = critters::spawn(w, CAT, {1, 0, 0});
    EntityId fish = spawnFood(w, "fish", 'f', {3, 0, 0}, 4);
    perceive(w); // sees it...
    think(w);    // ...but is not hungry yet
    CHECK(w.get<Mind>(cat)->food.size() == 1);
    CHECK(w.find(fish) != nullptr);
    CHECK(w.find(cat)->pos() == (Coord{1, 0, 0}));
}

static void cannotSeeThroughWalls()
{
    TileMap map(8, 1, 0, 0);
    TileId wall = map.tiles().add({"wall", '#', TileFlag::Blocks | TileFlag::Opaque});
    map.setTile({3, 0, 0}, wall);
    World w(std::move(map));
    EntityId cat = critters::spawn(w, CAT, {1, 0, 0});
    spawnFood(w, "fish", 'f', {5, 0, 0}, 4);
    for (int i = 0; i < 10; ++i)
        tick(w);
    CHECK(w.get<Mind>(cat)->food.empty()); // never noticed it
    CHECK(w.find(cat)->pos() == (Coord{1, 0, 0}));
}

static void forgetsFoodThatIsGone()
{
    World w(TileMap(8, 1, 0, 0));
    EntityId cat = critters::spawn(w, CAT, {1, 0, 0});
    EntityId fish = spawnFood(w, "fish", 'f', {3, 0, 0}, 4);
    perceive(w);
    CHECK(w.get<Mind>(cat)->food.size() == 1);
    w.despawn(fish); // someone else ate it
    perceive(w);
    CHECK(w.get<Mind>(cat)->food.empty());
}

static void describesItself()
{
    World w(TileMap(5, 5, 0, 0));
    EntityId c = critters::spawn(w, CAT, {2, 2, 0});
    CHECK(describe(w, c) == "cat at (2,2,0): hunger 0/5, remembers 0 food");
    w.despawn(c);
    CHECK(describe(w, c) == "(gone)");
}

static void feeding()
{
    World w(TileMap(6, 6, 0, 0));
    EntityId c = critters::spawn(w, CAT, {1, 1, 0});
    w.get<Hunger>(c)->level = 5;
    EntityId near = spawnFood(w, "fish", 'f', {2, 2, 0}, 3);
    EntityId far = spawnFood(w, "milk", 'm', {4, 4, 0}, 3);
    CHECK(!feed(w, c, far));
    CHECK(w.find(far));
    CHECK(feed(w, c, near));
    CHECK(w.get<Hunger>(c)->level == 2);
    CHECK(!w.find(near));
    CHECK(!feed(w, c, near)); // gone
    EntityId stone = w.spawn("stone", 'o', {1, 1, 0});
    CHECK(!feed(w, c, stone)); // not edible
}

static void carriedFoodIsIgnored()
{
    World w(TileMap(8, 3, 0, 0));
    EntityId cat = critters::spawn(w, CAT, {1, 1, 0});
    EntityId keeper = w.spawn("keeper", '@', {5, 1, 0});
    EntityId fish = spawnFood(w, "fish", 'f', {5, 1, 0}, 6);
    w.pickUp(keeper, fish);
    w.get<Hunger>(cat)->level = 9;
    for (int i = 0; i < 5; ++i)
        tick(w);
    CHECK(w.find(cat)->pos() == Coord(1, 1, 0)); // it did not chase the carried fish
    CHECK(w.find(fish));
}

int main()
{
    speciesInheritance();
    spawnAttachesComponents();
    hungerGrows();
    eatsFood();
    ignoresFoodWhenNotHungry();
    cannotSeeThroughWalls();
    forgetsFoodThatIsGone();
    describesItself();
    feeding();
    carriedFoodIsIgnored();
    return finish("critters_test");
}
