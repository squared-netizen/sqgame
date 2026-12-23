// sqgame.schema: what a kind's records hold
// (docs/specs/data-format.md, sections 3, 7 and 10).
//
// Each kind's schema is engine code: its fields' names,
// types, widths, units, defaults and which are required.
// Data cannot add a kind or a field. The schemas check
// every value as it is written and export themselves as
// JSON Schema (draft 2020-12) for the editor's forms.

export module sqgame.schema;

import std;
import sq.data;

export namespace sqgame
{

using sq::data::JsonValue;

/// What a value is.
enum class Shape : std::uint8_t
{
    integer,
    boolean,
    string,
    /// a string: the id of a record of `kind`
    id,
    /// a string from a fixed list
    choice,
    /// an array of `item`
    list,
    /// an object of fixed `fields`
    structure,
};

struct Field;

/// A value's type. Every number is an integer of a
/// width, sign and unit (data-format.md, section 7).
struct Type
{
    Shape shape = Shape::string;
    std::uint8_t bits = 32;
    bool is_signed = true;
    std::int64_t min = 0;
    std::int64_t max = 0;
    std::string unit;
    std::string kind;
    std::vector<std::string> choices;
    std::vector<Type> item;
    std::vector<Field> fields;
};

/// One field of a kind, or of a structure.
struct Field
{
    std::string name;
    Type type;
    bool required = false;
    /// Its value when a record leaves it out (null: none).
    JsonValue fallback;
    std::string about;
};

/// A kind's schema.
struct KindSchema
{
    std::string kind;
    std::string about;
    std::vector<Field> fields;

    [[nodiscard]] const Field *
    field(std::string_view name) const noexcept;
};

/// An integer of `bits` (8, 16, 32 or 64), in `unit`,
/// limited to [lo, hi] when they are narrower than the
/// width.
[[nodiscard]] Type
integer(
    std::uint8_t bits,
    bool is_signed,
    std::string unit,
    std::optional<std::int64_t> lo = std::nullopt,
    std::optional<std::int64_t> hi = std::nullopt);

[[nodiscard]] Type
boolean();

[[nodiscard]] Type
text();

/// The id of a record of `kind`.
[[nodiscard]] Type
ref(std::string kind);

[[nodiscard]] Type
choice(std::vector<std::string> choices);

[[nodiscard]] Type
list(Type item);

[[nodiscard]] Type
structure(std::vector<Field> fields);

/// A field that a record must write.
[[nodiscard]] Field
required(std::string name, Type type, std::string about);

/// A field with a value when it is left out.
[[nodiscard]] Field
optional(
    std::string name,
    Type type,
    JsonValue fallback,
    std::string about);

/// What a check found wrong: where (a JSON pointer below
/// the checked value) and why.
struct Fault
{
    std::string pointer;
    std::string message;
};

/// A reference a check found: where, and to what kind.
struct Reference
{
    std::string pointer;
    std::string kind;
};

/// What checking a value found.
struct Check
{
    std::vector<Fault> faults;
    std::vector<Reference> references;
};

/// Check `value` against `type`; `pointer` is its place.
void
check(
    const Type &type,
    const JsonValue &value,
    const std::string &pointer,
    Check &out);

/// The value at `pointer` below `root`, or null.
[[nodiscard]] JsonValue *
at_pointer(JsonValue &root, std::string_view pointer);

/// JSON Schema (draft 2020-12) of a type.
[[nodiscard]] JsonValue
json_schema(const Type &type);

/// JSON Schema of a kind's records, as a file holds
/// them: the fields, and the inheritance and merging
/// fields every kind takes.
[[nodiscard]] JsonValue
json_schema(const KindSchema &schema);

} // namespace sqgame

namespace sqgame
{

const Field *
KindSchema::field(std::string_view name) const noexcept
{
    for (const Field &f : fields)
    {
        if (f.name == name)
        {
            return &f;
        }
    }
    return nullptr;
}

Type
integer(
    std::uint8_t bits,
    bool is_signed,
    std::string unit,
    std::optional<std::int64_t> lo,
    std::optional<std::int64_t> hi)
{
    Type t;
    t.shape = Shape::integer;
    t.bits = bits;
    t.is_signed = is_signed;
    t.unit = std::move(unit);
    if (is_signed)
    {
        t.min
            = bits >= 64
                  ? std::numeric_limits<std::int64_t>::min()
                  : -(std::int64_t{1} << (bits - 1));
        t.max
            = bits >= 64
                  ? std::numeric_limits<std::int64_t>::max()
                  : (std::int64_t{1} << (bits - 1)) - 1;
    }
    else
    {
        t.min = 0;
        t.max
            = bits >= 63
                  ? std::numeric_limits<std::int64_t>::max()
                  : (std::int64_t{1} << bits) - 1;
    }
    if (lo)
    {
        t.min = std::max(t.min, *lo);
    }
    if (hi)
    {
        t.max = std::min(t.max, *hi);
    }
    return t;
}

Type
boolean()
{
    Type t;
    t.shape = Shape::boolean;
    return t;
}

Type
text()
{
    Type t;
    t.shape = Shape::string;
    return t;
}

Type
ref(std::string kind)
{
    Type t;
    t.shape = Shape::id;
    t.kind = std::move(kind);
    return t;
}

Type
choice(std::vector<std::string> choices)
{
    Type t;
    t.shape = Shape::choice;
    t.choices = std::move(choices);
    return t;
}

Type
list(Type item)
{
    Type t;
    t.shape = Shape::list;
    t.item.push_back(std::move(item));
    return t;
}

Type
structure(std::vector<Field> fields)
{
    Type t;
    t.shape = Shape::structure;
    t.fields = std::move(fields);
    return t;
}

Field
required(std::string name, Type type, std::string about)
{
    return Field{
        std::move(name),
        std::move(type),
        true,
        JsonValue{},
        std::move(about)};
}

Field
optional(
    std::string name,
    Type type,
    JsonValue fallback,
    std::string about)
{
    return Field{
        std::move(name),
        std::move(type),
        false,
        std::move(fallback),
        std::move(about)};
}

namespace
{

std::string
step(const std::string &pointer, std::string_view key)
{
    std::string out = pointer + "/";
    for (const char c : key)
    {
        if (c == '~')
        {
            out += "~0";
        }
        else if (c == '/')
        {
            out += "~1";
        }
        else
        {
            out += c;
        }
    }
    return out;
}

std::string_view
shape_name(Shape s)
{
    switch (s)
    {
        case Shape::integer:
            return "an integer";
        case Shape::boolean:
            return "true or false";
        case Shape::string:
            return "a string";
        case Shape::id:
            return "an id";
        case Shape::choice:
            return "one of a list";
        case Shape::list:
            return "an array";
        case Shape::structure:
            return "an object";
    }
    return "a value";
}

} // namespace

void
check(
    const Type &type,
    const JsonValue &value,
    const std::string &pointer,
    Check &out)
{
    auto fault = [&](std::string message)
    {
        out.faults.push_back(
            Fault{pointer, std::move(message)});
    };
    switch (type.shape)
    {
        case Shape::integer:
        {
            if (value.real_if() != nullptr)
            {
                fault(
                    "a decimal number where an integer is "
                    "wanted (every number is an integer, "
                    "in "
                    + type.unit + ")");
                return;
            }
            std::optional<std::int64_t> n;
            if (const auto *s = value.signed_integer_if())
            {
                n = *s;
            }
            else if (
                const auto *u = value.unsigned_integer_if())
            {
                if (*u
                    <= static_cast<std::uint64_t>(type.max))
                {
                    n = static_cast<std::int64_t>(*u);
                }
                else
                {
                    fault(
                        std::format(
                            "{} is out of range ({} to {} "
                            "{})",
                            *u,
                            type.min,
                            type.max,
                            type.unit));
                    return;
                }
            }
            if (!n)
            {
                fault("wants an integer");
                return;
            }
            if (*n < type.min || *n > type.max)
            {
                fault(
                    std::format(
                        "{} is out of range ({} to {} {})",
                        *n,
                        type.min,
                        type.max,
                        type.unit));
            }
            return;
        }
        case Shape::boolean:
            if (value.boolean_if() == nullptr)
            {
                fault("wants true or false");
            }
            return;
        case Shape::string:
            if (value.string_if() == nullptr)
            {
                fault("wants a string");
            }
            return;
        case Shape::id:
            if (value.string_if() == nullptr)
            {
                fault("wants the id of a " + type.kind);
                return;
            }
            out.references.push_back(
                Reference{pointer, type.kind});
            return;
        case Shape::choice:
        {
            const std::string *s = value.string_if();
            if (s == nullptr
                || std::ranges::find(type.choices, *s)
                       == type.choices.end())
            {
                std::string all;
                for (const std::string &c : type.choices)
                {
                    all += all.empty() ? "" : ", ";
                    all += c;
                }
                fault("wants one of: " + all);
            }
            return;
        }
        case Shape::list:
        {
            const auto *a = value.array_if();
            if (a == nullptr)
            {
                fault("wants an array");
                return;
            }
            for (std::size_t i = 0; i < a->size(); ++i)
            {
                check(
                    type.item.front(),
                    (*a)[i],
                    pointer + "/" + std::to_string(i),
                    out);
            }
            return;
        }
        case Shape::structure:
        {
            const auto *o = value.object_if();
            if (o == nullptr)
            {
                fault("wants an object");
                return;
            }
            for (const auto &[key, v] : *o)
            {
                if (key == "//")
                {
                    continue;
                }
                const Field *f = nullptr;
                for (const Field &g : type.fields)
                {
                    if (g.name == key)
                    {
                        f = &g;
                    }
                }
                if (f == nullptr)
                {
                    out.faults.push_back(
                        Fault{
                            step(pointer, key),
                            "unknown field \"" + key
                                + "\""});
                    continue;
                }
                check(f->type, v, step(pointer, key), out);
            }
            for (const Field &g : type.fields)
            {
                if (g.required && !o->contains(g.name))
                {
                    fault(
                        "missing required field \"" + g.name
                        + "\"");
                }
            }
            return;
        }
    }
    fault(
        std::string("wants ")
        + std::string(shape_name(type.shape)));
}

JsonValue *
at_pointer(JsonValue &root, std::string_view pointer)
{
    JsonValue *v = &root;
    while (!pointer.empty())
    {
        pointer.remove_prefix(1);
        const std::size_t slash = pointer.find('/');
        std::string token(pointer.substr(0, slash));
        pointer = slash == std::string_view::npos
                      ? std::string_view{}
                      : pointer.substr(slash);
        std::string key;
        for (std::size_t i = 0; i < token.size(); ++i)
        {
            if (token[i] == '~' && i + 1 < token.size())
            {
                key += token[i + 1] == '1' ? '/' : '~';
                ++i;
            }
            else
            {
                key += token[i];
            }
        }
        if (v->object_if() != nullptr)
        {
            v = v->find(key);
        }
        else if (auto *a = v->array_if())
        {
            std::size_t i = 0;
            const auto r = std::from_chars(
                key.data(),
                key.data() + key.size(),
                i);
            if (r.ec != std::errc{} || i >= a->size())
            {
                return nullptr;
            }
            v = &(*a)[i];
        }
        else
        {
            return nullptr;
        }
        if (v == nullptr)
        {
            return nullptr;
        }
    }
    return v;
}

namespace
{

JsonValue
object(
    std::initializer_list<
        std::pair<const std::string, JsonValue>> members)
{
    return JsonValue(JsonValue::Object(members));
}

const char *const full_id_pattern
    = "^([a-z0-9][a-z0-9._-]{0,63}:)?[a-z0-9][a-z0-9._-]{0,"
      "63}$";

} // namespace

JsonValue
json_schema(const Type &type)
{
    switch (type.shape)
    {
        case Shape::integer:
            return object(
                {{"type", JsonValue("integer")},
                 {"minimum", JsonValue(type.min)},
                 {"maximum", JsonValue(type.max)},
                 {"x-unit", JsonValue(type.unit)}});
        case Shape::boolean:
            return object({{"type", JsonValue("boolean")}});
        case Shape::string:
            return object({{"type", JsonValue("string")}});
        case Shape::id:
            return object(
                {{"type", JsonValue("string")},
                 {"pattern", JsonValue(full_id_pattern)},
                 {"x-kind", JsonValue(type.kind)}});
        case Shape::choice:
        {
            JsonValue::Array e;
            for (const std::string &c : type.choices)
            {
                e.emplace_back(c);
            }
            return object(
                {{"enum", JsonValue(std::move(e))}});
        }
        case Shape::list:
            return object(
                {{"type", JsonValue("array")},
                 {"items",
                  json_schema(type.item.front())}});
        case Shape::structure:
        {
            JsonValue::Object props;
            JsonValue::Array need;
            props.emplace(
                "//",
                JsonValue(JsonValue::Object{}));
            for (const Field &f : type.fields)
            {
                JsonValue s = json_schema(f.type);
                if (auto *o = s.object_if(); o != nullptr)
                {
                    if (!f.about.empty())
                    {
                        o->insert_or_assign(
                            "description",
                            JsonValue(f.about));
                    }
                    if (!f.fallback.is_null())
                    {
                        o->insert_or_assign(
                            "default",
                            f.fallback);
                    }
                }
                props.emplace(f.name, std::move(s));
                if (f.required)
                {
                    need.emplace_back(f.name);
                }
            }
            return object(
                {{"type", JsonValue("object")},
                 {"properties",
                  JsonValue(std::move(props))},
                 {"required", JsonValue(std::move(need))},
                 {"additionalProperties",
                  JsonValue(false)}});
        }
    }
    return JsonValue{};
}

JsonValue
json_schema(const KindSchema &schema)
{
    Type whole = structure(schema.fields);
    JsonValue s = json_schema(whole);
    auto *o = s.object_if();
    auto *props = s.find("properties")->object_if();
    props->insert_or_assign(
        "kind",
        object({{"const", JsonValue(schema.kind)}}));
    props->insert_or_assign(
        "id",
        object(
            {{"type", JsonValue("string")},
             {"pattern", JsonValue(full_id_pattern)}}));
    props->insert_or_assign(
        "copy-from",
        object(
            {{"type", JsonValue("string")},
             {"pattern", JsonValue(full_id_pattern)}}));
    props->insert_or_assign(
        "abstract",
        object({{"type", JsonValue("boolean")}}));
    props->insert_or_assign(
        "overwrite",
        object({{"type", JsonValue("boolean")}}));
    props->insert_or_assign(
        "disable",
        object({{"type", JsonValue("boolean")}}));
    for (const char *op : {"extend", "relative"})
    {
        props->insert_or_assign(
            op,
            object({{"type", JsonValue("object")}}));
    }
    props->insert_or_assign(
        "delete",
        object(
            {{"type",
              JsonValue(
                  JsonValue::Array{
                      JsonValue("object"),
                      JsonValue("array")})}}));
    // A record may leave required fields to copy-from,
    // so only kind and id are required in a file.
    o->insert_or_assign(
        "required",
        JsonValue(
            JsonValue::Array{
                JsonValue("kind"),
                JsonValue("id")}));
    o->insert_or_assign(
        "$schema",
        JsonValue(
            "https://json-schema.org/draft/2020-12/"
            "schema"));
    o->insert_or_assign("title", JsonValue(schema.kind));
    if (!schema.about.empty())
    {
        o->insert_or_assign(
            "description",
            JsonValue(schema.about));
    }
    return s;
}

} // namespace sqgame
