// sqgame.kinds: the engine's record kinds and their
// schemas (docs/specs/data-format.md, section 3).
//
// The list is fixed: data cannot add a kind. Sprint 2
// needs universe, world, terrain, furniture, field,
// trigger and material; later sprints add the rest of
// design note 1's list.

export module sqgame.kinds;

import std;
import sq.data;
import sqgame.schema;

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

Field
flags_field()
{
    return optional(
        "flags",
        list(choice(tile_flags())),
        JsonValue(JsonValue::Array{}),
        "set in each cell it fills");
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
                 "what it becomes when broken")}});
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
                 "what it becomes when broken")}});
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
                 "what it is like")}});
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
