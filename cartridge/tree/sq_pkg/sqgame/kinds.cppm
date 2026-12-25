// sqgame.kinds: the engine's record kinds and their
// schemas (docs/specs/data-format.md, section 3).
//
// The list is fixed: data cannot add a kind. Sprint 2
// needs universe, world, terrain, furniture, field,
// trigger and material; Sprint 3 adds body_plan, species,
// item, skill, trait, offer and vehicle; later sprints
// add the rest of design note 1's list.
//
// Inside a structure, a field left out has no value in
// the loaded record: the catalog (sqgame.catalog) reads
// it with the same default the schema states.

export module sqgame.kinds;

import std;
import sq.data;
import sqgame.schema;
import sqgame.lists;
import sqgame.rules;

export namespace sqgame
{

/// Steps in a storey: 12 of 250 mm (map-model.md,
/// section 4).
inline constexpr std::int64_t storey_steps = 12;

/// The shapes a terrain can have (map-model.md,
/// section 5): full, half, ramp or stairs facing a side,
/// a low ceiling, or open.
[[nodiscard]] const std::vector<std::string> &
terrain_shapes();

/// Flags a terrain or furniture can carry. Each is a bit
/// of a map cell's 16 flags (map-model.md, section 5), in
/// this order.
[[nodiscard]] const std::vector<std::string> &
tile_flags();

/// The bit of `flag` in a cell's flags, or 0.
[[nodiscard]] std::uint16_t
tile_flag_bit(std::string_view flag);

/// Every kind's schema, in a fixed order.
[[nodiscard]] const std::vector<KindSchema> &
kind_schemas();

/// The schema of `kind`, or null.
[[nodiscard]] const KindSchema *
kind_schema(std::string_view kind);

} // namespace sqgame

namespace sqgame
{

const std::vector<std::string> &
terrain_shapes()
{
    static const std::vector<std::string> shapes{
        "full",
        "half",
        "ramp_north",
        "ramp_east",
        "ramp_south",
        "ramp_west",
        "stairs_north",
        "stairs_east",
        "stairs_south",
        "stairs_west",
        "low_ceiling",
        "open",
    };
    return shapes;
}

const std::vector<std::string> &
tile_flags()
{
    // Sixteen at most: a cell's flags are 16 bits.
    static const std::vector<std::string> flags{
        "opaque",
        "flammable",
        "climbable",
        "diggable",
        "transparent",
        "liquid",
        "door",
        "window",
        "hull",
        "airtight",
        "noisy",
        "container",
        "open",
        "seen",
    };
    return flags;
}

std::uint16_t
tile_flag_bit(std::string_view flag)
{
    const auto &all = tile_flags();
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        if (all[i] == flag)
        {
            return static_cast<std::uint16_t>(1u << i);
        }
    }
    return 0;
}

namespace
{

using sq::data::JsonValue;

Field
name_field()
{
    return required("name", text(), "shown to players");
}

Field
description_field()
{
    return optional(
        "description",
        text(),
        JsonValue(""),
        "shown to players");
}

Field
materials_field()
{
    return optional(
        "materials",
        list(structure(
            {required(
                 "material",
                 ref("material"),
                 "what it is made of"),
             required(
                 "portion",
                 integer(16, false, "per-mille", 1, 1000),
                 "how much of it, in per-mille")})),
        JsonValue(JsonValue::Array{}),
        "what it is made of (note 11)");
}

Type
amount(std::string unit)
{
    return integer(32, true, std::move(unit));
}

std::vector<std::string>
attr_names()
{
    std::vector<std::string> out;
    for (std::size_t i = 0; i < attr_count; ++i)
    {
        out.emplace_back(attr_name(static_cast<Attr>(i)));
    }
    return out;
}

/// An integer per damage type of one class, each 0 when
/// left out (damage.md, section 3).
Type
per_type(bool physical)
{
    std::vector<Field> f;
    for (std::size_t i = 0; i < damage_type_count; ++i)
    {
        const auto t = static_cast<DamageType>(i);
        if (is_physical(t) == physical)
        {
            f.push_back(optional(
                std::string(name_of(t)),
                integer(8, true, "resistance step", -3, 20),
                JsonValue(std::int64_t{0}),
                "tenfold steps against this type"));
        }
    }
    return structure(std::move(f));
}

Field
dr_field()
{
    return optional(
        "dr",
        per_type(true),
        JsonValue{},
        "damage resistance per physical type");
}

Field
er_field()
{
    return optional(
        "er",
        per_type(false),
        JsonValue{},
        "energy resistance per energy type");
}

/// Damage instances (damage.md, section 2).
Type
damage_list()
{
    return list(structure(
        {required(
             "type",
             choice(choices<DamageType>()),
             "its damage type"),
         required("amount", amount("damage"), "how much"),
         optional(
             "pv",
             integer(8, false, "penetration"),
             JsonValue(std::int64_t{0}),
             "penetration value")}));
}

/// A melee attack: an item's melee role or a species'
/// natural attack (items.md, section 2).
Type
melee_type(bool named)
{
    std::vector<Field> f{
        optional(
            "specialization",
            text(),
            JsonValue("unarmed"),
            "melee's specialization it uses"),
        optional(
            "accuracy",
            integer(8, true, "term"),
            JsonValue(std::int64_t{0}),
            "added to the attack total"),
        optional(
            "ap_cost",
            integer(16, false, "action point", 1),
            JsonValue(std::int64_t{100}),
            "action points per attack"),
        optional(
            "reach",
            integer(8, false, "tile", 1),
            JsonValue(std::int64_t{1}),
            "how far it reaches"),
        required(
            "damage",
            damage_list(),
            "what a hit does")};
    if (named)
    {
        f.insert(
            f.begin(),
            required("name", text(), "shown to players"));
    }
    return structure(std::move(f));
}

std::vector<std::string>
skill_names()
{
    std::vector<std::string> out;
    for (const CoreSkill &c : core_skills())
    {
        out.emplace_back(c.name);
    }
    return out;
}

Field
thickness_field()
{
    return optional(
        "thickness_mm",
        integer(16, false, "millimetre"),
        JsonValue(std::int64_t{0}),
        "sets its SDC from its main material; 0: it can't "
        "be broken (damage.md, section 8)");
}

Field
flags_field()
{
    return optional(
        "flags",
        list(choice(tile_flags())),
        JsonValue(JsonValue::Array{}),
        "set in each cell it fills");
}

/// Which neighbours a wall, a fence or a pipe joins
/// (tileset.md, section 4).
Field
connect_field()
{
    return optional(
        "connect_group",
        text(),
        JsonValue(""),
        "cells of the same group join their neighbours' "
        "sprites (walls, fences); empty: none");
}

/// A glyph's colour when no sprite draws it (tileset.md,
/// section 5).
Field
color_field()
{
    return optional(
        "color",
        text(),
        JsonValue("white"),
        "its glyph's colour in a text view or when its "
        "sprite is missing");
}

std::vector<KindSchema>
make()
{
    std::vector<KindSchema> k;
    k.push_back(
        KindSchema{
            "universe",
            "the universe's own settings",
            {name_field(),
             description_field(),
             optional(
                 "worlds",
                 list(ref("world")),
                 JsonValue(JsonValue::Array{}),
                 "its grids"),
             optional(
                 "coin",
                 text(),
                 JsonValue("coin"),
                 "the name of its smallest coin, the unit "
                 "of money")}});
    k.push_back(
        KindSchema{
            "world",
            "a grid's settings (map-model.md, section 1)",
            {name_field(),
             description_field(),
             required(
                 "grid_kind",
                 choice({"surface", "vessel", "space"}),
                 "surface, vessel or space"),
             optional(
                 "cell_mm",
                 integer(64, true, "millimetre", 1),
                 JsonValue(std::int64_t{1000}),
                 "the side of one cell"),
             optional(
                 "regions_x",
                 integer(16, false, "region"),
                 JsonValue(std::int64_t{0}),
                 "a surface's width in regions"),
             optional(
                 "regions_y",
                 integer(16, false, "region"),
                 JsonValue(std::int64_t{0}),
                 "a surface's height in regions"),
             optional(
                 "cells_x",
                 integer(32, false, "tile"),
                 JsonValue(std::int64_t{0}),
                 "a small grid's width in cells"),
             optional(
                 "cells_y",
                 integer(32, false, "tile"),
                 JsonValue(std::int64_t{0}),
                 "a small grid's height in cells"),
             optional(
                 "z_min",
                 integer(8, true, "level"),
                 JsonValue(std::int64_t{0}),
                 "its lowest level"),
             optional(
                 "z_max",
                 integer(8, true, "level"),
                 JsonValue(std::int64_t{0}),
                 "its highest level"),
             optional(
                 "wraps_x",
                 boolean(),
                 JsonValue(false),
                 "east wraps to west: planet surfaces"),
             required(
                 "default_cell",
                 structure(
                     {required(
                          "terrain",
                          ref("terrain"),
                          "at and above level 0"),
                      optional(
                          "below",
                          ref("terrain"),
                          JsonValue{},
                          "below level 0 (rock)")}),
                 "what a never-built cell holds"),
             optional(
                 "parent",
                 ref("world"),
                 JsonValue{},
                 "the grid it sits in")}});
    k.push_back(
        KindSchema{
            "terrain",
            "what fills a cell (note 3)",
            {name_field(),
             description_field(),
             optional(
                 "symbol",
                 text(),
                 JsonValue("?"),
                 "its glyph in a text view"),
             optional(
                 "move_cost",
                 integer(16, false, "move"),
                 JsonValue(std::int64_t{100}),
                 "moves to cross it; 0: it cannot be "
                 "crossed"),
             optional(
                 "shape",
                 choice(terrain_shapes()),
                 JsonValue("full"),
                 "its shape in the cell"),
             optional(
                 "floor",
                 integer(8, false, "step", 0, storey_steps),
                 JsonValue(std::int64_t{0}),
                 "its floor's height, in 250 mm steps"),
             optional(
                 "top",
                 integer(8, false, "step", 0, storey_steps),
                 JsonValue(std::int64_t{0}),
                 "its top's height, in 250 mm steps"),
             flags_field(),
             materials_field(),
             optional(
                 "broken",
                 ref("terrain"),
                 JsonValue{},
                 "what it becomes when broken"),
             thickness_field(),
             dr_field(),
             er_field(),
             optional(
                 "opens_to",
                 ref("terrain"),
                 JsonValue{},
                 "a door: what it becomes when opened"),
             optional(
                 "closes_to",
                 ref("terrain"),
                 JsonValue{},
                 "an open door: what it becomes when "
                 "closed"),
             connect_field(),
             color_field()}});
    k.push_back(
        KindSchema{
            "furniture",
            "what stands in a cell on its terrain (note 3)",
            {name_field(),
             description_field(),
             optional(
                 "symbol",
                 text(),
                 JsonValue("?"),
                 "its glyph in a text view"),
             optional(
                 "move_cost",
                 integer(16, false, "move"),
                 JsonValue(std::int64_t{0}),
                 "moves added to cross its cell"),
             flags_field(),
             materials_field(),
             optional(
                 "broken",
                 ref("furniture"),
                 JsonValue{},
                 "what it becomes when broken"),
             thickness_field(),
             dr_field(),
             er_field(),
             connect_field(),
             color_field()}});
    k.push_back(
        KindSchema{
            "field",
            "fire, smoke or gas in a cell (note 3)",
            {name_field(),
             description_field(),
             optional(
                 "max_intensity",
                 integer(8, false, "intensity", 1),
                 JsonValue(std::int64_t{3}),
                 "its strongest"),
             optional(
                 "half_life",
                 integer(32, false, "turn"),
                 JsonValue(std::int64_t{0}),
                 "turns to fade by one intensity; 0: "
                 "never")}});
    k.push_back(
        KindSchema{
            "trigger",
            "a trap, a link between maps or an event on a "
            "tile (note 3)",
            {name_field(),
             description_field(),
             required(
                 "causes",
                 list(choice(
                     {"enter",
                      "leave",
                      "use",
                      "touch",
                      "notice",
                      "time"})),
                 "what sets it off"),
             required(
                 "effects",
                 list(structure(
                     {required(
                          "effect",
                          choice(
                              {"move",
                               "message",
                               "damage",
                               "field",
                               "terrain"}),
                          "what it does"),
                      optional(
                          "amount",
                          integer(32, true, "per effect"),
                          JsonValue(std::int64_t{0}),
                          "how much, in the effect's "
                          "unit")})),
                 "what it does"),
             optional(
                 "hidden",
                 boolean(),
                 JsonValue(false),
                 "found only by noticing it"),
             optional(
                 "repeat",
                 boolean(),
                 JsonValue(true),
                 "can go off again")}});
    k.push_back(
        KindSchema{
            "material",
            "what things are made of (note 11)",
            {name_field(),
             description_field(),
             optional(
                 "density",
                 integer(32, false, "gram per litre"),
                 JsonValue(std::int64_t{1000}),
                 "its mass per litre"),
             optional(
                 "flags",
                 list(choice(
                     {"flammable", "conductive", "soft"})),
                 JsonValue(JsonValue::Array{}),
                 "what it is like"),
             dr_field(),
             er_field(),
             optional(
                 "sdc_per_10mm",
                 integer(32, false, "point"),
                 JsonValue(std::int64_t{0}),
                 "SDC for each 10 mm of thickness "
                 "(damage.md, section 3)")}});

    k.push_back(
        KindSchema{
            "body_plan",
            "a body's parts and layers (entity-model.md, "
            "section 4)",
            {name_field(),
             description_field(),
             required(
                 "parts",
                 list(structure(
                     {required(
                          "id",
                          text(),
                          "its id in the plan"),
                      optional(
                          "attached_to",
                          text(),
                          JsonValue(""),
                          "the part it hangs from"),
                      required(
                          "size",
                          integer(
                              16,
                              false,
                              "per-mille",
                              0,
                              1000),
                          "its share of the target area"),
                      optional(
                          "functions",
                          list(choice(
                              choices<BodyFunction>())),
                          JsonValue(JsonValue::Array{}),
                          "what it does"),
                      optional(
                          "layers",
                          list(structure(
                              {required(
                                   "layer",
                                   choice(
                                       choices<Tissue>()),
                                   "skin, flesh, bone or "
                                   "organs"),
                               required(
                                   "material",
                                   ref("material"),
                                   "what it is made of"),
                               required(
                                   "thickness_mm",
                                   integer(
                                       16,
                                       false,
                                       "millimetre"),
                                   "how thick")})),
                          JsonValue(JsonValue::Array{}),
                          "up to four, outermost first"),
                      optional(
                          "vital",
                          boolean(),
                          JsonValue(false),
                          "a vital strike option"),
                      optional(
                          "pair",
                          text(),
                          JsonValue(""),
                          "its pair's id (a left arm's right "
                          "arm), for sided items")})),
                 "its parts; sizes add up to 1000"),
             optional(
                 "primary",
                 text(),
                 JsonValue(""),
                 "the primary hand's part id; empty: the "
                 "right arm, else the first hand")}});
    k.push_back(
        KindSchema{
            "species",
            "a kind of living being (entity-model.md, "
            "section 4; attributes.md)",
            {name_field(),
             description_field(),
             required(
                 "subtype",
                 choice(choices<Subtype>()),
                 "its subtype; the type follows"),
             required(
                 "body_plan",
                 ref("body_plan"),
                 "its body"),
             optional(
                 "size",
                 choice(
                     {"tiny",
                      "small",
                      "medium",
                      "large",
                      "huge",
                      "gargantuan"}),
                 JsonValue("medium"),
                 "its size class"),
             optional(
                 "footprint_side",
                 integer(8, false, "tile", 1, 16),
                 JsonValue(std::int64_t{0}),
                 "a gargantuan species' side; 0: by size"),
             optional(
                 "height",
                 integer(8, false, "level", 1, 8),
                 JsonValue(std::int64_t{1}),
                 "levels it stands on"),
             optional(
                 "hp_base",
                 integer(16, false, "hit point"),
                 JsonValue(std::int64_t{12}),
                 "HP's base"),
             optional(
                 "pdc_base",
                 integer(16, false, "point"),
                 JsonValue(std::int64_t{24}),
                 "PDC's base"),
             optional(
                 "attributes",
                 structure(
                     []
                     {
                         std::vector<Field> f;
                         for (const auto &n : attr_names())
                         {
                             f.push_back(optional(
                                 n,
                                 integer(
                                     8,
                                     false,
                                     "score",
                                     0,
                                     99),
                                 JsonValue(
                                     std::int64_t{10}),
                                 "its usual score"));
                         }
                         return f;
                     }()),
                 JsonValue{},
                 "its usual scores; 10 when left out"),
             optional(
                 "absent",
                 list(choice(attr_names())),
                 JsonValue(JsonValue::Array{}),
                 "attributes it doesn't have at all"),
             optional(
                 "sight",
                 integer(16, false, "tile"),
                 JsonValue(std::int64_t{60}),
                 "sight range in daylight"),
             optional(
                 "hearing",
                 integer(16, false, "step"),
                 JsonValue(std::int64_t{30}),
                 "hearing range"),
             optional(
                 "natural_attacks",
                 list(melee_type(true)),
                 JsonValue(JsonValue::Array{}),
                 "its own attacks: a fist, a bite"),
             dr_field(),
             er_field(),
             optional(
                 "behaviour",
                 choice(choices<Behaviour>()),
                 JsonValue("wander"),
                 "its hard-coded behaviour, as a creature"),
             optional(
                 "behaviour_radius",
                 integer(16, false, "tile"),
                 JsonValue(std::int64_t{8}),
                 "the behaviour's radius or range"),
             optional(
                 "prey",
                 list(choice(choices<Subtype>())),
                 JsonValue(JsonValue::Array{}),
                 "what it hunts, or what it flees"),
             optional(
                 "flee_below",
                 integer(16, false, "per-mille", 0, 1000),
                 JsonValue(std::int64_t{0}),
                 "HP per-mille under which it flees"),
             optional(
                 "stages",
                 list(structure(
                     {required("id", text(), "the stage"),
                      required(
                          "start_days",
                          integer(32, false, "day"),
                          "its first day of age"),
                      optional(
                          "stamina_tolerance",
                          integer(8, true, "depletion"),
                          JsonValue(std::int64_t{0}),
                          "shift"),
                      optional(
                          "focus_tolerance",
                          integer(8, true, "depletion"),
                          JsonValue(std::int64_t{0}),
                          "shift")})),
                 JsonValue(JsonValue::Array{}),
                 "life stages (attributes.md, section "
                 "8)"),
             optional(
                 "ambidextrous",
                 boolean(),
                 JsonValue(false),
                 "both hands work as the primary")}});
    k.push_back(
        KindSchema{
            "item",
            "one record with roles (items.md)",
            {name_field(),
             description_field(),
             materials_field(),
             optional(
                 "mass_g",
                 integer(32, false, "gram"),
                 JsonValue(std::int64_t{0}),
                 "its mass"),
             optional(
                 "volume_ml",
                 integer(32, false, "millilitre"),
                 JsonValue(std::int64_t{0}),
                 "its volume"),
             optional(
                 "length_mm",
                 integer(32, false, "millimetre"),
                 JsonValue(std::int64_t{0}),
                 "its longest side"),
             optional(
                 "thickness_mm",
                 integer(16, false, "millimetre"),
                 JsonValue(std::int64_t{1}),
                 "sets its SDC from its main material"),
             optional(
                 "stack_max",
                 integer(32, false, "item", 1),
                 JsonValue(std::int64_t{1}),
                 "how many make one stack"),
             optional(
                 "flags",
                 list(choice({"sensitive", "rigid", "slippery", "tiny"})),
                 JsonValue(JsonValue::Array{}),
                 "the engine's item flags"),
             optional(
                 "category",
                 text(),
                 JsonValue(""),
                 "what kind of thing, for pocket rules; "
                 "empty: from its roles"),
             optional(
                 "melee",
                 melee_type(false),
                 JsonValue{},
                 "as a melee weapon"),
             optional(
                 "ranged",
                 structure(
                     {optional(
                          "specialization",
                          text(),
                          JsonValue("pistols"),
                          "marksmanship's specialization"),
                      required(
                          "ammo_type",
                          text(),
                          "what it fires"),
                      optional(
                          "accuracy",
                          integer(8, true, "term"),
                          JsonValue(std::int64_t{0}),
                          "added to the attack total"),
                      required(
                          "range_increment",
                          integer(16, false, "tile", 1),
                          "one difficulty step of range"),
                      required(
                          "range_max",
                          integer(16, false, "tile", 1),
                          "how far it reaches"),
                      optional(
                          "recoil",
                          integer(8, false, "term"),
                          JsonValue(std::int64_t{0}),
                          "added per shot"),
                      optional(
                          "aim_max",
                          integer(8, false, "term"),
                          JsonValue(std::int64_t{3}),
                          "the most aim adds"),
                      optional(
                          "ap_cost",
                          integer(
                              16,
                              false,
                              "action point",
                              1),
                          JsonValue(std::int64_t{100}),
                          "per shot"),
                      optional(
                          "burst",
                          integer(8, false, "shot"),
                          JsonValue(std::int64_t{0}),
                          "shots in a burst; 0: none"),
                      optional(
                          "magazine",
                          integer(16, false, "round"),
                          JsonValue(std::int64_t{0}),
                          "rounds its own magazine well "
                          "holds")}),
                 JsonValue{},
                 "as a ranged weapon"),
             optional(
                 "ammo",
                 structure(
                     {required(
                          "ammo_type",
                          text(),
                          "what fires it"),
                      required(
                          "damage",
                          damage_list(),
                          "a hit")}),
                 JsonValue{},
                 "as ammunition"),
             optional(
                 "armour",
                 structure(
                     {optional(
                          "layer",
                          choice(choices<WornLayer>()),
                          JsonValue("normal"),
                          "where it is worn"),
                      required(
                          "covers",
                          list(text()),
                          "body part ids"),
                      optional(
                          "coverage",
                          integer(
                              16,
                              false,
                              "per-mille",
                              0,
                              1000),
                          JsonValue(std::int64_t{1000}),
                          "of each part"),
                      optional(
                          "encumbrance",
                          integer(16, false, "encumbrance"),
                          JsonValue(std::int64_t{0}),
                          "per part"),
                      dr_field(),
                      er_field(),
                      optional(
                          "sdc",
                          integer(32, false, "point"),
                          JsonValue(std::int64_t{0}),
                          "its SDC; 0: from materials"),
                      optional(
                          "sided",
                          boolean(),
                          JsonValue(false),
                          "worn on one of a pair of parts; "
                          "covers names the left"),
                      optional(
                          "don_ap",
                          integer(16, false, "action point"),
                          JsonValue(std::int64_t{0}),
                          "to put it on; 0: from its size"),
                      optional(
                          "doff_ap",
                          integer(16, false, "action point"),
                          JsonValue(std::int64_t{0}),
                          "to take it off; 0: from its size")}),
                 JsonValue{},
                 "as armour"),
             optional(
                 "pockets",
                 list(structure(
                     {optional(
                          "type",
                          choice(choices<PocketType>()),
                          JsonValue("container"),
                          "what kind"),
                      optional(
                          "max_volume_ml",
                          integer(32, false, "millilitre"),
                          JsonValue(std::int64_t{0}),
                          "0: no limit"),
                      optional(
                          "max_weight_g",
                          integer(32, false, "gram"),
                          JsonValue(std::int64_t{0}),
                          "0: no limit"),
                      optional(
                          "max_length_mm",
                          integer(32, false, "millimetre"),
                          JsonValue(std::int64_t{0}),
                          "0: no limit"),
                      optional(
                          "rigid",
                          boolean(),
                          JsonValue(false),
                          "keeps its volume"),
                      optional(
                          "ammo_types",
                          list(text()),
                          JsonValue(JsonValue::Array{}),
                          "for magazines"),
                      optional(
                          "capacity",
                          integer(16, false, "round"),
                          JsonValue(std::int64_t{0}),
                          "rounds, for magazines"),
                      optional(
                          "name",
                          text(),
                          JsonValue(""),
                          "what the player sees"),
                      optional(
                          "watertight",
                          boolean(),
                          JsonValue(false),
                          "holds liquids"),
                      optional(
                          "airtight",
                          boolean(),
                          JsonValue(false),
                          "holds gases"),
                      optional(
                          "item_kinds",
                          list(ref("item")),
                          JsonValue(JsonValue::Array{}),
                          "a holster's limit: only these"),
                      optional(
                          "categories",
                          list(text()),
                          JsonValue(JsonValue::Array{}),
                          "a holster's limit: only these "
                          "categories"),
                      optional(
                          "reach_ap",
                          integer(16, false, "action point"),
                          JsonValue(std::int64_t{0}),
                          "to take an item out; 0: by type"),
                      optional(
                          "volume_encumbrance",
                          integer(16, false, "per-mille"),
                          JsonValue{},
                          "of the contents' volume, as "
                          "encumbrance")})),
                 JsonValue(JsonValue::Array{}),
                 "its pockets"),
             optional(
                 "wield",
                 structure(
                     {optional(
                          "hands",
                          integer(8, false, "hand", 1, 2),
                          JsonValue(std::int64_t{1}),
                          "1 or 2"),
                      optional(
                          "light",
                          boolean(),
                          JsonValue(false),
                          "a light weapon: less off-hand "
                          "penalty"),
                      optional(
                          "off_hand",
                          structure(
                              {optional(
                                   "accuracy",
                                   integer(8, true, "term"),
                                   JsonValue(std::int64_t{0}),
                                   "cuts the off-hand "
                                   "accuracy penalty"),
                               optional(
                                   "ap_pct",
                                   integer(8, true, "percent"),
                                   JsonValue(std::int64_t{0}),
                                   "cuts the off-hand AP "
                                   "penalty")}),
                          JsonValue{},
                          "made for the off hand"),
                      optional(
                          "one_hand",
                          structure(
                              {optional(
                                   "accuracy",
                                   integer(8, false, "term"),
                                   JsonValue(std::int64_t{2}),
                                   "lost in one hand"),
                               optional(
                                   "reach",
                                   integer(8, false, "tile"),
                                   JsonValue(std::int64_t{0}),
                                   "reach lost"),
                               optional(
                                   "range",
                                   integer(16, false, "tile"),
                                   JsonValue(std::int64_t{0}),
                                   "range increment lost"),
                               optional(
                                   "ap",
                                   integer(16, false, "action point"),
                                   JsonValue(std::int64_t{20}),
                                   "added")}),
                          JsonValue{},
                          "a two-handed item in one hand")}),
                 JsonValue{},
                 "held in hands"),
             optional(
                 "vehicle_part",
                 structure(
                     {required(
                          "role",
                          choice(choices<PartRole>()),
                          "what it does in a vehicle"),
                      optional(
                          "sides",
                          list(choice(choices<Side>())),
                          JsonValue(JsonValue::Array{}),
                          "the sides a hull, door or "
                          "window "
                          "closes"),
                      optional(
                          "max_velocity",
                          integer(
                              16,
                              false,
                              "tile per turn"),
                          JsonValue(std::int64_t{0}),
                          "for wheels, tracks, thrusters"),
                      optional(
                          "grip",
                          integer(16, false, "per-mille"),
                          JsonValue(std::int64_t{1000}),
                          "for wheels and tracks"),
                      optional(
                          "power_w",
                          integer(32, false, "watt"),
                          JsonValue(std::int64_t{0}),
                          "for engines"),
                      optional(
                          "seats",
                          integer(8, false, "rider"),
                          JsonValue(std::int64_t{0}),
                          "riders a seat holds"),
                      optional(
                          "belt",
                          boolean(),
                          JsonValue(false),
                          "a seat that holds its riders"),
                      optional(
                          "skill",
                          choice({"driving", "piloting"}),
                          JsonValue("driving"),
                          "the controls' skill"),
                      optional(
                          "specialization",
                          text(),
                          JsonValue("ground"),
                          "the controls' specialization"),
                      optional(
                          "capacity",
                          integer(32, false, "millilitre"),
                          JsonValue(std::int64_t{0}),
                          "for tanks and batteries"),
                      optional(
                          "terrain",
                          ref("terrain"),
                          JsonValue{},
                          "the terrain it makes its cell"),
                      optional(
                          "furniture",
                          ref("furniture"),
                          JsonValue{},
                          "the furniture it puts in its "
                          "cell")}),
                 JsonValue{},
                 "as a vehicle part"),
             dr_field(),
             er_field()}});
    k.push_back(
        KindSchema{
            "skill",
            "a universe's skill, or a core skill's text "
            "(skills.md, section 2)",
            {name_field(),
             description_field(),
             optional(
                 "core",
                 choice(skill_names()),
                 JsonValue{},
                 "the core skill whose text this sets"),
             optional(
                 "visible",
                 boolean(),
                 JsonValue(true),
                 "false hides it"),
             optional(
                 "attribute",
                 choice(attr_names()),
                 JsonValue{},
                 "the attribute a check adds (a universe "
                 "skill's own)"),
             optional(
                 "skill_kind",
                 choice({"technical", "physical"}),
                 JsonValue{},
                 "which pool practice spends"),
             optional(
                 "conceals_failure",
                 boolean(),
                 JsonValue(false),
                 "a failure isn't shown as one")}});
    k.push_back(
        KindSchema{
            "trait",
            "a universe's own trait dimension "
            "(behaviour.md, "
            "section 3)",
            {name_field(), description_field()}});
    k.push_back(
        KindSchema{
            "offer",
            "an act an agent may be offered, and how it "
            "scores (behaviour.md, section 3)",
            {optional(
                 "name",
                 text(),
                 JsonValue(""),
                 "shown in decision traces"),
             description_field(),
             required(
                 "source",
                 choice(choices<OfferSource>()),
                 "where it comes from"),
             required(
                 "act",
                 choice(choices<Verb>()),
                 "the verb it offers"),
             optional(
                 "target",
                 choice(choices<OfferTarget>()),
                 JsonValue("source"),
                 "what the act is aimed at"),
             required(
                 "band",
                 choice(choices<OfferBand>()),
                 "its priority band"),
             optional(
                 "domain",
                 choice(choices<Domain>()),
                 JsonValue("combat"),
                 "the domain it belongs to"),
             optional(
                 "base",
                 integer(32, true, "score"),
                 JsonValue(std::int64_t{0}),
                 "its score before considerations"),
             optional(
                 "considerations",
                 list(structure(
                     {required(
                          "signal",
                          text(),
                          "an engine signal or a trait id"),
                      required(
                          "curve",
                          list(list(
                              integer(32, true, "point"))),
                          "integer points [in, per-mille]"),
                      required(
                          "weight",
                          integer(32, true, "score"),
                          "times the curve, / 1000")})),
                 JsonValue(JsonValue::Array{}),
                 "what moves its score")}});
    k.push_back(
        KindSchema{
            "vehicle",
            "a vehicle's prototype: its cells and their "
            "parts (vehicles.md, section 2)",
            {name_field(),
             description_field(),
             required(
                 "cells",
                 list(structure(
                     {required(
                          "x",
                          integer(16, true, "tile"),
                          "across, east positive"),
                      required(
                          "y",
                          integer(16, true, "tile"),
                          "along, south positive (the "
                          "front is "
                          "north at heading 0)"),
                      optional(
                          "z",
                          integer(8, true, "level"),
                          JsonValue(std::int64_t{0}),
                          "level"),
                      required(
                          "parts",
                          list(ref("item")),
                          "its stack, frame first")})),
                 "its cells"),
             optional(
                 "handling",
                 integer(8, false, "step", 0, 8),
                 JsonValue(std::int64_t{2}),
                 "45-degree steps a turn at rest"),
             optional(
                 "handling_falls",
                 integer(16, false, "tile per turn", 1),
                 JsonValue(std::int64_t{5}),
                 "velocity that costs one step of turning"),
             optional(
                 "snap_turn",
                 boolean(),
                 JsonValue(false),
                 "keeps its handling at every speed"),
             optional(
                 "space",
                 boolean(),
                 JsonValue(false),
                 "flies in space: no drag")}});
    // Sprint 4: where a new game starts, the art and the
    // HUD's bindings.
    const auto xyz = [](std::string about)
    {
        return list(integer(32, true, std::move(about)));
    };
    k.push_back(
        KindSchema{
            "site",
            "a place built from rows of symbols when a "
            "game "
            "starts: rooms, beings and things (ours, "
            "player-app.md, section 2a)",
            {name_field(),
             description_field(),
             required(
                 "world",
                 ref("world"),
                 "the grid it is built on"),
             required(
                 "at",
                 xyz("tile"),
                 "its north-west corner: x, y (level 0 is "
                 "the rows' z 0)"),
             optional(
                 "start",
                 boolean(),
                 JsonValue(false),
                 "a new game of its campaign starts here"),
             required(
                 "palette",
                 list(structure(
                     {required(
                          "symbol",
                          text(),
                          "one character in the rows"),
                      optional(
                          "terrain",
                          ref("terrain"),
                          JsonValue{},
                          "the cell's terrain"),
                      optional(
                          "furniture",
                          ref("furniture"),
                          JsonValue{},
                          "furniture on it"),
                      optional(
                          "light",
                          integer(
                              8,
                              false,
                              "light",
                              0,
                              255),
                          JsonValue(std::int64_t{0}),
                          "its light, 0 to 255")})),
                 "what each symbol builds"),
             required(
                 "levels",
                 list(structure(
                     {required(
                          "z",
                          integer(8, true, "level"),
                          "the level"),
                      required(
                          "rows",
                          list(text()),
                          "rows of symbols, north first; a "
                          "space leaves the cell as it "
                          "is")})),
                 "its levels"),
             optional(
                 "player",
                 structure(
                     {required(
                          "species",
                          ref("species"),
                          "what the player character is"),
                      required(
                          "at",
                          xyz("tile"),
                          "x, y, z from the corner"),
                      optional(
                          "faction",
                          integer(16, false, "faction"),
                          JsonValue(std::int64_t{1}),
                          "its faction"),
                      optional(
                          "items",
                          list(structure(
                              {required(
                                   "item",
                                   ref("item"),
                                   "what"),
                               optional(
                                   "count",
                                   integer(
                                       32,
                                       false,
                                       "count",
                                       1),
                                   JsonValue(
                                       std::int64_t{1}),
                                   "how many"),
                               optional(
                                   "place",
                                   choice(
                                       {"carried",
                                        "worn",
                                        "wielded"}),
                                   JsonValue("carried"),
                                   "how it holds it")})),
                          JsonValue(JsonValue::Array{}),
                          "what it starts with")}),
                 JsonValue{},
                 "the campaign's player character, for a "
                 "starting site"),
             optional(
                 "beings",
                 list(structure(
                     {required(
                          "species",
                          ref("species"),
                          "what"),
                      required(
                          "at",
                          xyz("tile"),
                          "x, y, z from the corner"),
                      optional(
                          "faction",
                          integer(16, false, "faction"),
                          JsonValue(std::int64_t{2}),
                          "its faction: another than the "
                          "player's is hostile"),
                      optional(
                          "agent",
                          boolean(),
                          JsonValue(false),
                          "an agent with a full mind")})),
                 JsonValue(JsonValue::Array{}),
                 "beings placed"),
             optional(
                 "items",
                 list(structure(
                     {required("item", ref("item"), "what"),
                      required(
                          "at",
                          xyz("tile"),
                          "x, y, z from the corner"),
                      optional(
                          "count",
                          integer(32, false, "count", 1),
                          JsonValue(std::int64_t{1}),
                          "how many")})),
                 JsonValue(JsonValue::Array{}),
                 "things on the floor")}});
    k.push_back(
        KindSchema{
            "tileset",
            "a universe's art: its index is "
            "tilesets/<id>/tileset.json in the cartridge "
            "(tileset.md)",
            {name_field(),
             description_field(),
             optional(
                 "cell",
                 integer(16, false, "pixel", 1),
                 JsonValue(std::int64_t{32}),
                 "a cell's side in pixels"),
             optional(
                 "folder",
                 text(),
                 JsonValue(""),
                 "its folder under the tree (empty: "
                 "tilesets/<id>)"),
             optional(
                 "debug_only",
                 boolean(),
                 JsonValue(false),
                 "art a release build must never carry "
                 "(CC BY-SA: tileset.md, section 1)")}});
    const std::vector<Field> directions{
        optional("tap", text(), JsonValue(""), "a tap"),
        optional(
            "n",
            text(),
            JsonValue(""),
            "a swipe north"),
        optional("ne", text(), JsonValue(""), "north-east"),
        optional("e", text(), JsonValue(""), "east"),
        optional("se", text(), JsonValue(""), "south-east"),
        optional("s", text(), JsonValue(""), "south"),
        optional("sw", text(), JsonValue(""), "south-west"),
        optional("w", text(), JsonValue(""), "west"),
        optional(
            "nw",
            text(),
            JsonValue(""),
            "north-west")};
    std::vector<Field> key_fields{required(
        "key",
        choice({"1", "2", "3", "settings", "action"}),
        "which swipe key")};
    key_fields.insert(
        key_fields.end(),
        directions.begin(),
        directions.end());
    k.push_back(
        KindSchema{
            "binding_set",
            "a mode's bindings: the swipe keys' taps and "
            "swipes, and keyboard keys (hud.md, section 6)",
            {name_field(),
             description_field(),
             optional(
                 "order",
                 integer(8, false, "place", 0),
                 JsonValue(std::int64_t{0}),
                 "its place among the modes"),
             required(
                 "keys",
                 list(structure(key_fields)),
                 "each swipe key's actions"),
             optional(
                 "keyboard",
                 list(structure(
                     {required("key", text(), "a key"),
                      required(
                          "action",
                          text(),
                          "what it does")})),
                 JsonValue(JsonValue::Array{}),
                 "keyboard keys")}});
    return k;
}

} // namespace

const std::vector<KindSchema> &
kind_schemas()
{
    static const std::vector<KindSchema> all = make();
    return all;
}

const KindSchema *
kind_schema(std::string_view kind)
{
    for (const KindSchema &s : kind_schemas())
    {
        if (s.kind == kind)
        {
            return &s;
        }
    }
    return nullptr;
}

} // namespace sqgame
