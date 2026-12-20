// Walk through every inspector screen and check that what it draws matches the world.
import inspector;
import critters;
import gridworld;
import mapLoader;
import stateMachine;
import terminal;
import view;
import std;
#include "check.h"

using namespace sq;

static constexpr std::string_view MAP = R"(
[legend]
. floor floor
# wall blocks opaque
> stairs floor climb
, cellar floor

[level 0]
#####
#..>#
#####

[level -1]
,,,,,
,,,,,
)";

struct Rig
{
    World world;
    inspector::Context ctx;
    inspector::Machine m;
    EntityId cat, fish, coin;

    Rig() : world(*parseMap(MAP)), ctx{world}, m(ctx)
    {
        cat = critters::spawn(world, critters::CAT, {1, 1, 0});
        fish = critters::spawnFood(world, "fish", 'f', {2, 1, 0}, 6);
        coin = world.spawn("coin", '$', {2, 1, 0});
        ctx.addComponent<critters::Hunger>("Hunger", [](const critters::Hunger &h) { return std::format("{}/{}", h.level, h.hungryAt); });
        ctx.addComponent<critters::Edible>("Edible", [](const critters::Edible &e) { return std::format("nutrition {}", e.nutrition); });
        world.pickUp(cat, fish); // not on the same tile: stays false, checked below
    }

    // What the current screen draws, without escape codes.
    std::string screen()
    {
        std::ostringstream os;
        terminal::setOutput(os);
        m.draw();
        terminal::resetOutput();
        std::string raw = os.str(), plain;
        for (std::size_t i = 0; i < raw.size(); ++i)
        {
            if (raw[i] == '\033')
            {
                while (i < raw.size() && !std::isalpha(static_cast<unsigned char>(raw[i])))
                    ++i;
                continue;
            }
            plain += raw[i];
        }
        return plain;
    }
    std::size_t find(std::string_view label)
    {
        const auto &cmds = m.current()->commands();
        for (std::size_t i = 0; i < cmds.size(); ++i)
            if (cmds[i].label.contains(label))
                return i + 1;
        return 0;
    }
    bool pick(std::string_view label)
    {
        const std::size_t n = find(label);
        if (n)
            m.step(std::to_string(n));
        return n != 0;
    }
};

static void menuAndOverview()
{
    Rig r;
    r.m.push<inspector::Menu>();
    CHECK(r.screen().contains("A 5 x 3 map with 2 levels"));
    CHECK(r.pick("Overview"));
    const std::string s = r.screen();
    CHECK(s.contains("5 x 3 tiles, 2 levels (z -1..0)"));
    CHECK(s.contains("30 cells, 8 bytes each"));
    CHECK(s.contains("3 alive, 0 of them carried"));
    CHECK(s.contains("Hunger") && s.contains("on 1 entities"));
    CHECK(s.contains("Edible") && s.contains("on 1 entities"));
    r.m.step("0");
    CHECK(r.m.current()->title() == "Inspect gridworld");
}

static void tileKinds()
{
    Rig r;
    r.m.push<inspector::Menu>();
    r.pick("Tile kinds");
    const std::string s = r.screen();
    CHECK(s.contains("wall") && s.contains("blocks, opaque"));
    CHECK(s.contains("stairs") && s.contains("floor, climb"));
    CHECK(s.contains("cellar"));
}

static void mapBrowser()
{
    Rig r;
    r.ctx.cursor = {1, 1, 0};
    r.m.push<inspector::MapBrowser>();
    CHECK(r.screen().contains("Level z=0"));
    CHECK(r.screen().contains("h j k l")); // the key help
    r.m.key('l');
    CHECK(r.ctx.cursor == Coord(2, 1, 0));
    r.m.key('k');
    r.m.key('k'); // clamped at the edge
    CHECK(r.ctx.cursor == Coord(2, 0, 0));
    r.m.key(terminal::Key::Down);
    r.m.key('h');
    CHECK(r.ctx.cursor == Coord(1, 1, 0));
    r.m.key('>');
    CHECK(r.ctx.cursor.z == -1);
    r.m.key('>');
    CHECK(r.ctx.cursor.z == -1);
    r.m.key('<');
    r.m.key('<');
    CHECK(r.ctx.cursor.z == 0);
    r.m.key('f');
    CHECK(r.ctx.fog);
    CHECK(r.screen().contains("fog of war on"));
    r.ctx.cursor = {2, 1, 0};
    r.m.key('i');
    CHECK(r.m.current()->title() == "Tile (2,1,0)");
    const std::string s = r.screen();
    CHECK(s.contains("floor") && s.contains("2 entities"));
    CHECK(r.find("fish") && r.find("coin"));
    r.m.step("0");
    r.m.key('v');
    CHECK(r.m.current()->title() == "Vision from (2,1,0)");
    r.m.step("0");
    r.m.key('q');
    CHECK(r.m.finished()); // q left the only screen
}

static void tileDetail()
{
    Rig r;
    r.m.push<inspector::TileDetail>(Coord{3, 1, 0});
    std::string s = r.screen();
    CHECK(s.contains("stairs") && s.contains("climb"));
    CHECK(s.contains("Standable") && s.contains("yes"));
    CHECK(s.contains("up     outside the map"));
    CHECK(s.contains("east   wall"));
    CHECK(s.contains("down   cellar"));
    CHECK(s.contains("0 entities"));

    r.world.map().at({3, 1, 0}).flags |= TileFlag::Hazard;
    CHECK(r.screen().contains("(changed from its kind)"));

    r.m.push<inspector::TileDetail>(Coord{9, 9, 9});
    CHECK(r.screen().contains("Outside the map"));
}

static void vision()
{
    Rig r;
    r.m.push<inspector::Vision>(Coord{1, 1, 0}, 2);
    std::string s = r.screen();
    CHECK(s.contains("Radius 2:"));
    CHECK(s.contains("cat") == false || s.contains("Entities in sight")); // runs without crashing
    CHECK(s.contains("fish") && s.contains("coin"));
    r.pick("farther");
    CHECK(r.screen().contains("Radius 3:"));
    r.pick("closer");
    r.pick("closer");
    r.pick("closer");
    CHECK(r.screen().contains("Radius 1:")); // never below 1
}

static void entities()
{
    Rig r;
    r.m.push<inspector::Menu>();
    r.pick("Entities");
    CHECK(r.m.current()->commands().size() == 3);
    CHECK(r.screen().contains("3 entities"));
    CHECK(r.pick("fish"));
    CHECK(r.m.current()->title() == std::format("Entity #{}", r.fish.index));
    std::string s = r.screen();
    CHECK(s.contains("Position") && s.contains("(2,1,0)"));
    CHECK(s.contains("standing on its tile"));
    CHECK(s.contains("nutrition 6"));
    CHECK(!s.contains("Hunger"));
    CHECK(r.pick("Show its tile"));
    CHECK(r.m.current()->title() == "Tile (2,1,0)");
}

static void carriedEntity()
{
    Rig r;
    r.world.moveTo(r.cat, {2, 1, 0});
    CHECK(r.world.pickUp(r.cat, r.fish));
    r.m.push<inspector::EntityDetail>(r.fish);
    std::string s = r.screen();
    CHECK(s.contains("carried by cat"));
    CHECK(r.find("Carrier: cat"));
    r.m.step("0");
    r.m.push<inspector::EntityDetail>(r.cat);
    s = r.screen();
    CHECK(s.contains("Carrying") && s.contains("fish"));
    CHECK(r.find("Carrying: fish"));
    r.m.step("0");
    r.m.push<inspector::Menu>();
    r.pick("Overview");
    CHECK(r.screen().contains("1 of them carried"));
}

static void components()
{
    Rig r;
    r.m.push<inspector::Menu>();
    r.pick("Components");
    CHECK(r.m.current()->commands().size() == 2);
    CHECK(r.pick("Edible"));
    CHECK(r.m.current()->title() == "Entities with Edible");
    CHECK(r.m.current()->commands().size() == 1);
    CHECK(r.screen().contains("fish"));
}

static void goneEntity()
{
    Rig r;
    r.m.push<inspector::EntityDetail>(r.coin);
    r.world.despawn(r.coin);
    CHECK(r.screen().contains("no longer exists"));
}

static void noComponentsRegistered()
{
    World w(TileMap(3, 3, 0, 0));
    inspector::Context ctx{w};
    inspector::Machine m(ctx);
    m.silent(true);
    m.push<inspector::Components>();
    CHECK(m.current()->commands().empty());
    m.push<inspector::Overview>();
    CHECK(m.depth() == 2);
}

static void links()
{
    Rig r;
    r.m.push<inspector::Menu>();
    CHECK(r.pick("Anchors, triggers"));
    std::string s = r.screen();
    CHECK(s.contains("Anchors") && s.contains("Triggers") && s.contains("Edges"));
    CHECK(s.contains("none")); // the sample map has none of them

    r.world.map().setAnchor("top", {3, 1, 0});
    r.world.map().addTrigger({3, 1, 0}, {.kind = TriggerKind::Link, .when = TriggerWhen::Use, .name = "top"});
    r.world.map().setEdge(Side::East, {"town.map", "gate"});
    r.m.step("0");
    CHECK(r.pick("Anchors, triggers"));
    s = r.screen();
    CHECK(s.contains("top") && s.contains("link"));
    CHECK(s.contains("east") && s.contains("town.map") && s.contains("gate"));
    CHECK(r.pick("Anchor top")); // opens its tile
    CHECK(r.screen().contains("top"));
}

int main()
{
    menuAndOverview();
    tileKinds();
    mapBrowser();
    tileDetail();
    links();
    vision();
    entities();
    carriedEntity();
    components();
    goneEntity();
    noComponentsRegistered();
    return finish("inspector_test");
}
