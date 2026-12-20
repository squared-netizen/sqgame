// The play screen of the critter-caretaker game: you walk around the map with the keys below and
// each action that takes time is followed by one tick of the critters' systems.
//
//   h j k l / arrows   walk west, south, north, east       < >   climb up / down stairs
//   u use              use the tile you stand on           b     board / leave a train
//   g get              pick things up                      d     drop
//   f feed             feed a critter with carried food    . W   wait one / five turns
//   i                  the inspector                       ?     this help      q   back
//
// When an action needs a choice (which item? which critter?) it opens a numbered menu screen.
// The keeper is the entity named by ctx.player; it carries the Keeper tag so a saved game knows it.
//
// With a realm (ctx.realm) the world can have several maps: walking off an edge or onto an exit,
// or riding a Train, takes the keeper to another map and the screen follows.
export module caretaker;

import std;
import gridworld;
import stateMachine;
import terminal;
import view;
import critters;
import inspector;
import realm;
import worldFile;

export namespace caretaker
{
    // Marks the entity the user controls. Its fields are none; the tag is what a save file needs.
    struct Keeper
    {
    };

    // A train: an entity that carries its passengers from stop to stop. Once someone is aboard it
    // waits `dwell` turns, then goes to the next stop (an anchor in some map) and keeps cycling.
    // Getting on is being picked up by the train; getting off is being dropped.
    struct Train
    {
        std::vector<std::string> maps;    // stop i is the anchor anchors[i] in the map maps[i]
        std::vector<std::string> anchors;
        std::uint32_t next{0};            // the stop it goes to next
        int dwell{3};                     // turns it waits once someone is aboard
        int timer{3};
    };

    void registerComponents(sq::file::Registry &reg)
    {
        reg.add<Keeper>("Keeper");
        reg.add<Train>("Train", [](auto &io, auto &t) {
            io.field("maps", t.maps);
            io.field("anchors", t.anchors);
            io.field("next", t.next);
            io.field("dwell", t.dwell);
            io.field("timer", t.timer);
        });
    }

    // The trains in this world each take a turn: one with passengers counts down, then departs.
    void trains(sq::World &w)
    {
        w.each<Train>([&](sq::EntityId id, Train &t) {
            if (t.maps.empty() || t.maps.size() != t.anchors.size())
                return;
            bool aboard = false;
            for ([[maybe_unused]] const sq::Entity &p : w.held(id))
                aboard = true;
            if (!aboard)
            {
                t.timer = t.dwell; // an empty train waits
                return;
            }
            if (--t.timer > 0)
                return;
            t.timer = t.dwell;
            const std::size_t stop = t.next % t.maps.size();
            t.next = static_cast<std::uint32_t>((stop + 1) % t.maps.size());
            w.exitTo(id, t.maps[stop], t.anchors[stop]);
        });
    }

    using Machine = sq::inspector::Machine;

    // What a named trigger means in this game.
    std::string describe(const sq::TriggerEvent &ev)
    {
        if (ev.trigger.name == "creak")
            return "The floorboard creaks.";
        return std::format("({} triggered)", ev.trigger.name);
    }

    // Everything that happens after the keeper acts: the critters and trains take their turn, then any
    // crossing between maps is carried out. Returns what to tell the player (may be empty).
    std::string endTurn(Machine &m)
    {
        auto &ctx = m.ctx();
        critters::tick(ctx.world);
        trains(ctx.world);

        std::string notes;
        std::vector<sq::TriggerEvent> events;
        if (ctx.realm)
        {
            sq::realm::Report report = ctx.realm->process();
            events = std::move(report.events);
            for (const std::string &e : report.errors)
                notes += " " + e;
            if (report.mapChanged)
            {
                ctx.player = ctx.realm->focus();
                if (const sq::Entity *keeper = ctx.world.find(ctx.player))
                    ctx.cursor = keeper->pos();
                notes += std::format(" You are now in {}.", ctx.realm->activeName());
            }
        }
        else
            events = ctx.world.takeEvents();
        for (const sq::TriggerEvent &ev : events)
            if (ev.trigger.kind == sq::TriggerKind::Named)
                notes += " " + describe(ev);
        return notes;
    }

    // A menu of things to pick from; choosing one runs `act`, takes a turn and closes the menu.
    class Choose : public sq::inspector::Screen
    {
      public:
        struct Option
        {
            std::string label;
            std::function<std::string(sq::World &)> act; // returns what to tell the player
        };

        Choose(std::string title, std::vector<Option> options) : m_title(std::move(title)), m_options(std::move(options)) {}
        std::string title() const override { return m_title; }
        void build(Machine &) override
        {
            for (const Option &o : m_options)
                add(o.label, [act = o.act](Machine &m) {
                    const std::string said = act(m.ctx().world);
                    const std::string notes = endTurn(m);
                    m.say(said + notes);
                    m.pop();
                });
        }

      private:
        std::string m_title;
        std::vector<Option> m_options;
    };

    class Play : public sq::inspector::Screen
    {
        // Walk, climb: a move that works takes a turn.
        static void move(Machine &m, sq::Coord delta, const char *what)
        {
            if (const sq::Entity *me = m.ctx().world.find(m.ctx().player); me && me->carried())
            {
                m.say("You are on a train. Press b to get off.");
                return;
            }
            if (m.ctx().world.move(m.ctx().player, delta))
            {
                const std::string notes = endTurn(m);
                m.say(std::format("You {}.", what) + notes);
            }
            else
                m.say(std::format("You cannot {} here.", what));
        }

        static void turns(Machine &m, int n)
        {
            std::string notes;
            for (int i = 0; i < n; ++i)
                notes += endTurn(m);
            m.say((n == 1 ? "Time passes." : "A while passes.") + notes);
        }

        // Pick an action from a list: nothing -> say so, one -> do it, several -> a menu.
        static void offer(Machine &m, std::string title, std::string none, std::vector<Choose::Option> options)
        {
            if (options.empty())
                m.say(std::move(none));
            else if (options.size() == 1)
            {
                const std::string said = options[0].act(m.ctx().world);
                const std::string notes = endTurn(m);
                m.say(said + notes);
            }
            else
                m.push<Choose>(std::move(title), std::move(options));
        }

        static void get(Machine &m)
        {
            using namespace sq;
            const World &w = m.ctx().world;
            const EntityId me = m.ctx().player;
            std::vector<Choose::Option> options;
            for (const Entity &e : w.at(w.find(me)->pos()).entities())
                if (e.id() != me)
                    options.push_back({std::format("Pick up the {}", e.name()), [me, item = e.id()](World &w) {
                                           const std::string name = w.find(item) ? w.find(item)->name() : "thing";
                                           return w.pickUp(me, item) ? std::format("You pick up the {}.", name)
                                                                     : std::format("You cannot pick up the {}.", name);
                                       }});
            offer(m, "Pick up what?", "There is nothing here to pick up.", std::move(options));
        }

        static void drop(Machine &m)
        {
            using namespace sq;
            const World &w = m.ctx().world;
            std::vector<Choose::Option> options;
            for (const Entity &e : w.held(m.ctx().player))
                options.push_back({std::format("Drop the {}", e.name()), [item = e.id()](World &w) {
                                       const std::string name = w.find(item) ? w.find(item)->name() : "thing";
                                       return w.drop(item) ? std::format("You drop the {}.", name) : std::string("You cannot drop that.");
                                   }});
            offer(m, "Drop what?", "You are carrying nothing.", std::move(options));
        }

        static void use(Machine &m)
        {
            if (m.ctx().world.use(m.ctx().player))
            {
                const std::string notes = endTurn(m);
                m.say("You use it." + notes);
            }
            else
                m.say("There is nothing to use here.");
        }

        // On a train: get off. Otherwise: get on a train standing on your tile.
        static void board(Machine &m)
        {
            using namespace sq;
            World &w = m.ctx().world;
            const EntityId me = m.ctx().player;
            const Entity *keeper = w.find(me);
            if (keeper->carried())
            {
                const Entity *train = w.find(keeper->carrier());
                const std::string name = train ? train->name() : "train";
                if (w.drop(me))
                    m.say(std::format("You get off the {}.", name));
                return;
            }
            for (const Entity &e : w.at(keeper->pos()).entities())
                if (w.has<Train>(e.id()) && w.pickUp(e.id(), me))
                {
                    const std::string notes = endTurn(m);
                    m.say(std::format("You board the {}. It leaves in {} turns.", e.name(), w.get<Train>(e.id())->dwell) + notes);
                    return;
                }
            m.say("There is no train here.");
        }

        // Each critter within one tile of you, with each edible thing you carry.
        static void feed(Machine &m)
        {
            using namespace sq;
            const World &w = m.ctx().world;
            const EntityId me = m.ctx().player;
            const Coord pos = w.find(me)->pos();
            std::vector<Choose::Option> options;
            w.each<critters::Hunger>([&](EntityId critter, const critters::Hunger &) {
                const Entity *c = w.find(critter);
                if (!c || c->pos().z != pos.z || std::abs(c->pos().x - pos.x) > 1 || std::abs(c->pos().y - pos.y) > 1)
                    return;
                for (const Entity &food : w.held(me))
                    if (w.has<critters::Edible>(food.id()))
                        options.push_back({std::format("Feed {} with {}", c->name(), food.name()),
                                           [critter, food = food.id()](World &w) {
                                               const std::string who = w.find(critter) ? w.find(critter)->name() : "it";
                                               const std::string what = w.find(food) ? w.find(food)->name() : "food";
                                               return critters::feed(w, critter, food) ? std::format("The {} eats the {}.", who, what)
                                                                                       : std::string("It will not eat that.");
                                           }});
            });
            offer(m, "Feed whom?", "Nobody close enough to feed has anything to eat from you.", std::move(options));
        }

      public:
        std::string title() const override { return "Caretaker"; }
        bool keys() const override { return true; }
        std::string keyHelp() const override
        {
            return "hjkl walk   < > stairs   u use   b board/leave   g get   d drop   f feed   . wait   W wait 5   i inspect   ? help   q back";
        }

        void show(Machine &m) override
        {
            using namespace sq;
            const World &w = m.ctx().world;
            const Entity *keeper = w.find(m.ctx().player);
            if (!keeper)
            {
                std::println(terminal::out(), "  There is no keeper in this world.");
                return;
            }
            std::println(terminal::out(), "Level z={}\n", keeper->pos().z);
            view::level(w, keeper->pos().z, {.cursor = keeper->pos()});
            std::println(terminal::out(), "");
            w.each<critters::Hunger>([&](EntityId id, const critters::Hunger &) {
                std::println(terminal::out(), "  {}", critters::describe(w, id));
            });
            std::string held;
            for (const Entity &e : w.held(m.ctx().player))
                held += (held.empty() ? "" : ", ") + e.name();
            std::println(terminal::out(), "\n  You are at {} carrying: {}", keeper->pos(), held.empty() ? "nothing" : held);
        }

        bool onKey(Machine &m, int key) override
        {
            if (!m.ctx().world.find(m.ctx().player))
                return false; // no keeper: only q / Escape do anything
            switch (key)
            {
            case 'h': case sq::terminal::Key::Left:  move(m, {-1, 0, 0}, "walk west"); return true;
            case 'l': case sq::terminal::Key::Right: move(m, {1, 0, 0}, "walk east"); return true;
            case 'k': case sq::terminal::Key::Up:    move(m, {0, -1, 0}, "walk north"); return true;
            case 'j': case sq::terminal::Key::Down:  move(m, {0, 1, 0}, "walk south"); return true;
            case '<': move(m, {0, 0, 1}, "climb up"); return true;
            case '>': move(m, {0, 0, -1}, "climb down"); return true;
            case 'u': use(m); return true;
            case 'b': board(m); return true;
            case 'g': get(m); return true;
            case 'd': drop(m); return true;
            case 'f': feed(m); return true;
            case '.': turns(m, 1); return true;
            case 'W': turns(m, 5); return true;
            case 'i': m.push<sq::inspector::Menu>(); return true;
            case '?':
                m.say("Walk with h j k l or the arrow keys. < and > use stairs, u uses a door or portal, b gets on or off a train. g, d and f open a choice when there is more than one.");
                return true;
            default: return false;
            }
        }
    };
}
