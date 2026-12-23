// sqgame.records: loading records from cartridges, one
// rule for every kind (docs/specs/data-format.md).
//
// Cartridges are added in load order (cartridges.md,
// section 4). Each cartridge's files load in path order.
// A record with a bare id is defined in its cartridge's
// namespace; one with another cartridge's full id
// patches, overwrites or disables that record. Inheritance
// is copy-from, then set, relative, extend and delete, in
// that order. Every problem names its file, line and
// column, and a cartridge set with problems is refused.

export module sqgame.records;

import std;
import sq.data;
import sqgame.ids;
import sqgame.kinds;
import sqgame.places;
import sqgame.schema;

export namespace sqgame
{

using sq::data::JsonValue;

/// One problem a load found.
struct Problem
{
    /// <cartridge id>/<path in its tree>
    std::string file;
    Place place;
    std::string kind;
    std::string id;
    std::string field;
    std::string message;

    /// file:line:column: kind id: field: message
    [[nodiscard]] std::string
    text() const;
};

/// What a cartridge did to a record.
enum class ChangeKind : std::uint8_t
{
    defined,
    patched,
    overwritten,
    disabled,
};

/// One line of a record's history, for the editor's
/// override report.
struct Change
{
    std::string cartridge;
    ChangeKind what = ChangeKind::defined;
    std::string file;
    Place place;
};

/// A loaded record: inherited, merged and checked.
struct Record
{
    std::string kind;
    /// The cartridge whose namespace it is in.
    std::string cartridge;
    std::string id;
    std::string full_id;
    /// Its integer id within its kind, from 1, in load
    /// order. Never written to a save.
    std::uint32_t number = 0;
    /// Its fields, every one set (defaults filled).
    JsonValue fields;
    std::vector<Change> history;

    [[nodiscard]] const JsonValue *
    field(std::string_view name) const noexcept;

    /// An integer field (0 when absent).
    [[nodiscard]] std::int64_t
    integer(std::string_view name) const noexcept;

    /// A string or id field (empty when absent).
    [[nodiscard]] std::string_view
    text(std::string_view name) const noexcept;

    /// A boolean field (false when absent).
    [[nodiscard]] bool
    flag(std::string_view name) const noexcept;
};

/// Every record of a load, by kind.
class Content
{
public:
    /// The record of `kind` with full id `id`, or null.
    [[nodiscard]] const Record *
    find(std::string_view kind, std::string_view id) const;

    /// The record of `kind` with integer id `number`, or
    /// null (0 is none).
    [[nodiscard]] const Record *
    find(std::string_view kind, std::uint32_t number) const;

    /// The integer id of a record, or 0.
    [[nodiscard]] std::uint32_t
    number(std::string_view kind, std::string_view id)
        const;

    /// The records of `kind`, in integer id order (the
    /// first is number 1).
    [[nodiscard]] std::span<const Record>
    records(std::string_view kind) const;

    /// How many records in all.
    [[nodiscard]] std::size_t
    size() const noexcept;

private:
    friend class Loader;

    struct Table
    {
        std::vector<Record> records;
        std::unordered_map<std::string, std::uint32_t>
            by_id;
    };

    std::map<std::string, Table, std::less<>> tables_;
};

/// One file of a cartridge's records.
struct Source
{
    /// Its path in the cartridge's tree:
    /// data/terrain/a.json
    std::string path;
    std::string text;
};

/// A cartridge's records, as the loader takes them.
struct CartridgeRecords
{
    std::string id;
    /// The cartridges it requires, by id (directly).
    std::vector<std::string> needs;
    std::vector<Source> files;
};

/// Loads cartridges' records, in load order.
class Loader
{
public:
    Loader();
    ~Loader();
    Loader(const Loader &) = delete;
    Loader &
    operator=(const Loader &) = delete;

    /// The next cartridge in load order.
    void
    add(CartridgeRecords cartridge);

    /// Every record, or every problem found.
    [[nodiscard]] std::
        expected<Content, std::vector<Problem>>
        finish();

private:
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace sqgame

namespace sqgame
{

std::string
Problem::text() const
{
    std::string out;
    if (!file.empty())
    {
        out = std::format(
            "{}:{}:{}: ",
            file,
            place.line,
            place.column);
    }
    if (!kind.empty() || !id.empty())
    {
        out += kind;
        if (!id.empty())
        {
            out += (kind.empty() ? "" : " ") + id;
        }
        out += ": ";
    }
    if (!field.empty())
    {
        out += field + ": ";
    }
    out += message;
    return out;
}

const JsonValue *
Record::field(std::string_view name) const noexcept
{
    return fields.find(name);
}

std::int64_t
Record::integer(std::string_view name) const noexcept
{
    const JsonValue *v = field(name);
    if (v == nullptr)
    {
        return 0;
    }
    if (const auto *s = v->signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = v->unsigned_integer_if())
    {
        return static_cast<std::int64_t>(*u);
    }
    return 0;
}

std::string_view
Record::text(std::string_view name) const noexcept
{
    const JsonValue *v = field(name);
    if (v == nullptr || v->string_if() == nullptr)
    {
        return {};
    }
    return *v->string_if();
}

bool
Record::flag(std::string_view name) const noexcept
{
    const JsonValue *v = field(name);
    return v != nullptr && v->boolean_if() != nullptr
           && *v->boolean_if();
}

const Record *
Content::find(std::string_view kind, std::string_view id)
    const
{
    const auto t = tables_.find(kind);
    if (t == tables_.end())
    {
        return nullptr;
    }
    const auto r = t->second.by_id.find(std::string(id));
    if (r == t->second.by_id.end())
    {
        return nullptr;
    }
    return &t->second.records[r->second - 1];
}

const Record *
Content::find(std::string_view kind, std::uint32_t number)
    const
{
    const auto t = tables_.find(kind);
    if (t == tables_.end() || number == 0
        || number > t->second.records.size())
    {
        return nullptr;
    }
    return &t->second.records[number - 1];
}

std::uint32_t
Content::number(std::string_view kind, std::string_view id)
    const
{
    const Record *r = find(kind, id);
    return r == nullptr ? 0 : r->number;
}

std::span<const Record>
Content::records(std::string_view kind) const
{
    const auto t = tables_.find(kind);
    if (t == tables_.end())
    {
        return {};
    }
    return t->second.records;
}

std::size_t
Content::size() const noexcept
{
    std::size_t n = 0;
    for (const auto &[kind, table] : tables_)
    {
        n += table.records.size();
    }
    return n;
}

namespace
{

/// The fields a file may write besides a kind's own.
bool
is_meta(std::string_view key)
{
    static constexpr std::array<std::string_view, 10> meta{
        "kind",
        "id",
        "copy-from",
        "abstract",
        "extend",
        "delete",
        "relative",
        "overwrite",
        "disable",
        "//",
    };
    return std::ranges::find(meta, key) != meta.end();
}

std::string
step(std::string_view key)
{
    return pointer_step(key);
}

/// Two values the same, as JSON.
bool
same(const JsonValue &a, const JsonValue &b)
{
    const auto x = sq::data::write_json(a);
    const auto y = sq::data::write_json(b);
    return x.has_value() && y.has_value() && *x == *y;
}

} // namespace

namespace detail
{

/// One record object as a file wrote it.
struct Raw
{
    std::string kind;
    std::string id;        // as written: bare or full
    std::string cartridge; // the one loading it
    std::string file;      // <cartridge>/<path>
    std::shared_ptr<const Places> places;
    std::string pointer; // the object's, in its file
    JsonValue object;

    [[nodiscard]] Place
    at(std::string_view below = {}) const
    {
        return places->at(pointer + std::string(below));
    }
};

/// A record as the loader holds it, live or not.
struct Entry
{
    Record record;
    bool live = true;
    bool is_abstract = false;
    /// A problem was found in it already, so nothing it
    /// lacks is said again.
    bool faulted = false;
    /// Where the record was last defined (for problems
    /// found at the end, such as a missing field).
    std::string file;
    Place place;
    /// The order it was first defined in, for numbering.
    std::size_t order = 0;
};

} // namespace detail

using detail::Entry;
using detail::Raw;

struct Loader::State
{
    /// By kind, then full id.
    std::map<
        std::string,
        std::unordered_map<std::string, Entry>,
        std::less<>>
        entries;
    std::vector<Problem> problems;
    /// Cartridges added, in load order, with what each
    /// requires (the whole closure, in load order).
    std::vector<std::string> order;
    std::
        unordered_map<std::string, std::vector<std::string>>
            closure;
    std::size_t next_order = 0;

    // Per cartridge being added:
    std::string current;
    std::unordered_map<std::string, Raw>
        definitions; // kind\nid
    std::unordered_map<std::string, int> resolving;

    void
    problem(
        const Raw &raw,
        std::string_view below,
        std::string field,
        std::string message)
    {
        problems.push_back(
            Problem{
                raw.file,
                raw.at(below),
                raw.kind,
                raw.id,
                std::move(field),
                std::move(message)});
    }

    Entry *
    entry(std::string_view kind, const std::string &full)
    {
        const auto k = entries.find(kind);
        if (k == entries.end())
        {
            return nullptr;
        }
        const auto e = k->second.find(full);
        return e == k->second.end() ? nullptr : &e->second;
    }

    static std::string
    key(std::string_view kind, std::string_view id)
    {
        std::string k(kind);
        k += '\n';
        k += id;
        return k;
    }

    void
    read(
        const CartridgeRecords &c,
        std::vector<Raw> &changes)
    {
        std::vector<const Source *> files;
        for (const Source &s : c.files)
        {
            files.push_back(&s);
        }
        std::ranges::sort(
            files,
            [](const Source *a, const Source *b)
            { return a->path < b->path; });
        for (const Source *s : files)
        {
            read_file(c.id, *s, changes);
        }
    }

    void
    read_file(
        const std::string &cartridge,
        const Source &s,
        std::vector<Raw> &changes)
    {
        const std::string file = cartridge + "/" + s.path;
        auto parsed = sq::data::parse_json(s.text);
        if (!parsed.has_value())
        {
            const auto where = sq::data::json_place(
                s.text,
                parsed.error().at);
            problems.push_back(
                Problem{
                    file,
                    Place{
                        static_cast<std::uint32_t>(
                            where.line),
                        static_cast<std::uint32_t>(
                            where.column)},
                    "",
                    "",
                    "",
                    "not JSON: "
                        + std::string(
                            parsed.error().what())});
            return;
        }
        auto places = std::make_shared<const Places>(
            Places::of(s.text));
        JsonValue root = std::move(*parsed);
        std::vector<std::pair<std::string, JsonValue *>>
            items;
        if (auto *a = root.array_if())
        {
            for (std::size_t i = 0; i < a->size(); ++i)
            {
                items.emplace_back(
                    "/" + std::to_string(i),
                    &(*a)[i]);
            }
        }
        else
        {
            items.emplace_back("", &root);
        }
        for (auto &[pointer, item] : items)
        {
            Raw raw{
                "",
                "",
                cartridge,
                file,
                places,
                pointer,
                std::move(*item)};
            read_item(std::move(raw), changes);
        }
    }

    void
    read_item(Raw raw, std::vector<Raw> &changes)
    {
        const auto *o = raw.object.object_if();
        if (o == nullptr)
        {
            problem(
                raw,
                "",
                "",
                "a record is a JSON object");
            return;
        }
        const JsonValue *kind = raw.object.find("kind");
        const JsonValue *id = raw.object.find("id");
        if (kind == nullptr || kind->string_if() == nullptr)
        {
            problem(
                raw,
                "",
                "kind",
                "missing or not a string");
            return;
        }
        raw.kind = *kind->string_if();
        if (id == nullptr || id->string_if() == nullptr)
        {
            problem(
                raw,
                "",
                "id",
                "missing or not a string");
            return;
        }
        raw.id = *id->string_if();
        if (kind_schema(raw.kind) == nullptr)
        {
            problem(
                raw,
                "/kind",
                "kind",
                "unknown kind \"" + raw.kind + "\"");
            return;
        }
        auto full = split_full_id(raw.id);
        if (full && full->cartridge == raw.cartridge)
        {
            raw.id = std::string(full->id);
            full.reset();
        }
        if (full)
        {
            if (!valid_id(full->cartridge)
                || !valid_id(full->id))
            {
                problem(raw, "/id", "id", "not a valid id");
                return;
            }
            changes.push_back(std::move(raw));
            return;
        }
        if (!valid_id(raw.id))
        {
            problem(
                raw,
                "/id",
                "id",
                "not a valid id: 1 to 64 of a-z, 0-9, '.', "
                "'-' and '_', starting with a letter or a "
                "digit");
            return;
        }
        for (const char *f : {"overwrite", "disable"})
        {
            if (raw.object.find(f) != nullptr)
            {
                problem(
                    raw,
                    step(f),
                    f,
                    "needs another cartridge's record, by "
                    "its full id (cartridge:id)");
                return;
            }
        }
        const std::string k = key(raw.kind, raw.id);
        if (definitions.contains(k))
        {
            problem(
                raw,
                "/id",
                "id",
                "a second " + raw.kind + " with this id in "
                    + raw.cartridge);
            return;
        }
        if (entry(raw.kind, full_id(raw.cartridge, raw.id))
            != nullptr)
        {
            problem(
                raw,
                "/id",
                "id",
                "already defined by an earlier load of "
                    + raw.cartridge);
            return;
        }
        definitions.emplace(k, std::move(raw));
    }

    /// The full id `written` names, as a reference from the
    /// cartridge being added: its own definitions first,
    /// then each cartridge it requires. Empty if none, with
    /// a problem said.
    std::string
    resolve(
        const Raw &raw,
        std::string_view below,
        std::string_view field,
        std::string_view kind,
        std::string_view written)
    {
        if (auto full = split_full_id(written))
        {
            const std::string f(written);
            if (full->cartridge == current
                && definitions.contains(
                    key(kind, full->id)))
            {
                return f;
            }
            if (entry(kind, f) != nullptr)
            {
                return f;
            }
            problem(
                raw,
                below,
                std::string(field),
                std::format(
                    "refers to no {} \"{}\"",
                    kind,
                    written));
            return {};
        }
        if (definitions.contains(key(kind, written)))
        {
            return full_id(current, written);
        }
        std::vector<std::string> found;
        for (const std::string &c : closure[current])
        {
            const std::string f = full_id(c, written);
            if (entry(kind, f) != nullptr)
            {
                found.push_back(f);
            }
        }
        if (found.size() == 1)
        {
            return found.front();
        }
        if (found.empty())
        {
            problem(
                raw,
                below,
                std::string(field),
                std::format(
                    "refers to no {} \"{}\"",
                    kind,
                    written));
        }
        else
        {
            problem(
                raw,
                below,
                std::string(field),
                std::format(
                    "\"{}\" is in more than one "
                    "cartridge ({} and {}): write "
                    "its full id",
                    written,
                    found[0],
                    found[1]));
        }
        return {};
    }

    /// Check `value` as `type` and turn each id in it into
    /// a full id. False when it has faults.
    bool
    checked(
        const Raw &raw,
        const Type &type,
        JsonValue &value,
        const std::string &below,
        const std::string &field)
    {
        Check c;
        check(type, value, "", c);
        for (const Fault &f : c.faults)
        {
            problem(
                raw,
                below + f.pointer,
                field,
                f.message);
        }
        if (!c.faults.empty())
        {
            return false;
        }
        bool ok = true;
        for (const Reference &r : c.references)
        {
            JsonValue *v = at_pointer(value, r.pointer);
            const std::string written = *v->string_if();
            const std::string full = resolve(
                raw,
                below + r.pointer,
                field,
                r.kind,
                written);
            if (full.empty())
            {
                ok = false;
            }
            else
            {
                *v = JsonValue(full);
            }
        }
        return ok;
    }

    /// Apply `raw`'s fields and operations to `fields`.
    void
    apply(
        const Raw &raw,
        const KindSchema &schema,
        JsonValue::Object &fields)
    {
        const auto &o = *raw.object.object_if();
        for (const auto &[name, value] : o)
        {
            if (is_meta(name))
            {
                continue;
            }
            const Field *f = schema.field(name);
            if (f == nullptr)
            {
                problem(
                    raw,
                    step(name),
                    name,
                    "unknown field for a " + schema.kind);
                continue;
            }
            JsonValue v = value;
            if (checked(raw, f->type, v, step(name), name))
            {
                fields.insert_or_assign(name, std::move(v));
            }
        }
        if (const JsonValue *rel
            = raw.object.find("relative"))
        {
            relative(raw, schema, *rel, fields);
        }
        if (const JsonValue *ext
            = raw.object.find("extend"))
        {
            extend(raw, schema, *ext, fields);
        }
        if (const JsonValue *del
            = raw.object.find("delete"))
        {
            remove(raw, schema, *del, fields);
        }
    }

    void
    relative(
        const Raw &raw,
        const KindSchema &schema,
        const JsonValue &rel,
        JsonValue::Object &fields)
    {
        const auto *o = rel.object_if();
        if (o == nullptr)
        {
            problem(
                raw,
                "/relative",
                "relative",
                "an object of integer fields");
            return;
        }
        for (const auto &[name, value] : *o)
        {
            const std::string below
                = "/relative" + step(name);
            const Field *f = schema.field(name);
            if (f == nullptr
                || f->type.shape != Shape::integer)
            {
                problem(
                    raw,
                    below,
                    name,
                    "relative adds only to an integer "
                    "field");
                continue;
            }
            std::optional<std::int64_t> add;
            if (const auto *a = value.signed_integer_if())
            {
                add = *a;
            }
            else if (
                const auto *u = value.unsigned_integer_if();
                u != nullptr
                && *u <= static_cast<std::uint64_t>(
                       std::numeric_limits<
                           std::int64_t>::max()))
            {
                add = static_cast<std::int64_t>(*u);
            }
            if (!add)
            {
                problem(
                    raw,
                    below,
                    name,
                    value.real_if() != nullptr
                        ? "a decimal number where an "
                          "integer "
                          "is wanted"
                        : "wants an integer");
                continue;
            }
            std::int64_t base = 0;
            const JsonValue *now = nullptr;
            if (auto it = fields.find(name);
                it != fields.end())
            {
                now = &it->second;
            }
            else if (!f->fallback.is_null())
            {
                now = &f->fallback;
            }
            if (now != nullptr)
            {
                if (const auto *s
                    = now->signed_integer_if())
                {
                    base = *s;
                }
                else if (
                    const auto *u
                    = now->unsigned_integer_if())
                {
                    base = static_cast<std::int64_t>(*u);
                }
            }
            JsonValue sum(base + *add);
            if (checked(raw, f->type, sum, below, name))
            {
                fields.insert_or_assign(
                    name,
                    std::move(sum));
            }
        }
    }

    void
    extend(
        const Raw &raw,
        const KindSchema &schema,
        const JsonValue &ext,
        JsonValue::Object &fields)
    {
        const auto *o = ext.object_if();
        if (o == nullptr)
        {
            problem(
                raw,
                "/extend",
                "extend",
                "an object of list or object fields");
            return;
        }
        for (const auto &[name, value] : *o)
        {
            const std::string below
                = "/extend" + step(name);
            const Field *f = schema.field(name);
            if (f == nullptr
                || (f->type.shape != Shape::list
                    && f->type.shape != Shape::structure))
            {
                problem(
                    raw,
                    below,
                    name,
                    "extend adds only to a list or object "
                    "field");
                continue;
            }
            JsonValue now_value = JsonValue(
                f->type.shape == Shape::list
                    ? JsonValue(JsonValue::Array{})
                    : JsonValue(JsonValue::Object{}));
            if (auto it = fields.find(name);
                it != fields.end())
            {
                now_value = it->second;
            }
            else if (!f->fallback.is_null())
            {
                now_value = f->fallback;
            }
            if (f->type.shape == Shape::list)
            {
                JsonValue add = value;
                if (add.array_if() == nullptr)
                {
                    problem(
                        raw,
                        below,
                        name,
                        "wants an array");
                    continue;
                }
                if (!checked(
                        raw,
                        f->type,
                        add,
                        below,
                        name))
                {
                    continue;
                }
                for (JsonValue &v : *add.array_if())
                {
                    now_value.array_if()->push_back(
                        std::move(v));
                }
            }
            else
            {
                const auto *members = value.object_if();
                if (members == nullptr)
                {
                    problem(
                        raw,
                        below,
                        name,
                        "wants an object");
                    continue;
                }
                JsonValue merged = now_value;
                for (const auto &[k, v] : *members)
                {
                    merged.object_if()->insert_or_assign(
                        k,
                        v);
                }
                if (!checked(
                        raw,
                        f->type,
                        merged,
                        below,
                        name))
                {
                    continue;
                }
                now_value = std::move(merged);
            }
            fields.insert_or_assign(
                name,
                std::move(now_value));
        }
    }

    void
    remove(
        const Raw &raw,
        const KindSchema &schema,
        const JsonValue &del,
        JsonValue::Object &fields)
    {
        if (const auto *names = del.array_if())
        {
            for (std::size_t i = 0; i < names->size(); ++i)
            {
                const std::string below
                    = "/delete/" + std::to_string(i);
                const std::string *n
                    = (*names)[i].string_if();
                if (n == nullptr
                    || schema.field(*n) == nullptr)
                {
                    problem(
                        raw,
                        below,
                        "delete",
                        "names no field of a "
                            + schema.kind);
                    continue;
                }
                fields.erase(*n);
            }
            return;
        }
        const auto *o = del.object_if();
        if (o == nullptr)
        {
            problem(
                raw,
                "/delete",
                "delete",
                "a list of fields, or an object of lists");
            return;
        }
        for (const auto &[name, value] : *o)
        {
            const std::string below
                = "/delete" + step(name);
            const Field *f = schema.field(name);
            if (f == nullptr || f->type.shape != Shape::list
                || value.array_if() == nullptr)
            {
                problem(
                    raw,
                    below,
                    name,
                    "delete removes values only from a "
                    "list "
                    "field");
                continue;
            }
            JsonValue gone = value;
            if (!checked(raw, f->type, gone, below, name))
            {
                continue;
            }
            auto it = fields.find(name);
            if (it == fields.end())
            {
                continue;
            }
            auto &list = *it->second.array_if();
            std::erase_if(
                list,
                [&](const JsonValue &v)
                {
                    for (const JsonValue &g :
                         *gone.array_if())
                    {
                        if (same(v, g))
                        {
                            return true;
                        }
                    }
                    return false;
                });
        }
    }

    /// The fields a copy-from in `raw` starts from, or
    /// nothing when it names nothing usable.
    std::optional<JsonValue::Object>
    base_of(const Raw &raw)
    {
        const JsonValue *from
            = raw.object.find("copy-from");
        if (from == nullptr)
        {
            return JsonValue::Object{};
        }
        if (from->string_if() == nullptr)
        {
            problem(
                raw,
                "/copy-from",
                "copy-from",
                "wants the id of a " + raw.kind);
            return std::nullopt;
        }
        const std::string full = resolve(
            raw,
            "/copy-from",
            "copy-from",
            raw.kind,
            *from->string_if());
        if (full.empty())
        {
            return std::nullopt;
        }
        const auto parts = split_full_id(full);
        if (parts->cartridge == current)
        {
            const std::string k = key(raw.kind, parts->id);
            if (resolving[k] == 1)
            {
                problem(
                    raw,
                    "/copy-from",
                    "copy-from",
                    "a copy-from cycle through \"" + full
                        + "\"");
                return std::nullopt;
            }
            if (!define(k))
            {
                return std::nullopt;
            }
        }
        const Entry *e = entry(raw.kind, full);
        if (e == nullptr)
        {
            return std::nullopt;
        }
        if (!e->live)
        {
            problem(
                raw,
                "/copy-from",
                "copy-from",
                "\"" + full + "\" is disabled");
            return std::nullopt;
        }
        return *e->record.fields.object_if();
    }

    /// Resolve the definition `k` of the cartridge being
    /// added. False if it failed.
    bool
    define(const std::string &k)
    {
        auto state = resolving.find(k);
        if (state != resolving.end() && state->second == 2)
        {
            return true;
        }
        if (state != resolving.end() && state->second == 3)
        {
            return false;
        }
        resolving[k] = 1;
        const Raw &raw = definitions.at(k);
        const KindSchema &schema = *kind_schema(raw.kind);
        const std::size_t before = problems.size();
        auto base = base_of(raw);
        if (!base)
        {
            resolving[k] = 3;
            return false;
        }
        apply(raw, schema, *base);
        Entry e;
        e.record.kind = raw.kind;
        e.record.cartridge = current;
        e.record.id = raw.id;
        e.record.full_id = full_id(current, raw.id);
        e.record.fields = JsonValue(std::move(*base));
        e.record.history.push_back(
            Change{
                current,
                ChangeKind::defined,
                raw.file,
                raw.at()});
        e.file = raw.file;
        e.place = raw.at();
        e.order = next_order++;
        if (const JsonValue *a
            = raw.object.find("abstract"))
        {
            if (a->boolean_if() == nullptr)
            {
                problem(
                    raw,
                    "/abstract",
                    "abstract",
                    "wants true or false");
            }
            else
            {
                e.is_abstract = *a->boolean_if();
            }
        }
        e.faulted = problems.size() != before;
        const std::string full = e.record.full_id;
        entries[raw.kind].insert_or_assign(
            full,
            std::move(e));
        resolving[k] = problems.size() == before ? 2 : 3;
        return resolving[k] == 2;
    }

    void
    change(const Raw &raw)
    {
        const KindSchema &schema = *kind_schema(raw.kind);
        Entry *e = entry(raw.kind, raw.id);
        const bool overwrite
            = raw.object.find("overwrite") != nullptr;
        const bool disable
            = raw.object.find("disable") != nullptr;
        for (const char *f : {"overwrite", "disable"})
        {
            const JsonValue *v = raw.object.find(f);
            if (v != nullptr
                && (v->boolean_if() == nullptr
                    || !*v->boolean_if()))
            {
                problem(
                    raw,
                    step(f),
                    f,
                    "only true is meaningful");
                return;
            }
        }
        if (e == nullptr)
        {
            problem(
                raw,
                "/id",
                "id",
                disable
                    ? "disables nothing: no such record"
                    : "changes nothing: no such record");
            return;
        }
        if (disable)
        {
            e->live = false;
            e->record.history.push_back(
                Change{
                    current,
                    ChangeKind::disabled,
                    raw.file,
                    raw.at()});
            return;
        }
        if (!e->live)
        {
            problem(raw, "/id", "id", "is disabled");
            return;
        }
        if (overwrite)
        {
            auto base = base_of(raw);
            if (!base)
            {
                return;
            }
            apply(raw, schema, *base);
            e->record.fields = JsonValue(std::move(*base));
            e->record.history.push_back(
                Change{
                    current,
                    ChangeKind::overwritten,
                    raw.file,
                    raw.at()});
            e->file = raw.file;
            e->place = raw.at();
            return;
        }
        if (raw.object.find("copy-from") != nullptr)
        {
            problem(
                raw,
                "/copy-from",
                "copy-from",
                "a patch changes fields; to start over "
                "from "
                "another record, overwrite");
            return;
        }
        JsonValue::Object fields
            = *e->record.fields.object_if();
        apply(raw, schema, fields);
        e->record.fields = JsonValue(std::move(fields));
        e->record.history.push_back(
            Change{
                current,
                ChangeKind::patched,
                raw.file,
                raw.at()});
    }
};

Loader::Loader()
    : state_(std::make_unique<State>())
{
}

Loader::~Loader() = default;

void
Loader::add(CartridgeRecords cartridge)
{
    State &s = *state_;
    s.current = cartridge.id;
    s.definitions.clear();
    s.resolving.clear();
    // What it requires, with what those require, in load
    // order.
    std::vector<std::string> all;
    std::vector<std::string> todo = cartridge.needs;
    while (!todo.empty())
    {
        const std::string c = todo.back();
        todo.pop_back();
        if (std::ranges::find(all, c) != all.end())
        {
            continue;
        }
        all.push_back(c);
        for (const std::string &d : s.closure[c])
        {
            todo.push_back(d);
        }
    }
    std::vector<std::string> ordered;
    for (const std::string &c : s.order)
    {
        if (std::ranges::find(all, c) != all.end())
        {
            ordered.push_back(c);
        }
    }
    s.closure[cartridge.id] = ordered;
    s.order.push_back(cartridge.id);

    std::vector<Raw> changes;
    s.read(cartridge, changes);
    for (const Raw &raw : changes)
    {
        s.change(raw);
    }
    std::vector<std::string> keys;
    for (const auto &[k, raw] : s.definitions)
    {
        keys.push_back(k);
    }
    // Resolve in file order, so problems come in order.
    std::ranges::sort(
        keys,
        [&](const std::string &a, const std::string &b)
        {
            const Raw &x = s.definitions.at(a);
            const Raw &y = s.definitions.at(b);
            return std::tie(x.file, x.pointer)
                   < std::tie(y.file, y.pointer);
        });
    for (const std::string &k : keys)
    {
        (void)s.define(k);
    }
}

std::expected<Content, std::vector<Problem>>
Loader::finish()
{
    State &s = *state_;
    Content content;
    for (auto &[kind, table] : s.entries)
    {
        const KindSchema &schema = *kind_schema(kind);
        std::vector<Entry *> live;
        for (auto &[full, e] : table)
        {
            if (e.live && !e.is_abstract)
            {
                live.push_back(&e);
            }
        }
        std::ranges::sort(
            live,
            [](const Entry *a, const Entry *b)
            { return a->order < b->order; });
        const std::size_t limit
            = (kind == "terrain" || kind == "furniture")
                  ? 65535
                  : std::numeric_limits<
                        std::uint32_t>::max();
        if (live.size() > limit)
        {
            s.problems.push_back(
                Problem{
                    live[limit]->file,
                    live[limit]->place,
                    kind,
                    live[limit]->record.full_id,
                    "",
                    std::format(
                        "more than {} {} records: a map "
                        "cell holds their ids in 16 bits",
                        limit,
                        kind)});
        }
        Content::Table &out = content.tables_[kind];
        for (Entry *e : live)
        {
            auto &fields = *e->record.fields.object_if();
            for (const Field &f : schema.fields)
            {
                if (fields.contains(f.name))
                {
                    continue;
                }
                if (f.required && !e->faulted)
                {
                    s.problems.push_back(
                        Problem{
                            e->file,
                            e->place,
                            kind,
                            e->record.full_id,
                            f.name,
                            "missing required field"});
                }
                else if (!f.fallback.is_null())
                {
                    fields.emplace(f.name, f.fallback);
                }
            }
            // Every reference still names a live record.
            Check c;
            check(
                structure(schema.fields),
                e->record.fields,
                "",
                c);
            for (const Reference &r : c.references)
            {
                const JsonValue *v = at_pointer(
                    e->record.fields,
                    r.pointer);
                const std::string &to = *v->string_if();
                const Entry *t = s.entry(r.kind, to);
                std::string why;
                if (t == nullptr)
                {
                    why = "refers to no " + r.kind + " \""
                          + to + "\"";
                }
                else if (!t->live)
                {
                    why = "refers to \"" + to
                          + "\", which is disabled";
                }
                else if (t->is_abstract)
                {
                    why = "refers to \"" + to
                          + "\", which is abstract";
                }
                if (!why.empty())
                {
                    s.problems.push_back(
                        Problem{
                            e->file,
                            e->place,
                            kind,
                            e->record.full_id,
                            r.pointer.substr(1),
                            why});
                }
            }
            e->record.number = static_cast<std::uint32_t>(
                out.records.size() + 1);
            out.by_id.emplace(
                e->record.full_id,
                e->record.number);
            out.records.push_back(e->record);
        }
    }
    if (!s.problems.empty())
    {
        return std::unexpected(std::move(s.problems));
    }
    return content;
}

} // namespace sqgame
