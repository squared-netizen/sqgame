// Sprint 3's record kinds and the typed catalog: the
// test universe's bodies, species, items, offers and
// vehicles load, and what a schema can't see is refused.
#include "check.hpp"

import std;
import sq.drive;
import sqgame;

#include "fixtures.hpp"
// After fixtures.hpp, which it uses.
#include "colony.hpp"

namespace
{

using namespace sqgame;
using namespace fixtures;

std::uint32_t
num(const Catalog &c,
    std::string_view kind,
    std::string_view id)
{
    return c.number(
        kind,
        std::string("universe.colony:") + std::string(id));
}

void
loads(const Catalog &c)
{
    const Species &human
        = c.species(num(c, "species", "human"));
    CHECK(human.subtype == Subtype::human);
    CHECK(human.type == CreatureType::humanoid);
    CHECK_EQ(human.bases.hp, 12);
    CHECK_EQ(human.attributes[Attr::strength], 10);
    // A fist (4), then a plain untrained kick (6: Jesse,
    // 2026-12-24, "6 instead of 8").
    CHECK_EQ(human.natural_attacks.size(), std::size_t{2});
    CHECK_EQ(human.natural_attacks[0].damage[0].amount, 4);
    CHECK_EQ(human.natural_attacks[1].damage[0].amount, 6);
    const BodyPlan &plan = c.plan(human.plan);
    CHECK_EQ(plan.parts.size(), std::size_t{6});
    CHECK_EQ(plan.part("torso"), 0);
    CHECK_EQ(plan.parts[1].parent, 0);
    CHECK(plan.parts[2].does(BodyFunction::manipulate));
    CHECK(plan.parts[0].has(Tissue::organs));
    CHECK(!plan.parts[2].has(Tissue::organs));

    const Species &hound
        = c.species(num(c, "species", "hound"));
    CHECK(hound.behaviour == Behaviour::hunt);
    CHECK_EQ(hound.flee_below, 250);
    CHECK(hound.size == SizeClass::small);
    CHECK(
        (hound.prey
         & (1u << static_cast<unsigned>(Subtype::human)))
        != 0);
    const Species &grazer
        = c.species(num(c, "species", "grazer"));
    CHECK_EQ(grazer.side, 2);
    const Species &drone
        = c.species(num(c, "species", "drone.maintenance"));
    CHECK(!drone.attributes.has(Attr::beauty));
    CHECK_EQ(drone.natural[DamageType::bash], 1);

    // Items resolve to materials whose portions add to
    // 1000 (the catalog refuses any other), and take
    // their resistance and SDC from the main one.
    const ItemType &knife
        = c.item(num(c, "item", "knife.combat"));
    CHECK(knife.melee.has_value());
    CHECK_EQ(knife.melee->specialization, 2);
    CHECK_EQ(
        c.material(knife.main_material).id,
        "universe.colony:steel");
    const ItemType &vest
        = c.item(num(c, "item", "vest.kevlar"));
    CHECK(vest.armour.has_value());
    CHECK_EQ(vest.armour->resist[DamageType::ballistic], 1);
    CHECK_EQ(vest.armour->sdc, 30);
    const ItemType &pistol
        = c.item(num(c, "item", "pistol.9mm"));
    CHECK_EQ(pistol.ranged->range_increment, 10);
    const ItemType &lens
        = c.item(num(c, "item", "glass.sensor"));
    CHECK(lens.sensitive);
    const ItemType &hull
        = c.item(num(c, "item", "part.hull"));
    CHECK(hull.part->role == PartRole::hull);
    CHECK(hull.part->terrain != 0);

    // A brick wall takes brick's DR; the thick one has
    // three times the SDC.
    const auto thin
        = c.terrain(num(c, "terrain", "wall.brick"));
    const auto thick
        = c.terrain(num(c, "terrain", "wall.brick.thick"));
    CHECK_EQ(thin.resist[DamageType::bash], 1);
    CHECK_EQ(thick.resist[DamageType::bash], 1);
    CHECK_EQ(thin.sdc, 150);
    CHECK_EQ(thick.sdc, 450);
    CHECK(thin.broken != 0);

    // Skills: every core skill, a core skill's new name,
    // and the universe's own from 1000.
    CHECK(c.skill(skill::observation) != nullptr);
    CHECK(c.skill(skill::conditioning)->visible == false);
    const SkillId xeno
        = c.skill_id("universe.colony:xenobiology");
    CHECK(xeno > skill::first_universe);
    CHECK(c.skill(xeno)->kind == SkillKind::technical);

    // Traits: the engine's five and the universe's zeal.
    CHECK_EQ(c.traits().size(), std::size_t{6});

    // Offers and their curves.
    bool found = false;
    for (const OfferInfo &o : c.offers())
    {
        if (o.id == "universe.colony:attack_hostile")
        {
            found = true;
            CHECK(o.band == OfferBand::emergency);
            CHECK(o.act == Verb::attack);
            CHECK(o.considerations[0].signal.is_trait);
            CHECK_EQ(o.considerations[0].signal.trait, 3);
            CHECK(!o.considerations[1].signal.is_trait);
        }
    }
    CHECK(found);
    const std::vector<std::pair<std::int32_t, std::int32_t>>
        curve{{-6, 0}, {0, 500}, {6, 1000}};
    CHECK_EQ(curve_at(curve, -10), 0);
    CHECK_EQ(curve_at(curve, 0), 500);
    CHECK_EQ(curve_at(curve, 3), 750);
    CHECK_EQ(curve_at(curve, -1), 416);
    CHECK_EQ(curve_at(curve, 99), 1000);

    const VehicleType &rover
        = c.vehicle(num(c, "vehicle", "rover"));
    CHECK_EQ(rover.cells.size(), std::size_t{6});
    CHECK_EQ(rover.cells[0].parts.size(), std::size_t{5});
    const VehicleType &cutter
        = c.vehicle(num(c, "vehicle", "cutter"));
    CHECK(cutter.snap_turn);
    CHECK(cutter.space);
}

/// Load the universe plus one more cartridge of records;
/// the catalog's problems, or none.
std::vector<std::string>
problems_with(std::string_view file, std::string_view text)
{
    Colony &c = colony("catalog_test");
    const auto path = pack_files(
        "addon.bad",
        {{"SQ-INF/manifest.json",
          manifest(
              "addon",
              "addon.bad",
              "1.0.0",
              R"({"id": "universe.colony", "version": ">=1.0.0"})")},
         {std::string("tree/data/") + std::string(file),
          std::string(text)}});
    auto addon = Cartridge::open(path).value();
    std::vector<const Cartridge *> set{
        &*c.universe,
        &addon};
    auto loaded = sqgame::load(set);
    if (!loaded.has_value())
    {
        std::vector<std::string> out;
        for (const auto &p : loaded.error())
        {
            out.push_back(p.text());
        }
        return out;
    }
    auto cat = Catalog::of(*loaded);
    return cat.has_value() ? std::vector<std::string>{}
                           : cat.error();
}

bool
mentions(
    const std::vector<std::string> &all,
    std::string_view what)
{
    return std::ranges::any_of(
        all,
        [&](const std::string &s)
        { return s.find(what) != std::string::npos; });
}

void
refuses()
{
    CHECK(problems_with("ok.json", "[]").empty());
    // Sizes must add to 1000.
    CHECK(mentions(
        problems_with(
            "p.json",
            R"([{"kind": "body_plan", "id": "blob", "name": "blob",
                "parts": [{"id": "a", "size": 600}]}])"),
        "add up to 600"));
    // A parent must come first.
    CHECK(mentions(
        problems_with(
            "p.json",
            R"([{"kind": "body_plan", "id": "blob", "name": "blob",
                "parts": [{"id": "a", "size": 500, "attached_to": "b"},
                          {"id": "b", "size": 500}]}])"),
        "hangs from b"));
    // Portions must add to 1000.
    CHECK(mentions(
        problems_with(
            "i.json",
            R"([{"kind": "item", "id": "half", "name": "half",
                "materials": [{"material": "steel", "portion": 500}]}])"),
        "portions add up to 500"));
    // A core skill's kind can't change.
    CHECK(mentions(
        problems_with(
            "s.json",
            R"([{"kind": "skill", "id": "m", "name": "m",
                "core": "melee", "skill_kind": "technical"}])"),
        "not its attribute or kind"));
    // An unknown signal.
    CHECK(mentions(
        problems_with(
            "o.json",
            R"([{"kind": "offer", "id": "o", "source": "idle",
                "act": "wait", "band": "idle",
                "considerations": [{"signal": "mood",
                  "curve": [[0, 0]], "weight": 1}]}])"),
        "no signal or trait \"mood\""));
    // An unknown verb fails with the file and line.
    const auto bad_verb = problems_with(
        "o.json",
        R"([{"kind": "offer", "id": "o", "source": "idle",
            "act": "dance", "band": "idle"}])");
    CHECK(mentions(bad_verb, "wants one of"));
    CHECK(mentions(bad_verb, "o.json:"));
    if (!mentions(bad_verb, "o.json:"))
    {
        for (const auto &p : bad_verb)
        {
            std::println(std::cerr, "{}", p);
        }
    }
    // A vehicle cell must start with a frame.
    CHECK(mentions(
        problems_with(
            "v.json",
            R"([{"kind": "vehicle", "id": "v", "name": "v",
                "cells": [{"x": 0, "y": 0, "parts": ["part.floor"]}]}])"),
        "does not start with a frame"));
    // A universe adds a trait and a consideration reads
    // it with no engine change.
    CHECK(
        problems_with(
            "t.json",
            R"([{"kind": "trait", "id": "grit", "name": "grit"},
                  {"kind": "offer", "id": "o", "source": "idle",
                   "act": "wait", "band": "idle",
                   "considerations": [{"signal": "grit",
                     "curve": [[0, 0], [100, 1000]], "weight": 5}]}])")
            .empty());
}

} // namespace

int
main()
{
    Colony &c = colony("catalog_test");
    loads(*c.catalog);
    refuses();
    return checks_done("catalog_test");
}
