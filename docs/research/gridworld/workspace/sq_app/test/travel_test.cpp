// Playing the caretaker game across maps: use-tile links, named triggers, edges and trains.
import caretaker;
import critters;
import gridworld;
import inspector;
import realm;
import worldFile;
import terminal;
import view;
import std;
#include "check.h"

using namespace sq;
namespace fs = std::filesystem;

static constexpr std::string_view HOME = R"([legend]
. floor floor
# wall blocks opaque
> s floor climb
< u floor climb

[level 0]
#########
#.......#
#...>...#
#........
#########

[level -1]
#########
#.......#
#.......#
#.......#
#########

[anchors]
up 6 1 -1
down 1 1 0
gate 7 3 0

[triggers]
4 2 0 link up
6 1 -1 link down
2 1 0 named creak

[edges]
east far.map door

[cells]

[entities]
)";

static constexpr std::string_view FAR = R"([legend]
. floor floor
# wall blocks opaque

[level 0]
######
#....#
#....#
######

[anchors]
door 1 1 0
stop 4 2 0

[edges]
west home.map gate
)";

struct Trip
{
    fs::path dir;
    file::Registry registry;
    World world{TileMap(1, 1, 0, 0)};
    std::unique_ptr<realm::Realm> realm;
    inspector::Context ctx{world};
    std::unique_ptr<inspector::Machine> m;

    Trip()
    {
        dir = fs::temp_directory_path() / std::format("gw_trip_{}", std::chrono::steady_clock::now().time_since_epoch().count());
        fs::create_directories(dir);
        std::ofstream(dir / "home.map") << HOME;
        std::ofstream(dir / "far.map") << FAR;
        registry.add<view::Tint>("Tint", [](auto &io, auto &t) { io.field("color", t.color); });
        registry.add<caretaker::Keeper>("Keeper");
        registry.add<caretaker::Train>("Train", [](auto &io, auto &t) {
            io.field("maps", t.maps);
            io.field("anchors", t.anchors);
            io.field("next", t.next);
            io.field("dwell", t.dwell);
            io.field("timer", t.timer);
        });
        realm = std::make_unique<realm::Realm>(world, registry, dir);
        CHECK(realm->start("home.map").has_value());
        ctx.realm = realm.get();
        m = std::make_unique<inspector::Machine>(ctx);
        m->silent(true);
        m->push<caretaker::Play>();
    }
    ~Trip()
    {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
    EntityId adopt(Coord at)
    {
        const EntityId k = world.spawn("keeper", '@', at, 10);
        world.add<caretaker::Keeper>(k);
        ctx.player = k;
        realm->setFocus(k);
        return k;
    }
    Coord where() { return world.find(ctx.player)->pos(); }
};

static void useAndStairs()
{
    Trip t;
    t.adopt({4, 2, 0});
    t.m->key('u'); // the link on the stairs
    CHECK(t.where() == Coord(6, 1, -1));
    t.m->key('u'); // and the one at the bottom
    CHECK(t.where() == Coord(1, 1, 0));
    t.m->key('u');
    CHECK(t.m->message().contains("nothing")); // plain floor: nothing to use here
    CHECK(t.where() == Coord(1, 1, 0));
}

static void namedTrigger()
{
    Trip t;
    t.adopt({1, 1, 0});
    t.m->key('l'); // onto the creaky board
    CHECK(t.where() == Coord(2, 1, 0));
    CHECK(t.m->message().contains("creaks"));
}

static void edgeCrossing()
{
    Trip t;
    t.adopt({8, 3, 0});
    t.m->key('l');
    CHECK(t.realm->activeName() == "far.map");
    CHECK(t.where() == Coord(1, 1, 0));
    CHECK(t.world.find(t.ctx.player) != nullptr && t.ctx.player == t.realm->focus());
    CHECK(t.m->message().contains("far.map"));
    t.m->key('h'); // and back: west is an edge too, but only from x == 0
    CHECK(t.realm->activeName() == "far.map");
}

static void trainRide()
{
    Trip t;
    const EntityId keeper = t.adopt({2, 2, 0});
    const EntityId train = t.world.spawn("train", 'T', {2, 2, 0});
    t.world.add<caretaker::Train>(train, {.maps = {"far.map", "home.map"}, .anchors = {"stop", "gate"}, .dwell = 2, .timer = 2});

    t.m->key('b'); // board
    CHECK(t.world.find(keeper)->carrier() == train);
    t.m->key('l'); // a passenger does not walk
    CHECK(t.world.find(keeper)->carrier() == train && t.m->message().contains("train"));
    for (int i = 0; i < 6 && t.realm->activeName() == "home.map"; ++i)
        t.m->key('.');
    CHECK(t.realm->activeName() == "far.map");
    CHECK(t.world.find(t.ctx.player) && t.world.find(t.ctx.player)->carried());
    CHECK(t.where() == Coord(4, 2, 0));
    t.m->key('b'); // get off
    CHECK(!t.world.find(t.ctx.player)->carried());
    t.m->key('b'); // nothing to board that is not carrying us... no train here to board anymore? the train is here
    CHECK(t.world.find(t.ctx.player)->carried());
}

static void leftBehind()
{
    Trip t;
    t.adopt({2, 2, 0});
    const EntityId train = t.world.spawn("train", 'T', {3, 2, 0});
    t.world.add<caretaker::Train>(train, {.maps = {"far.map"}, .anchors = {"stop"}, .dwell = 1, .timer = 1});
    for (int i = 0; i < 5; ++i)
        t.m->key('.'); // nobody aboard: it waits
    CHECK(t.realm->activeName() == "home.map" && t.world.find(train) != nullptr);
    t.m->key('b');
    CHECK(t.m->message().contains("no train"));
}

int main()
{
    useAndStairs();
    namedTrigger();
    edgeCrossing();
    trainRide();
    leftBehind();
    return finish("travel_test");
}
