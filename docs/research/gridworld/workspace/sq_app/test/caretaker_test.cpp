import caretaker;
import critters;
import gridworld;
import inspector;
import mapLoader;
import terminal;
import view;
import std;
#include "check.h"

using namespace sq;

struct Game
{
    World world;
    inspector::Context ctx;
    inspector::Machine m;
    EntityId keeper, cat, fish;

    Game() : world(*parseMap("[legend]\n. floor floor\n# wall blocks opaque\n> s floor climb\n< u floor climb\n"
                             "[level 0]\n#######\n#.....#\n#..>..#\n#######\n"
                             "[level -1]\n#######\n#.....#\n#..<..#\n#######\n")),
             ctx{world}, m(ctx)
    {
        keeper = world.spawn("keeper", '@', {1, 1, 0}, 10);
        cat = critters::spawn(world, critters::CAT, {2, 1, 0});
        fish = critters::spawnFood(world, "fish", 'f', {1, 1, 0}, 6);
        ctx.player = keeper;
        m.silent(true);
        m.push<caretaker::Play>();
    }
    int hunger() { return world.get<critters::Hunger>(cat)->level; }
    Coord where() { return world.find(keeper)->pos(); }
};

static void walking()
{
    Game g;
    g.m.key('l');
    CHECK(g.where() == Coord(2, 1, 0));
    CHECK(g.m.message() == "You walk east.");
    g.m.key('j');
    CHECK(g.where() == Coord(2, 2, 0));
    g.m.key(terminal::Key::Left);
    CHECK(g.where() == Coord(1, 2, 0));
    g.m.key('k');
    CHECK(g.where() == Coord(1, 1, 0));

    // walking into a wall is refused and takes no time
    const int before = g.hunger();
    g.m.key('k');
    CHECK(g.m.message().contains("cannot walk north"));
    CHECK(g.hunger() == before);
    CHECK(g.where() == Coord(1, 1, 0));
}

static void pickUpAndFeed()
{
    Game g;
    g.m.key('g'); // only the fish is here: picked up at once
    CHECK(g.world.find(g.fish)->carrier() == g.keeper);
    CHECK(g.m.message() == "You pick up the fish.");
    CHECK(g.m.depth() == 1);
    CHECK(g.hunger() == 1); // picking up took a turn

    g.world.moveTo(g.cat, {2, 1, 0});
    g.world.get<critters::Hunger>(g.cat)->level = 4;
    g.m.key('f'); // one critter, one food: done at once
    CHECK(g.hunger() <= 1);
    CHECK(!g.world.find(g.fish));
    CHECK(g.m.message().contains("eats the fish"));

    g.m.key('f');
    CHECK(g.m.message().contains("Nobody close enough"));
}

static void choosingFromAMenu()
{
    Game g;
    g.world.spawn("coin", '$', {1, 1, 0});
    g.m.key('g'); // two things here: a menu opens
    CHECK(g.m.depth() == 2 && g.m.current()->title() == "Pick up what?");
    CHECK(g.m.current()->commands().size() == 2);
    g.m.step("1"); // choosing acts, takes a turn and closes the menu
    CHECK(g.m.depth() == 1);
    std::size_t carried = 0;
    for ([[maybe_unused]] const Entity &e : g.world.held(g.keeper))
        ++carried;
    CHECK(carried == 1);
    CHECK(g.m.message().contains("You pick up"));

    g.m.key('g'); // one thing left: no menu
    CHECK(g.m.depth() == 1);
    g.m.key('d'); // two carried: menu
    CHECK(g.m.current()->title() == "Drop what?");
    g.m.step("0"); // back out without dropping
    CHECK(g.m.depth() == 1);
    g.m.key('d');
    g.m.step("1");
    g.m.key('d');
    g.m.key('d'); // nothing left to drop after the last one
    g.m.key('d');
    CHECK(g.m.message().contains("carrying nothing") || g.m.message().contains("You drop"));
}

static void dropAndWait()
{
    Game g;
    g.m.key('g');
    g.m.key('d');
    CHECK(!g.world.find(g.fish)->carried());
    CHECK(g.m.message() == "You drop the fish.");
    const int h = g.hunger();
    g.m.key('W');
    CHECK(g.hunger() != h); // five turns passed
    g.m.key('.');
    CHECK(g.m.message() == "Time passes.");
}

static void climbing()
{
    Game g;
    g.m.key('>');
    CHECK(g.m.message().contains("cannot climb")); // plain floor
    g.world.moveTo(g.keeper, {3, 2, 0});           // on the stairs
    g.m.key('>');
    CHECK(g.where() == Coord(3, 2, -1));
    g.m.key('<');
    CHECK(g.where() == Coord(3, 2, 0));
}

static void inspectOnTop()
{
    Game g;
    g.m.key('i');
    CHECK(g.m.current()->title() == "Inspect gridworld");
    g.m.step("0");
    CHECK(g.m.current()->title() == "Caretaker");
    g.m.key('?');
    CHECK(g.m.message().contains("Walk with"));
}

static void leaving()
{
    Game g;
    g.m.key('z'); // unused
    CHECK(!g.m.finished());
    g.m.key('q');
    CHECK(g.m.finished());
    Game h;
    h.m.key(terminal::Key::CtrlC);
    CHECK(h.m.finished());
}

static void noKeeper()
{
    Game g;
    g.world.despawn(g.keeper);
    g.m.key('l'); // does nothing, does not crash
    CHECK(!g.m.finished());
    g.m.silent(false);
    std::ostringstream os;
    terminal::setOutput(os);
    g.m.draw();
    terminal::resetOutput();
    CHECK(os.str().contains("no keeper"));
}

static void drawsTheLevel()
{
    Game g;
    g.m.silent(false);
    std::ostringstream os;
    terminal::setOutput(os);
    g.m.draw();
    terminal::resetOutput();
    const std::string s = os.str();
    CHECK(s.contains("@") && s.contains("cat at"));
    CHECK(s.contains("carrying: nothing"));
    CHECK(s.contains("hjkl walk"));
}

int main()
{
    walking();
    pickUpAndFeed();
    choosingFromAMenu();
    dropAndWait();
    climbing();
    inspectOnTop();
    leaving();
    noKeeper();
    drawsTheLevel();
    return finish("caretaker_test");
}
