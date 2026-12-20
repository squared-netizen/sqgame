// A small critter-caretaker layer, written ONLY against gridworld's public API.
//
// It shows the three things a game adds without touching gridworld:
//   components   plain structs: Hunger, Edible, Senses, Mind
//   species      data (typed-object pattern): a record per kind of critter, with an optional
//                parent whose values it inherits. A new creature or subtype is a new record.
//   systems      plain functions over world.each<...>(): hunger, perceive, think, and tick()
//                which runs them in order.
export module critters;

import std;
import gridworld;
import terminal;
import view;
import worldFile;

using sq::Coord;
using sq::ConstTileRef;
using sq::Entity;
using sq::EntityId;
using sq::World;

export namespace critters
{
    // ------------------------------------------------------------- components

    struct Hunger
    {
        int level{0};
        int hungryAt{5};
        bool hungry() const { return level >= hungryAt; }
    };

    struct Edible
    {
        int nutrition{6}; // how much hunger eating this removes
    };

    struct Senses
    {
        int radius{3}; // how far it looks
    };

    // What the critter has noticed. A Mind is just state; it grows whatever the AI needs.
    struct Mind
    {
        std::vector<EntityId> food; // food it has seen and not yet lost track of
    };

    // How each component is saved (see worldFile). Call once on your Registry.
    void registerComponents(sq::file::Registry &reg)
    {
        reg.add<Hunger>("Hunger", [](auto &io, auto &h) {
            io.field("level", h.level);
            io.field("hungryAt", h.hungryAt);
        });
        reg.add<Edible>("Edible", [](auto &io, auto &e) { io.field("nutrition", e.nutrition); });
        reg.add<Senses>("Senses", [](auto &io, auto &s) { io.field("radius", s.radius); });
        reg.add<Mind>("Mind", [](auto &io, auto &m) { io.field("food", m.food); });
    }

    // ---------------------------------------------------------------- species

    // Every field is optional: unset means "ask the parent". Species must outlive the critters.
    struct Species
    {
        std::string name;
        const Species *parent{nullptr};
        std::optional<sq::Glyph> glyph{};
        std::optional<sq::terminal::Color> color{};
        std::optional<int> hungryAt{};
        std::optional<int> sight{};
    };

    // The value of a field, walking up the parents until one sets it.
    template <class T> T inherited(const Species &s, std::optional<T> Species::*field, std::type_identity_t<T> fallback)
    {
        for (const Species *p = &s; p; p = p->parent)
            if ((p->*field).has_value())
                return *(p->*field);
        return fallback;
    }

    inline const Species CAT{.name = "cat", .glyph = 'c', .color = sq::terminal::Color::Yellow, .hungryAt = 5, .sight = 7};
    // A kitten is a cat that gets hungry sooner and looks different; it inherits the rest.
    inline const Species KITTEN{.name = "kitten", .parent = &CAT, .glyph = 'k', .hungryAt = 3};

    // Creates a critter of the given species with all its components.
    EntityId spawn(World &world, const Species &s, Coord pos)
    {
        EntityId id = world.spawn(s.name, inherited(s, &Species::glyph, '?'), pos, /*priority=*/5);
        if (!id)
            return id;
        world.add<sq::view::Tint>(id, {inherited(s, &Species::color, sq::terminal::Color::Default)});
        world.add<Hunger>(id, {.hungryAt = inherited(s, &Species::hungryAt, 5)});
        world.add<Senses>(id, {inherited(s, &Species::sight, 3)});
        world.add<Mind>(id);
        return id;
    }

    EntityId spawnFood(World &world, std::string name, sq::Glyph glyph, Coord pos, int nutrition)
    {
        EntityId id = world.spawn(std::move(name), glyph, pos, /*priority=*/1);
        world.add<Edible>(id, {nutrition});
        world.add<sq::view::Tint>(id, {sq::terminal::Color::Cyan});
        return id;
    }

    // ---------------------------------------------------------------- systems

    // Everyone gets a little hungrier.
    void hunger(World &world)
    {
        world.each<Hunger>([](EntityId, Hunger &h) { ++h.level; });
    }

    // Look around; remember any food that is in sight, forget food that is gone.
    void perceive(World &world)
    {
        world.each<Mind, Senses>([&](EntityId id, Mind &mind, Senses &senses) {
            std::erase_if(mind.food, [&](EntityId f) { return !world.has<Edible>(f); });
            world.forEachVisible(id, senses.radius, [&](ConstTileRef tile) {
                for (const Entity &e : tile.with<Edible>())
                    if (std::ranges::find(mind.food, e.id()) == mind.food.end())
                        mind.food.push_back(e.id());
            });
        });
    }

    // A hungry critter walks to the nearest food it remembers (on its own level) and eats it.
    void think(World &world)
    {
        world.each<Mind, Hunger>([&](EntityId id, Mind &mind, Hunger &h) {
            if (!h.hungry())
                return;

            const Coord here = world.find(id)->pos();
            EntityId best;
            int bestDistance = std::numeric_limits<int>::max();
            for (EntityId f : mind.food)
            {
                const Entity *food = world.find(f);
                if (!food || food->carried() || food->pos().z != here.z)
                    continue;
                const int d = std::abs(food->pos().x - here.x) + std::abs(food->pos().y - here.y);
                if (d < bestDistance)
                {
                    bestDistance = d;
                    best = f;
                }
            }
            if (!best)
                return;

            const Coord target = world.find(best)->pos();
            if (target == here)
            {
                if (const Edible *edible = world.get<Edible>(best))
                    h.level = std::max(0, h.level - edible->nutrition);
                world.despawn(best);
                return;
            }

            auto sign = [](int v) { return (v > 0) - (v < 0); };
            const int sx = sign(target.x - here.x);
            const int sy = sign(target.y - here.y);
            if (sx != 0 && world.move(id, {sx, 0, 0}))
                return;
            if (sy != 0)
                world.move(id, {0, sy, 0});
        });
    }

    // The player feeds a critter by hand: the food must be within one tile (same level) of the
    // critter. The food is eaten (despawned). Returns false if it cannot be done.
    bool feed(World &world, EntityId critter, EntityId food)
    {
        const Entity *c = world.find(critter);
        const Entity *f = world.find(food);
        Hunger *h = world.get<Hunger>(critter);
        const Edible *edible = world.get<Edible>(food);
        if (!c || !f || !h || !edible)
            return false;
        const Coord a = c->pos();
        const Coord b = f->pos();
        if (a.z != b.z || std::abs(a.x - b.x) > 1 || std::abs(a.y - b.y) > 1)
            return false;
        h->level = std::max(0, h->level - edible->nutrition);
        world.despawn(food);
        return true;
    }

    // One step of the game: hunger grows, critters look, critters act.
    void tick(World &world)
    {
        hunger(world);
        perceive(world);
        think(world);
    }

    // A line describing one critter, read from its own state.
    std::string describe(const World &world, EntityId id)
    {
        const Entity *e = world.find(id);
        if (!e)
            return "(gone)";
        const Hunger *h = world.get<Hunger>(id);
        const Mind *m = world.get<Mind>(id);
        return std::format("{} at {}: hunger {}/{}{}, remembers {} food", e->name(), e->pos(), h ? h->level : 0,
                           h ? h->hungryAt : 0, h && h->hungry() ? " (hungry)" : "", m ? m->food.size() : 0);
    }
}
