// Records: inheritance, merging across cartridges and
// every problem with its file and line
// (data-format.md, sections 5, 6, 10 and 11).
#include "check.hpp"

import std;
import sq.data;
import sqgame;

namespace
{

using sq::data::JsonValue;
using sqgame::CartridgeRecords;
using sqgame::Content;
using sqgame::Problem;
using sqgame::Source;

CartridgeRecords
cart(
    std::string id,
    std::vector<std::string> needs,
    std::vector<Source> files)
{
    return CartridgeRecords{
        std::move(id),
        std::move(needs),
        std::move(files)};
}

std::expected<Content, std::vector<Problem>>
load(std::vector<CartridgeRecords> carts)
{
    sqgame::Loader loader;
    for (auto &c : carts)
    {
        loader.add(std::move(c));
    }
    return loader.finish();
}

std::string
json(const JsonValue &v)
{
    return sq::data::write_json(v).value_or("?");
}

std::string
json_or(const JsonValue *v)
{
    return v == nullptr ? std::string("absent") : json(*v);
}

/// The materials and a terrain every test universe has,
/// so references resolve.
const char *const base_materials = R"([
  { "kind": "material", "id": "rock", "name": "rock" },
  { "kind": "material", "id": "steel", "name": "steel" }
])";

/// One problem at `line` of `file` whose text has
/// `needle`, or a message saying what there was.
bool
found(
    const std::vector<Problem> &problems,
    std::string_view file,
    std::uint32_t line,
    std::string_view needle)
{
    for (const Problem &p : problems)
    {
        if (p.file == file && p.place.line == line
            && p.text().find(needle) != std::string::npos)
        {
            return true;
        }
    }
    std::println(
        std::cerr,
        "wanted {}:{}: ...{}...; got:",
        file,
        line,
        needle);
    for (const Problem &p : problems)
    {
        std::println(std::cerr, "  {}", p.text());
    }
    return false;
}

std::vector<Problem>
problems_of(std::string_view text)
{
    auto r = load({cart(
        "u",
        {},
        {{"data/material/m.json", base_materials},
         {"data/terrain/t.json", std::string(text)}})});
    if (r.has_value())
    {
        return {};
    }
    return r.error();
}

void
inheritance()
{
    auto r = load({cart(
        "u",
        {},
        {{"data/material/m.json", base_materials},
         {"data/terrain/t.json", R"([
  { "kind": "terrain", "id": "wall.base", "abstract": true,
    "name": "wall", "move_cost": 0, "top": 12,
    "flags": ["opaque", "flammable"] },
  { "kind": "terrain", "id": "wall.a", "copy-from": "wall.base",
    "name": "wall a",
    "materials": [{ "material": "rock", "portion": 1000 }] },
  { "kind": "terrain", "id": "wall.b", "copy-from": "wall.a",
    "relative": { "top": -4, "move_cost": 25 },
    "extend": { "flags": ["hull"],
                "materials": [{ "material": "steel", "portion": 10 }] },
    "delete": { "flags": ["flammable"] } },
  { "kind": "terrain", "id": "wall.c", "copy-from": "wall.b",
    "delete": ["materials", "top"] }
])"}})});
    CHECK(r.has_value());
    if (!r.has_value())
    {
        for (const Problem &p : r.error())
        {
            std::println(std::cerr, "{}", p.text());
        }
        return;
    }
    // The abstract record is a template only.
    CHECK(r->find("terrain", "u:wall.base") == nullptr);
    const auto *a = r->find("terrain", "u:wall.a");
    const auto *b = r->find("terrain", "u:wall.b");
    const auto *c = r->find("terrain", "u:wall.c");
    CHECK(a != nullptr && b != nullptr && c != nullptr);
    CHECK_EQ(a->text("name"), "wall a");
    CHECK_EQ(a->integer("top"), 12);
    CHECK_EQ(
        json(*a->field("flags")),
        R"(["opaque","flammable"])");
    CHECK_EQ(b->text("name"), "wall a");
    CHECK_EQ(b->integer("top"), 8);
    CHECK_EQ(b->integer("move_cost"), 25);
    CHECK_EQ(
        json(*b->field("flags")),
        R"(["opaque","hull"])");
    CHECK_EQ(
        json(*b->field("materials")),
        R"([{"material":"u:rock","portion":1000},)"
        R"({"material":"u:steel","portion":10}])");
    // delete of a field returns it to its default.
    CHECK_EQ(c->integer("top"), 0);
    CHECK_EQ(json(*c->field("materials")), "[]");
    // Defaults fill what nothing wrote.
    CHECK_EQ(a->text("shape"), "full");
    CHECK_EQ(a->text("symbol"), "?");
    // Integer ids in load order, from 1.
    CHECK_EQ(a->number, 1u);
    CHECK_EQ(b->number, 2u);
    CHECK(r->find("terrain", 2u) == b);
    CHECK_EQ(r->number("terrain", "u:wall.c"), 3u);
}

/// A minimal record of every kind; then one copy-from
/// it that changes only the name. The copy has every
/// other field the same, whatever the kind: one rule for
/// every kind (note 1).
void
same_rule_every_kind()
{
    const std::map<std::string, std::string> minimal{
        {"universe", R"("name": "u")"},
        {"world",
         R"("name": "w", "grid_kind": "surface",
            "z_min": -2, "z_max": 3,
            "default_cell": { "terrain": "terrain.minimal" })"},
        {"terrain", R"("name": "t", "top": 5)"},
        {"furniture", R"("name": "f", "move_cost": 3)"},
        {"field", R"("name": "f", "half_life": 9)"},
        {"trigger",
         R"("name": "t", "causes": ["enter"],
            "effects": [{ "effect": "message" }])"},
        {"material", R"("name": "m", "density": 9)"},
        {"body_plan",
         R"("name": "b", "parts": [{"id": "a", "size": 1000}])"},
        {"species",
         R"("name": "s", "subtype": "human",
            "body_plan": "body_plan.minimal")"},
        {"item", R"("name": "i", "mass_g": 7)"},
        {"skill", R"("name": "s", "attribute": "iq")"},
        {"trait", R"("name": "t")"},
        {"offer",
         R"("source": "idle", "act": "wait", "band": "idle")"},
        {"vehicle",
         R"("name": "v",
            "cells": [{"x": 0, "y": 0, "parts": ["item.minimal"]}])"},
        {"site",
         R"("name": "s", "world": "world.minimal", "at": [1, 2],
            "palette": [{"symbol": ".", "terrain": "terrain.minimal"}],
            "levels": [{"z": 0, "rows": ["..."]}])"},
        {"tileset", R"("name": "t", "cell": 16)"},
        {"binding_set",
         R"("name": "b", "keys": [{"key": "1", "tap": "wait"}])"},
    };
    std::string text = "[";
    for (const auto &s : sqgame::kind_schemas())
    {
        CHECK(minimal.contains(s.kind));
        text += std::format(
            R"({{ "kind": "{0}", "id": "{0}.minimal", {1} }},
               {{ "kind": "{0}", "id": "{0}.copy",
                  "copy-from": "{0}.minimal", "name": "copy" }},)",
            s.kind,
            minimal.at(s.kind));
    }
    text.back() = ']';
    auto r
        = load({cart("u", {}, {{"data/all.json", text}})});
    CHECK(r.has_value());
    if (!r.has_value())
    {
        for (const Problem &p : r.error())
        {
            std::println(std::cerr, "{}", p.text());
        }
        return;
    }
    for (const auto &s : sqgame::kind_schemas())
    {
        const auto *m
            = r->find(s.kind, "u:" + s.kind + ".minimal");
        const auto *c
            = r->find(s.kind, "u:" + s.kind + ".copy");
        CHECK(m != nullptr && c != nullptr);
        if (m == nullptr || c == nullptr)
        {
            continue;
        }
        CHECK_EQ(c->text("name"), "copy");
        for (const auto &f : s.fields)
        {
            if (f.name != "name")
            {
                CHECK_EQ(
                    json_or(m->field(f.name)),
                    json_or(c->field(f.name)));
            }
        }
    }
}

/// Load, write every record out as a file, load that:
/// the same records (data-format.md, section 11).
void
round_trip()
{
    std::vector<Source> files{
        {"data/material/m.json", base_materials},
        {"data/terrain/t.json", R"([
  { "kind": "terrain", "id": "a", "name": "a", "top": 3,
    "flags": ["opaque"],
    "materials": [{ "material": "rock", "portion": 500 }] },
  { "kind": "terrain", "id": "b", "copy-from": "a",
    "name": "b", "broken": "a", "relative": { "top": 1 } }
])"},
        {"data/world/w.json",
         R"({ "kind": "world", "id": "w",
  "name": "w", "grid_kind": "vessel", "cells_x": 8,
  "cells_y": 8, "default_cell": { "terrain": "a" } })"}};
    auto first = load({cart("u", {}, files)});
    CHECK(first.has_value());
    if (!first.has_value())
    {
        return;
    }
    JsonValue::Array all;
    for (const auto &s : sqgame::kind_schemas())
    {
        for (const auto &rec : first->records(s.kind))
        {
            JsonValue o = rec.fields;
            o.object_if()->insert_or_assign(
                "kind",
                JsonValue(rec.kind));
            o.object_if()->insert_or_assign(
                "id",
                JsonValue(rec.id));
            all.push_back(std::move(o));
        }
    }
    const std::string written
        = json(JsonValue(std::move(all)));
    auto second = load(
        {cart("u", {}, {{"data/all.json", written}})});
    CHECK(second.has_value());
    if (!second.has_value())
    {
        for (const Problem &p : second.error())
        {
            std::println(std::cerr, "{}", p.text());
        }
        return;
    }
    CHECK_EQ(first->size(), second->size());
    for (const auto &s : sqgame::kind_schemas())
    {
        for (const auto &rec : first->records(s.kind))
        {
            const auto *again
                = second->find(s.kind, rec.full_id);
            CHECK(again != nullptr);
            if (again != nullptr)
            {
                CHECK_EQ(
                    json(rec.fields),
                    json(again->fields));
            }
        }
    }
}

void
problems()
{
    const std::string f = "u/data/terrain/t.json";
    // Each error, at its line.
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a", "name": "a",
    "colour": "red" }
])"),
        f,
        3,
        "colour: unknown field"));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a" }
])"),
        f,
        2,
        "name: missing required field"));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a", "name": "a",
    "move_cost": "fast" }
])"),
        f,
        3,
        "move_cost: wants an integer"));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a", "name": "a",
    "move_cost": 1.5 }
])"),
        f,
        3,
        "a decimal number where an integer is wanted"));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a", "name": "a",
    "top": 13 }
])"),
        f,
        3,
        "13 is out of range (0 to 12 step)"));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain",
    "id": "Bad Id", "name": "a" }
])"),
        f,
        3,
        "id: not a valid id"));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a", "name": "a" },
  { "kind": "terrain", "id": "a", "name": "b" }
])"),
        f,
        3,
        "a second terrain with this id"));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a", "name": "a",
    "broken": "nowhere" }
])"),
        f,
        3,
        "refers to no terrain \"nowhere\""));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a", "name": "a",
    "copy-from": "b" },
  { "kind": "terrain", "id": "b", "name": "b",
    "copy-from": "a" }
])"),
        f,
        5,
        "a copy-from cycle"));
    CHECK(found(
        problems_of(R"([
  { "kind": "terrain", "id": "a", "name": "a",
    "shape": "round" }
])"),
        f,
        3,
        "shape: wants one of: full"));
    CHECK(found(
        problems_of(R"([
  { "kind": "monster", "id": "a" }
])"),
        f,
        2,
        "unknown kind \"monster\""));
    CHECK(found(
        problems_of(
            "[ { \"kind\": \"terrain\",\n  "
            "\"id\": \"a\" ,, } ]"),
        f,
        2,
        "not JSON"));
    // A reference two required cartridges both answer.
    auto ambiguous = load(
        {cart("u", {}, {{"data/m.json", base_materials}}),
         cart("v", {}, {{"data/m.json", base_materials}}),
         cart("w", {"u", "v"}, {{"data/t.json", R"([
  { "kind": "terrain", "id": "a", "name": "a",
    "materials": [{ "material": "rock", "portion": 1 }] }
])"}})});
    CHECK(!ambiguous.has_value());
    if (!ambiguous.has_value())
    {
        CHECK(found(
            ambiguous.error(),
            "w/data/t.json",
            3,
            "is in more than one cartridge"));
    }
    // A disable of something that isn't there.
    auto nothing = load(
        {cart("u", {}, {{"data/m.json", base_materials}}),
         cart("w", {"u"}, {{"data/t.json", R"([
  { "kind": "terrain",
    "id": "u:nothing", "disable": true }
])"}})});
    CHECK(!nothing.has_value());
    if (!nothing.has_value())
    {
        CHECK(found(
            nothing.error(),
            "w/data/t.json",
            3,
            "disables nothing"));
    }
}

/// An add-on's patch, overwrite and disable, and the
/// history naming each cartridge (data-format.md,
/// section 6).
void
merging()
{
    const char *universe = R"([
  { "kind": "terrain", "id": "wall", "name": "wall",
    "top": 12, "flags": ["opaque"] },
  { "kind": "terrain", "id": "door", "name": "door",
    "flags": ["door"] },
  { "kind": "terrain", "id": "pit", "name": "pit" }
])";
    auto r = load(
        {cart("u", {}, {{"data/t.json", universe}}),
         cart("a", {"u"}, {{"data/t.json", R"([
  { "kind": "terrain", "id": "u:wall",
    "name": "old wall", "relative": { "top": -2 },
    "extend": { "flags": ["climbable"] } },
  { "kind": "terrain", "id": "u:door", "overwrite": true,
    "copy-from": "wall", "name": "false door" },
  { "kind": "terrain", "id": "u:pit", "disable": true }
])"}}),
         cart("b", {"a"}, {{"data/t.json", R"([
  { "kind": "terrain", "id": "u:wall",
    "symbol": "W" }
])"}})});
    CHECK(r.has_value());
    if (!r.has_value())
    {
        for (const Problem &p : r.error())
        {
            std::println(std::cerr, "{}", p.text());
        }
        return;
    }
    const auto *wall = r->find("terrain", "u:wall");
    CHECK(wall != nullptr);
    CHECK_EQ(wall->text("name"), "old wall");
    CHECK_EQ(wall->integer("top"), 10);
    CHECK_EQ(wall->text("symbol"), "W");
    CHECK_EQ(
        json(*wall->field("flags")),
        R"(["opaque","climbable"])");
    CHECK_EQ(wall->history.size(), 3u);
    if (wall->history.size() == 3)
    {
        CHECK_EQ(wall->history[0].cartridge, "u");
        CHECK(
            wall->history[0].what
            == sqgame::ChangeKind::defined);
        CHECK_EQ(wall->history[1].cartridge, "a");
        CHECK(
            wall->history[1].what
            == sqgame::ChangeKind::patched);
        CHECK_EQ(wall->history[2].cartridge, "b");
    }
    const auto *door = r->find("terrain", "u:door");
    CHECK(door != nullptr);
    CHECK_EQ(door->text("name"), "false door");
    // Overwritten whole: the copy-from's fields, its
    // own flags gone.
    CHECK_EQ(
        json(*door->field("flags")),
        R"(["opaque","climbable"])");
    CHECK(
        door->history.back().what
        == sqgame::ChangeKind::overwritten);
    CHECK(r->find("terrain", "u:pit") == nullptr);
    CHECK_EQ(r->records("terrain").size(), 2u);

    // A reference to a disabled record is an error.
    auto bad = load(
        {cart("u", {}, {{"data/t.json", universe}}),
         cart("a", {"u"}, {{"data/t.json", R"([
  { "kind": "terrain", "id": "u:pit", "disable": true },
  { "kind": "terrain", "id": "hole", "name": "hole",
    "broken": "pit" }
])"}})});
    CHECK(!bad.has_value());
    if (!bad.has_value())
    {
        CHECK(found(
            bad.error(),
            "a/data/t.json",
            3,
            "which is disabled"));
    }
}

void
exported_schemas()
{
    for (const auto &s : sqgame::kind_schemas())
    {
        const JsonValue j = sqgame::json_schema(s);
        const auto text = sq::data::write_json(j);
        CHECK(text.has_value());
        const auto *props = j.find("properties");
        CHECK(props != nullptr);
        for (const auto &f : s.fields)
        {
            CHECK(props->find(f.name) != nullptr);
        }
        CHECK(props->find("copy-from") != nullptr);
    }
    const auto *terrain = sqgame::kind_schema("terrain");
    const JsonValue j = sqgame::json_schema(*terrain);
    const JsonValue *top
        = j.find("properties")->find("top");
    CHECK_EQ(json(*top->find("maximum")), "12");
    CHECK_EQ(json(*top->find("x-unit")), "\"step\"");
}

} // namespace

int
main()
{
    inheritance();
    same_rule_every_kind();
    round_trip();
    problems();
    merging();
    exported_schemas();
    return checks_done("records_test");
}
