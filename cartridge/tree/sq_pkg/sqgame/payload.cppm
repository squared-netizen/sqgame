// sqgame.payload: the binary entries of a save
// (docs/specs/save-format.md, sections 3 and 4).
//
// Every .bin entry starts with the same header (magic
// SQGS, the save format version, the entry's kind, the
// payload's length), little-endian throughout. A payload
// starts with its string palette, the full string ids it
// uses (integer ids change between loads), then its
// sections: each a component's name, version, length and
// bytes, so a reader can skip one it doesn't need.
//
// A section holds either a value tree (null, booleans,
// integers, strings, arrays, objects: no fractions, since
// every value is an integer) or bytes a component codes
// itself (stored chunks). Every string goes through the
// palette.

export module sqgame.payload;

import std;
import sq.data;

export namespace sqgame
{

using sq::data::JsonValue;

/// The save format version (save-format.md, section 3).
inline constexpr std::uint16_t save_format_version = 1;

/// What an entry holds.
enum class EntryKind : std::uint16_t
{
    chunks = 1,
    entities = 2,
    state = 3,
};

/// Little-endian bytes, appended.
class ByteWriter
{
public:
    void
    u8(std::uint8_t v)
    {
        out_.push_back(static_cast<std::byte>(v));
    }

    void
    u16(std::uint16_t v)
    {
        put(v, 2);
    }

    void
    u32(std::uint32_t v)
    {
        put(v, 4);
    }

    void
    u64(std::uint64_t v)
    {
        put(v, 8);
    }

    void
    i8(std::int8_t v)
    {
        u8(static_cast<std::uint8_t>(v));
    }

    void
    i32(std::int32_t v)
    {
        u32(static_cast<std::uint32_t>(v));
    }

    void
    i64(std::int64_t v)
    {
        u64(static_cast<std::uint64_t>(v));
    }

    void
    bytes(std::span<const std::byte> b)
    {
        out_.insert(out_.end(), b.begin(), b.end());
    }

    void
    text(std::string_view s)
    {
        u32(static_cast<std::uint32_t>(s.size()));
        bytes(std::as_bytes(std::span(s)));
    }

    /// Overwrite 4 bytes at `at` (a length written
    /// before the bytes it counts).
    void
    patch_u32(std::size_t at, std::uint32_t v)
    {
        for (int i = 0; i < 4; ++i)
        {
            out_[at + static_cast<std::size_t>(i)]
                = static_cast<std::byte>(v >> (8 * i));
        }
    }

    [[nodiscard]] std::size_t
    size() const noexcept
    {
        return out_.size();
    }

    [[nodiscard]] std::vector<std::byte> &
    data() noexcept
    {
        return out_;
    }

    [[nodiscard]] std::vector<std::byte>
    take() noexcept
    {
        return std::move(out_);
    }

private:
    void
    put(std::uint64_t v, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            out_.push_back(
                static_cast<std::byte>(v >> (8 * i)));
        }
    }

    std::vector<std::byte> out_;
};

/// Little-endian bytes, read with bounds checked: past
/// the end, every read gives 0 and ok() turns false.
class ByteReader
{
public:
    explicit ByteReader(std::span<const std::byte> in)
        : in_(in)
    {
    }

    [[nodiscard]] std::uint8_t
    u8()
    {
        return static_cast<std::uint8_t>(get(1));
    }

    [[nodiscard]] std::uint16_t
    u16()
    {
        return static_cast<std::uint16_t>(get(2));
    }

    [[nodiscard]] std::uint32_t
    u32()
    {
        return static_cast<std::uint32_t>(get(4));
    }

    [[nodiscard]] std::uint64_t
    u64()
    {
        return get(8);
    }

    [[nodiscard]] std::int8_t
    i8()
    {
        return static_cast<std::int8_t>(u8());
    }

    [[nodiscard]] std::int32_t
    i32()
    {
        return static_cast<std::int32_t>(u32());
    }

    [[nodiscard]] std::int64_t
    i64()
    {
        return static_cast<std::int64_t>(u64());
    }

    [[nodiscard]] std::span<const std::byte>
    bytes(std::size_t n)
    {
        if (!ok_ || in_.size() - at_ < n)
        {
            ok_ = false;
            return {};
        }
        auto s = in_.subspan(at_, n);
        at_ += n;
        return s;
    }

    [[nodiscard]] std::string
    text()
    {
        const std::uint32_t n = u32();
        auto b = bytes(n);
        return std::string(
            reinterpret_cast<const char *>(b.data()),
            b.size());
    }

    [[nodiscard]] bool
    ok() const noexcept
    {
        return ok_;
    }

    [[nodiscard]] bool
    done() const noexcept
    {
        return at_ == in_.size();
    }

    void
    fail() noexcept
    {
        ok_ = false;
    }

    [[nodiscard]] std::size_t
    left() const noexcept
    {
        return in_.size() - at_;
    }

private:
    std::uint64_t
    get(int n)
    {
        const auto len = static_cast<std::size_t>(n);
        if (!ok_ || in_.size() - at_ < len)
        {
            ok_ = false;
            return 0;
        }
        std::uint64_t v = 0;
        for (std::size_t i = 0; i < len; ++i)
        {
            v |= std::uint64_t{std::to_integer<
                     std::uint8_t>(in_[at_ + i])}
                 << (8 * i);
        }
        at_ += len;
        return v;
    }

    std::span<const std::byte> in_;
    std::size_t at_ = 0;
    bool ok_ = true;
};

/// A payload's strings, each once, by place.
class Palette
{
public:
    /// The place of `s`, added if new.
    std::uint32_t
    intern(std::string_view s);

    [[nodiscard]] const std::string *
    at(std::uint32_t i) const noexcept
    {
        return i < strings_.size() ? &strings_[i] : nullptr;
    }

    [[nodiscard]] std::span<const std::string>
    strings() const noexcept
    {
        return strings_;
    }

    /// The place of `s`, if it is there.
    [[nodiscard]] std::optional<std::uint32_t>
    find(std::string_view s) const;

    void
    add_read(std::string s)
    {
        const auto i
            = static_cast<std::uint32_t>(strings_.size());
        index_.emplace(s, i);
        strings_.push_back(std::move(s));
    }

private:
    std::vector<std::string> strings_;
    std::unordered_map<std::string, std::uint32_t> index_;
};

/// One section of a payload.
struct Section
{
    std::string name;
    std::uint16_t version = 1;
    std::vector<std::byte> bytes;
};

/// A payload being written: sections that share one
/// palette.
class PayloadWriter
{
public:
    [[nodiscard]] Palette &
    palette() noexcept
    {
        return palette_;
    }

    /// A section of a value tree.
    void
    tree(
        std::string_view name,
        std::uint16_t version,
        const JsonValue &value);

    /// A section of bytes coded by its component, its
    /// strings already in palette().
    void
    raw(std::string_view name,
        std::uint16_t version,
        std::vector<std::byte> bytes);

    /// The whole entry: header, palette, sections.
    [[nodiscard]] std::vector<std::byte>
    entry(EntryKind kind) const;

private:
    Palette palette_;
    std::vector<Section> sections_;
};

/// An entry read back.
struct Payload
{
    EntryKind kind = EntryKind::state;
    Palette palette;
    std::vector<Section> sections;

    [[nodiscard]] const Section *
    section(std::string_view name) const noexcept;
};

/// An entry's bytes read: its header checked, its
/// palette and sections split out. Errors say why.
[[nodiscard]] std::expected<Payload, std::string>
read_entry(std::span<const std::byte> bytes);

/// A value tree coded with a palette.
void
encode_tree(
    const JsonValue &value,
    Palette &palette,
    ByteWriter &out);

[[nodiscard]] std::expected<JsonValue, std::string>
decode_tree(ByteReader &in, const Palette &palette);

/// The text form of an entry, for debugging (save-format
/// md, section 4): its kind, palette and sections, a
/// tree section as its value and a raw one as given by
/// `raw_to_text`, or as base-16 bytes.
[[nodiscard]] JsonValue
entry_to_text(
    const Payload &p,
    const std::function<std::optional<JsonValue>(
        const Section &,
        const Palette &)> &raw_to_text);

/// Back from the text form to an entry's bytes; a raw
/// section's text is turned back by `text_to_raw`.
[[nodiscard]] std::expected<
    std::vector<std::byte>,
    std::string>
entry_from_text(
    const JsonValue &text,
    const std::function<
        std::expected<std::vector<std::byte>, std::string>(
            std::string_view name,
            const JsonValue &value,
            Palette &palette)> &text_to_raw);

} // namespace sqgame

namespace sqgame
{

std::uint32_t
Palette::intern(std::string_view s)
{
    const std::string key(s);
    if (const auto it = index_.find(key);
        it != index_.end())
    {
        return it->second;
    }
    const auto i
        = static_cast<std::uint32_t>(strings_.size());
    strings_.push_back(key);
    index_.emplace(key, i);
    return i;
}

std::optional<std::uint32_t>
Palette::find(std::string_view s) const
{
    const auto it = index_.find(std::string(s));
    if (it == index_.end())
    {
        return std::nullopt;
    }
    return it->second;
}

namespace
{

enum Tag : std::uint8_t
{
    tag_null = 0,
    tag_false = 1,
    tag_true = 2,
    tag_int = 3,
    tag_uint = 4,
    tag_string = 5,
    tag_array = 6,
    tag_object = 7,
};

constexpr std::array<std::byte, 4> magic{
    std::byte{'S'},
    std::byte{'Q'},
    std::byte{'G'},
    std::byte{'S'}};

std::string
hex(std::span<const std::byte> b)
{
    static constexpr char digits[] = "0123456789abcdef";
    std::string s;
    s.reserve(b.size() * 2);
    for (const std::byte x : b)
    {
        const auto v = std::to_integer<unsigned>(x);
        s += digits[v >> 4];
        s += digits[v & 15];
    }
    return s;
}

std::optional<std::vector<std::byte>>
unhex(std::string_view s)
{
    if (s.size() % 2 != 0)
    {
        return std::nullopt;
    }
    std::vector<std::byte> out;
    out.reserve(s.size() / 2);
    for (std::size_t i = 0; i < s.size(); i += 2)
    {
        unsigned v = 0;
        const auto r = std::from_chars(
            s.data() + i,
            s.data() + i + 2,
            v,
            16);
        if (r.ec != std::errc{})
        {
            return std::nullopt;
        }
        out.push_back(static_cast<std::byte>(v));
    }
    return out;
}

} // namespace

void
encode_tree(
    const JsonValue &value,
    Palette &palette,
    ByteWriter &out)
{
    if (value.is_null())
    {
        out.u8(tag_null);
    }
    else if (const bool *b = value.boolean_if())
    {
        out.u8(*b ? tag_true : tag_false);
    }
    else if (const auto *s = value.signed_integer_if())
    {
        out.u8(tag_int);
        out.i64(*s);
    }
    else if (const auto *u = value.unsigned_integer_if())
    {
        out.u8(tag_uint);
        out.u64(*u);
    }
    else if (const std::string *t = value.string_if())
    {
        out.u8(tag_string);
        out.u32(palette.intern(*t));
    }
    else if (const auto *a = value.array_if())
    {
        out.u8(tag_array);
        out.u32(static_cast<std::uint32_t>(a->size()));
        for (const JsonValue &v : *a)
        {
            encode_tree(v, palette, out);
        }
    }
    else if (const auto *o = value.object_if())
    {
        out.u8(tag_object);
        out.u32(static_cast<std::uint32_t>(o->size()));
        for (const auto &[k, v] : *o)
        {
            out.u32(palette.intern(k));
            encode_tree(v, palette, out);
        }
    }
    else
    {
        // A fraction: never in a save (every value is an
        // integer). Written as null so nothing is lost
        // silently: the reader's field keeps its default.
        out.u8(tag_null);
    }
}

std::expected<JsonValue, std::string>
decode_tree(ByteReader &in, const Palette &palette)
{
    const std::uint8_t tag = in.u8();
    auto string_at = [&](std::uint32_t i)
        -> std::expected<std::string, std::string>
    {
        const std::string *s = palette.at(i);
        if (s == nullptr)
        {
            return std::unexpected(
                std::format(
                    "string {} is not in the palette",
                    i));
        }
        return *s;
    };
    switch (tag)
    {
        case tag_null:
            return JsonValue{};
        case tag_false:
            return JsonValue(false);
        case tag_true:
            return JsonValue(true);
        case tag_int:
            return JsonValue(in.i64());
        case tag_uint:
            return JsonValue(in.u64());
        case tag_string:
        {
            auto s = string_at(in.u32());
            if (!s.has_value())
            {
                return std::unexpected(s.error());
            }
            return JsonValue(std::move(*s));
        }
        case tag_array:
        {
            const std::uint32_t n = in.u32();
            if (n > in.left())
            {
                return std::unexpected(
                    "an array longer than "
                    "its entry");
            }
            JsonValue::Array a;
            a.reserve(n);
            for (std::uint32_t i = 0; i < n && in.ok(); ++i)
            {
                auto v = decode_tree(in, palette);
                if (!v.has_value())
                {
                    return v;
                }
                a.push_back(std::move(*v));
            }
            return JsonValue(std::move(a));
        }
        case tag_object:
        {
            const std::uint32_t n = in.u32();
            if (n > in.left())
            {
                return std::unexpected(
                    "an object longer than "
                    "its entry");
            }
            JsonValue::Object o;
            for (std::uint32_t i = 0; i < n && in.ok(); ++i)
            {
                auto k = string_at(in.u32());
                if (!k.has_value())
                {
                    return std::unexpected(k.error());
                }
                auto v = decode_tree(in, palette);
                if (!v.has_value())
                {
                    return v;
                }
                o.insert_or_assign(
                    std::move(*k),
                    std::move(*v));
            }
            return JsonValue(std::move(o));
        }
        default:
            return std::unexpected(
                std::format(
                    "a value of unknown tag {}",
                    tag));
    }
}

void
PayloadWriter::tree(
    std::string_view name,
    std::uint16_t version,
    const JsonValue &value)
{
    palette_.intern(name);
    ByteWriter w;
    encode_tree(value, palette_, w);
    sections_.push_back(
        Section{std::string(name), version, w.take()});
}

void
PayloadWriter::raw(
    std::string_view name,
    std::uint16_t version,
    std::vector<std::byte> bytes)
{
    palette_.intern(name);
    sections_.push_back(
        Section{
            std::string(name),
            version,
            std::move(bytes)});
}

std::vector<std::byte>
PayloadWriter::entry(EntryKind kind) const
{
    ByteWriter w;
    w.bytes(magic);
    w.u16(save_format_version);
    w.u16(static_cast<std::uint16_t>(kind));
    const std::size_t length_at = w.size();
    w.u32(0);
    const std::size_t start = w.size();
    w.u32(
        static_cast<std::uint32_t>(
            palette_.strings().size()));
    for (const std::string &s : palette_.strings())
    {
        w.text(s);
    }
    w.u16(static_cast<std::uint16_t>(sections_.size()));
    for (const Section &s : sections_)
    {
        w.u32(palette_.find(s.name).value_or(0));
        w.u16(s.version);
        w.u32(static_cast<std::uint32_t>(s.bytes.size()));
        w.bytes(s.bytes);
    }
    w.patch_u32(
        length_at,
        static_cast<std::uint32_t>(w.size() - start));
    return w.take();
}

const Section *
Payload::section(std::string_view name) const noexcept
{
    for (const Section &s : sections)
    {
        if (s.name == name)
        {
            return &s;
        }
    }
    return nullptr;
}

std::expected<Payload, std::string>
read_entry(std::span<const std::byte> bytes)
{
    ByteReader r(bytes);
    const auto m = r.bytes(4);
    if (!r.ok() || !std::ranges::equal(m, magic))
    {
        return std::unexpected(
            "not a sqgame save entry (no "
            "SQGS)");
    }
    const std::uint16_t version = r.u16();
    if (version != save_format_version)
    {
        return std::unexpected(
            std::format(
                "save format {}; this engine reads {}",
                version,
                save_format_version));
    }
    Payload p;
    p.kind = static_cast<EntryKind>(r.u16());
    const std::uint32_t length = r.u32();
    if (!r.ok() || length != r.left())
    {
        return std::unexpected(
            std::format(
                "its length says {} bytes; {} are there",
                length,
                r.left()));
    }
    const std::uint32_t strings = r.u32();
    if (strings > r.left())
    {
        return std::unexpected(
            "a palette longer than its "
            "entry");
    }
    for (std::uint32_t i = 0; i < strings && r.ok(); ++i)
    {
        p.palette.add_read(r.text());
    }
    const std::uint16_t count = r.u16();
    for (std::uint16_t i = 0; i < count && r.ok(); ++i)
    {
        Section s;
        const std::string *name = p.palette.at(r.u32());
        s.version = r.u16();
        const std::uint32_t n = r.u32();
        auto b = r.bytes(n);
        if (name == nullptr || !r.ok())
        {
            return std::unexpected("a section cut short");
        }
        s.name = *name;
        s.bytes.assign(b.begin(), b.end());
        p.sections.push_back(std::move(s));
    }
    if (!r.ok() || !r.done())
    {
        return std::unexpected(
            "its sections don't fill it");
    }
    return p;
}

JsonValue
entry_to_text(
    const Payload &p,
    const std::function<std::optional<JsonValue>(
        const Section &,
        const Palette &)> &raw_to_text)
{
    JsonValue::Array sections;
    for (const Section &s : p.sections)
    {
        JsonValue::Object o;
        o.emplace("name", JsonValue(s.name));
        o.emplace(
            "version",
            JsonValue(std::int64_t{s.version}));
        std::optional<JsonValue> v;
        if (raw_to_text)
        {
            v = raw_to_text(s, p.palette);
        }
        if (v)
        {
            o.emplace("value", std::move(*v));
        }
        else
        {
            ByteReader r(s.bytes);
            auto t = decode_tree(r, p.palette);
            if (t.has_value() && r.ok() && r.done())
            {
                o.emplace("tree", std::move(*t));
            }
            else
            {
                o.emplace("bytes", JsonValue(hex(s.bytes)));
            }
        }
        sections.push_back(JsonValue(std::move(o)));
    }
    JsonValue::Array strings;
    for (const std::string &s : p.palette.strings())
    {
        strings.emplace_back(s);
    }
    JsonValue::Object out;
    out.emplace("palette", JsonValue(std::move(strings)));
    out.emplace("format", JsonValue("sqgame-save-entry"));
    out.emplace(
        "version",
        JsonValue(std::int64_t{save_format_version}));
    out.emplace(
        "kind",
        JsonValue(
            std::int64_t{
                static_cast<std::uint16_t>(p.kind)}));
    out.emplace("sections", JsonValue(std::move(sections)));
    return JsonValue(std::move(out));
}

std::expected<std::vector<std::byte>, std::string>
entry_from_text(
    const JsonValue &text,
    const std::function<
        std::expected<std::vector<std::byte>, std::string>(
            std::string_view name,
            const JsonValue &value,
            Palette &palette)> &text_to_raw)
{
    const JsonValue *kind = text.find("kind");
    const JsonValue *sections = text.find("sections");
    if (kind == nullptr || sections == nullptr
        || sections->array_if() == nullptr)
    {
        return std::unexpected(
            "not a save entry's text form");
    }
    std::int64_t k = 0;
    if (const auto *s = kind->signed_integer_if())
    {
        k = *s;
    }
    else if (const auto *u = kind->unsigned_integer_if())
    {
        k = static_cast<std::int64_t>(*u);
    }
    PayloadWriter w;
    // The palette in its order first, so the bytes come
    // back the same.
    if (const JsonValue *pal = text.find("palette");
        pal != nullptr && pal->array_if() != nullptr)
    {
        for (const JsonValue &s : *pal->array_if())
        {
            if (s.string_if() != nullptr)
            {
                w.palette().intern(*s.string_if());
            }
        }
    }
    for (const JsonValue &s : *sections->array_if())
    {
        const JsonValue *name = s.find("name");
        const JsonValue *version = s.find("version");
        if (name == nullptr || name->string_if() == nullptr
            || version == nullptr)
        {
            return std::unexpected(
                "a section without a name or "
                "version");
        }
        std::uint16_t v = 1;
        if (const auto *x = version->unsigned_integer_if())
        {
            v = static_cast<std::uint16_t>(*x);
        }
        else if (
            const auto *y = version->signed_integer_if())
        {
            v = static_cast<std::uint16_t>(*y);
        }
        if (const JsonValue *t = s.find("tree"))
        {
            w.tree(*name->string_if(), v, *t);
        }
        else if (const JsonValue *val = s.find("value"))
        {
            w.palette().intern(*name->string_if());
            auto raw = text_to_raw(
                *name->string_if(),
                *val,
                w.palette());
            if (!raw.has_value())
            {
                return std::unexpected(raw.error());
            }
            w.raw(*name->string_if(), v, std::move(*raw));
        }
        else if (const JsonValue *b = s.find("bytes"))
        {
            auto raw = b->string_if() == nullptr
                           ? std::nullopt
                           : unhex(*b->string_if());
            if (!raw)
            {
                return std::unexpected("bad bytes");
            }
            w.raw(*name->string_if(), v, std::move(*raw));
        }
    }
    return w.entry(static_cast<EntryKind>(k));
}

} // namespace sqgame
