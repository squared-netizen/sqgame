import caretaker;
import critters;
import demos;
import gridworld;
import inspector;
import realm;
import stateMachine;
import terminal;
import view;
import worldFile;
import std;

using namespace sq;

// The world is a text file (see worldFile.cppm for the format). The program looks for
// assets/test.map in a few places so it runs from the project folder or from build/.
namespace
{
    namespace fs = std::filesystem;

    struct Session
    {
        file::Registry registry; // how every component is read and written
        fs::path dir;            // the folder holding test.map (and the other maps)

        fs::path saveDir() const { return dir / "save"; } // a saved game: one file per map visited
        bool hasSave() const { return fs::exists(saveDir() / "realm.txt"); }
    };

    std::optional<fs::path> findAssets()
    {
        for (const char *candidate : {"sq_app/assets", "assets", "../sq_app/assets", "../../sq_app/assets"})
            if (fs::exists(fs::path(candidate) / "test.map"))
                return fs::path(candidate);
        return std::nullopt;
    }

    // After the realm loaded a map: find the keeper in it and point the screens at it.
    std::expected<void, std::string> adopt(inspector::Context &ctx)
    {
        EntityId keeper;
        ctx.world.each<caretaker::Keeper>([&](EntityId id, caretaker::Keeper &) { keeper = id; });
        if (!keeper)
            return std::unexpected(std::format("{}: no entity has the Keeper component", ctx.realm->activeName()));
        ctx.player = keeper;
        ctx.realm->setFocus(keeper);
        ctx.cursor = ctx.world.find(keeper)->pos();
        return {};
    }

    std::expected<void, std::string> startOver(inspector::Context &ctx)
    {
        if (auto r = ctx.realm->start("test.map"); !r)
            return r;
        return adopt(ctx);
    }

    // Home: the first screen. A plain numbered menu: each command opens a screen or does one thing.
    class Home : public inspector::Screen
    {
        Session &m_session;

      public:
        explicit Home(Session &s) : m_session(s) {}
        std::string title() const override { return "Critter caretaker"; }

        void show(inspector::Machine &) override
        {
            std::println(terminal::out(), "  Look after the cat and the kitten: pick up food, bring it close, feed them.");
        }

        void build(inspector::Machine &) override
        {
            add("Play", [](inspector::Machine &m) { m.push<caretaker::Play>(); });
            add("Inspect gridworld", [](inspector::Machine &m) { m.push<inspector::Menu>(); });
            add("Save the game", [this](inspector::Machine &m) {
                auto r = m.ctx().realm->saveAll(m_session.saveDir());
                m.say(r ? std::format("Saved to {}.", m_session.saveDir().string()) : "Could not save: " + r.error());
            });
            if (m_session.hasSave())
                add("Load the saved game", [this](inspector::Machine &m) {
                    auto r = m.ctx().realm->restore(m_session.saveDir());
                    if (r)
                        r = adopt(m.ctx());
                    m.say(r ? "Loaded." : "Could not load: " + r.error());
                });
            add("Start over from test.map", [](inspector::Machine &m) {
                auto r = startOver(m.ctx());
                m.say(r ? "Back to the start." : "Could not load: " + r.error());
            });
            add("Print the API demos", [](inspector::Machine &) {
                terminal::clear();
                demos::run();
                terminal::pause();
            });
        }
    };
}

int main()
{
    Session session;
    const auto assets = findAssets();
    if (!assets)
    {
        std::println(std::cerr, "cannot find sq_app/assets/test.map (run from the project folder)");
        return 1;
    }
    session.dir = *assets;

    // Every component a saved game can contain.
    critters::registerComponents(session.registry);
    caretaker::registerComponents(session.registry);
    session.registry.add<view::Tint>("Tint", [](auto &io, auto &t) { io.field("color", t.color); });

    World world{TileMap(1, 1, 0, 0)}; // the active world: the realm fills it, and swaps it when you change maps
    realm::Realm realm(world, session.registry, session.dir);
    inspector::Context ctx{world};
    ctx.realm = &realm;

    // What the inspector can show about them.
    ctx.addComponent<critters::Hunger>("Hunger", [](const critters::Hunger &h) {
        return std::format("{}/{}{}", h.level, h.hungryAt, h.hungry() ? " (hungry)" : "");
    });
    ctx.addComponent<critters::Edible>("Edible",
                                       [](const critters::Edible &e) { return std::format("nutrition {}", e.nutrition); });
    ctx.addComponent<critters::Senses>("Senses", [](const critters::Senses &s) { return std::format("radius {}", s.radius); });
    ctx.addComponent<critters::Mind>("Mind", [](const critters::Mind &m) { return std::format("{} food remembered", m.food.size()); });
    ctx.addComponent<view::Tint>("Tint", [](const view::Tint &t) { return std::format("color code {}", static_cast<int>(t.color)); });
    ctx.addComponent<caretaker::Train>("Train", [](const caretaker::Train &t) {
        return std::format("{} stops, next {}", t.maps.size(), t.maps.empty() ? std::string("-") : t.maps[t.next % t.maps.size()]);
    });
    ctx.addComponent<caretaker::Keeper>("Keeper", [](const caretaker::Keeper &) { return std::string("the player"); });

    if (auto r = startOver(ctx); !r)
    {
        std::println(std::cerr, "{}", r.error());
        return 1;
    }

    inspector::Machine machine(ctx);
    machine.push<Home>(session);
    machine.run();
}
