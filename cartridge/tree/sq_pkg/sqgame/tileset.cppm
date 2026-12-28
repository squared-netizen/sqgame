// sqgame.tileset: a universe's art, read (tileset.md).
//
// The index (tilesets/<id>/tileset.json) maps records to
// sprites on pages of at most 2048 pixels: still images,
// joins for walls, weighted variants, facings and frame
// clips. This module reads it and answers what to draw for
// a record, with the fallbacks in order: its own sprite,
// `looks_like`, a glyph, and the debug build's magenta
// square. Pages themselves are the renderer's; their cache
// (which to keep under the texture budget) is here, so it
// is tested headless.

export module sqgame.tileset;

import std;
import sq.data;

export namespace sqgame
{

inline constexpr std::int32_t tileset_version = 1;
inline constexpr std::int32_t max_page_side = 2048;

/// `[page, x, y, width, height]` in pixels.
struct Image
{
    std::int32_t page = 0;
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t w = 0;
    std::int32_t h = 0;

    friend constexpr bool
    operator==(const Image &, const Image &) = default;
};

struct Frame
{
    Image image;
    std::int32_t ms = 100;
};

struct Clip
{
    std::vector<Frame> frames;
    /// a parts clip (Sprint 8's): version 1 draws the still
    bool parts = false;

    [[nodiscard]] std::int32_t
    length_ms() const noexcept;
};

/// The six connection forms (tileset.md, section 4).
enum class Join : std::uint8_t
{
    alone,
    end,
    edge,
    corner,
    t,
    center,
};

struct Sprite
{
    std::string id;
    std::vector<std::string> targets;
    /// the still image (a joined sprite's `alone`)
    std::optional<Image> image;
    /// joins: six forms, or sixteen by mask
    std::array<std::optional<Image>, 6> joins;
    std::vector<Image> masks;
    /// weighted variants
    std::vector<std::pair<std::int32_t, Image>> variants;
    /// 1, 4 or 8 facings: images clockwise from north
    std::int32_t facings = 1;
    std::vector<Image> facing_images;
    std::array<std::int32_t, 2> offset{};
    std::map<std::string, Clip, std::less<>> clips;
    /// the inspect pane's picture (at most 128 by 128)
    std::optional<Image> art;
};

/// What to draw for a record.
struct Look
{
    enum class Kind : std::uint8_t
    {
        sprite,
        glyph,
        missing,
    };
    Kind kind = Kind::missing;
    const Sprite *sprite = nullptr;
    /// a glyph: one character and a colour name
    std::string glyph;
    std::string color;
};

/// A tileset's index.
class Tileset
{
public:
    /// Read tileset.json's text; every problem found, when
    /// it can't be used.
    [[nodiscard]] static std::
        expected<Tileset, std::vector<std::string>>
        parse(std::string_view json);

    std::string id;
    std::int32_t cell = 32;
    std::vector<std::string> pages;
    std::vector<Sprite> sprites;
    /// the page sizes, when the reader knows them (checks)
    std::vector<std::pair<std::int32_t, std::int32_t>>
        page_sizes;

    /// The sprite drawing `target` ("terrain:<full id>"),
    /// by the tileset's own index then `looks_like`, at
    /// most 8 steps; null when none.
    [[nodiscard]] const Sprite *
    find(std::string_view target) const;

    /// What to draw: the sprite, or the glyph (the
    /// tileset's own, else `symbol` and `color` from the
    /// record), or missing.
    [[nodiscard]] Look
    look(
        std::string_view target,
        std::string_view symbol = {},
        std::string_view color = {}) const;

    /// Problems with the images: outside their page, or a
    /// page over 2048 (needs page_sizes).
    [[nodiscard]] std::vector<std::string>
    check_images() const;

private:
    /// Looked up by a `string_view`, so a lookup while
    /// drawing makes no `std::string` (Jesse's phone log,
    /// 2026-12-27: about 100 allocations a frame here).
    struct Hash
    {
        using is_transparent = void;
        [[nodiscard]] std::size_t
        operator()(std::string_view text) const noexcept
        {
            return std::hash<std::string_view>{}(text);
        }
    };
    template <typename Value>
    using Map = std::unordered_map<
        std::string,
        Value,
        Hash,
        std::equal_to<>>;

    Map<std::size_t> by_target_;
    Map<std::string> looks_like_;
    Map<std::pair<std::string, std::string>> glyphs_;
};

/// Which form and turn draws a mask (N 1, E 2, S 4, W 8):
/// quarter turns counter-clockwise from the form's base, as
/// CDDA's multitiles turn (ours: the base edge runs north
/// to south, the base corner joins south and east, the
/// base end joins south, the base T misses north).
[[nodiscard]] std::pair<Join, std::int32_t>
join_of(std::uint8_t mask) noexcept;

/// The image and turn for a joined sprite at a mask: the
/// tileset's sixteen if it has them (no turn), else the
/// form's image and its turn.
[[nodiscard]] std::optional<std::pair<Image, std::int32_t>>
joined(const Sprite &s, std::uint8_t mask);

/// A stable hash of a cell, for variants and clip offsets.
[[nodiscard]] std::uint32_t
cell_hash(
    std::int32_t x,
    std::int32_t y,
    std::int32_t z) noexcept;

/// The variant a cell shows: always the same for the cell.
[[nodiscard]] Image
variant(const Sprite &s, std::uint32_t hash);

/// The frame of `clip` at `ms` (the screen's clock), its
/// loop started `offset` ms in. A clip with parts gives
/// nothing (draw the still).
[[nodiscard]] std::optional<Image>
frame_at(
    const Clip &clip,
    std::int64_t ms,
    std::uint32_t offset);

/// A clip by name, falling back to idle; null for none.
[[nodiscard]] const Clip *
clip_of(const Sprite &s, std::string_view name);

/// Which pages to keep on the GPU: least recently drawn go
/// first past the budget (tileset.md, section 7).
class PageCache
{
public:
    explicit PageCache(
        std::int64_t budget_bytes = 64LL * 1024 * 1024)
        : budget_(budget_bytes)
    {
    }

    /// A page drawn this frame: true when it must be
    /// loaded.
    bool
    use(std::int32_t page, std::int64_t bytes);

    /// Pages to drop now: past the budget, least recent
    /// first, never one used this frame.
    [[nodiscard]] std::vector<std::int32_t>
    trim();

    /// Low memory: every page not drawn this frame.
    [[nodiscard]] std::vector<std::int32_t>
    drop_unused();

    /// A frame begins.
    void
    next_frame() noexcept
    {
        ++frame_;
    }

    /// Forget a page (it was dropped or the context lost).
    void
    forget(std::int32_t page);

    [[nodiscard]] std::int64_t
    resident() const noexcept
    {
        return resident_;
    }

    [[nodiscard]] bool
    loaded(std::int32_t page) const
    {
        return pages_.contains(page);
    }

    void
    set_budget(std::int64_t bytes) noexcept
    {
        budget_ = bytes;
    }

private:
    struct Page
    {
        std::int64_t bytes = 0;
        std::uint64_t last = 0;
    };
    std::int64_t budget_;
    std::int64_t resident_ = 0;
    std::uint64_t frame_ = 1;
    std::map<std::int32_t, Page> pages_;
};

} // namespace sqgame

namespace sqgame
{

namespace
{

using sq::data::JsonValue;

std::optional<std::int64_t>
int_of(const JsonValue &v)
{
    if (const auto *s = v.signed_integer_if())
    {
        return *s;
    }
    if (const auto *u = v.unsigned_integer_if())
    {
        return static_cast<std::int64_t>(*u);
    }
    return std::nullopt;
}

std::optional<Image>
image_of(
    const JsonValue *v,
    std::string_view where,
    std::vector<std::string> &faults)
{
    if (v == nullptr)
    {
        return std::nullopt;
    }
    const auto *a = v->array_if();
    if (a == nullptr || a->size() != 5)
    {
        faults.push_back(
            std::string(where)
            + ": an image is [page, x, y, width, height]");
        return std::nullopt;
    }
    std::array<std::int32_t, 5> n{};
    for (std::size_t i = 0; i < 5; ++i)
    {
        const auto x = int_of((*a)[i]);
        if (!x || *x < 0 || *x > 1 << 20)
        {
            faults.push_back(
                std::string(where)
                + ": an image's numbers are whole and not "
                  "below 0");
            return std::nullopt;
        }
        n[i] = static_cast<std::int32_t>(*x);
    }
    if (n[3] == 0 || n[4] == 0)
    {
        faults.push_back(
            std::string(where) + ": an image has no size");
        return std::nullopt;
    }
    return Image{n[0], n[1], n[2], n[3], n[4]};
}

std::string
text_of(const JsonValue *v)
{
    return v != nullptr && v->string_if() != nullptr
               ? *v->string_if()
               : std::string{};
}

constexpr std::array<std::string_view, 6> join_names{
    "alone",
    "end",
    "edge",
    "corner",
    "t",
    "center"};

} // namespace

std::int32_t
Clip::length_ms() const noexcept
{
    std::int32_t n = 0;
    for (const Frame &f : frames)
    {
        n += std::max(1, f.ms);
    }
    return n;
}

std::expected<Tileset, std::vector<std::string>>
Tileset::parse(std::string_view json)
{
    std::vector<std::string> faults;
    auto doc = sq::data::parse_json(json);
    if (!doc.has_value())
    {
        return std::unexpected(
            std::vector<std::string>{
                "tileset.json is not JSON"});
    }
    const JsonValue &root = *doc;
    if (root.object_if() == nullptr)
    {
        return std::unexpected(
            std::vector<std::string>{
                "tileset.json is not an object"});
    }
    Tileset t;
    t.id = text_of(root.find("id"));
    if (const JsonValue *v = root.find("version"))
    {
        if (int_of(*v).value_or(0) > tileset_version)
        {
            faults.push_back(
                std::format(
                    "version {}; this reads {}",
                    int_of(*v).value_or(0),
                    tileset_version));
        }
    }
    if (const JsonValue *c = root.find("cell"))
    {
        t.cell = static_cast<std::int32_t>(
            int_of(*c).value_or(32));
    }
    if (t.cell <= 0 || t.cell > 512)
    {
        faults.push_back(
            "cell: a whole number of pixels, 1 to 512");
    }
    if (const JsonValue *p = root.find("pages");
        p != nullptr && p->array_if() != nullptr)
    {
        for (const JsonValue &v : *p->array_if())
        {
            t.pages.push_back(text_of(&v));
        }
    }
    if (t.pages.empty())
    {
        faults.push_back("pages: at least one");
    }
    const JsonValue *list = root.find("sprites");
    if (list == nullptr || list->array_if() == nullptr)
    {
        faults.push_back("sprites: a list");
    }
    else
    {
        for (const JsonValue &j : *list->array_if())
        {
            Sprite s;
            s.id = text_of(j.find("id"));
            const std::string where = "sprite " + s.id;
            if (s.id.empty())
            {
                faults.push_back("a sprite has no id");
            }
            if (const JsonValue *f = j.find("for");
                f != nullptr && f->array_if() != nullptr)
            {
                for (const JsonValue &x : *f->array_if())
                {
                    s.targets.push_back(text_of(&x));
                }
            }
            s.image
                = image_of(j.find("image"), where, faults);
            if (const JsonValue *c = j.find("connect");
                c != nullptr && c->object_if() != nullptr)
            {
                for (std::size_t k = 0;
                     k < join_names.size();
                     ++k)
                {
                    s.joins[k] = image_of(
                        c->find(join_names[k]),
                        where + " "
                            + std::string(join_names[k]),
                        faults);
                }
                if (!s.image)
                {
                    s.image = s.joins[0];
                }
            }
            if (const JsonValue *m = j.find("masks");
                m != nullptr && m->array_if() != nullptr)
            {
                for (const JsonValue &x : *m->array_if())
                {
                    if (auto i = image_of(
                            &x,
                            where + " masks",
                            faults))
                    {
                        s.masks.push_back(*i);
                    }
                }
                if (s.masks.size() != 16)
                {
                    faults.push_back(
                        where
                        + ": masks has sixteen images");
                }
                if (!s.image && !s.masks.empty())
                {
                    s.image = s.masks[0];
                }
            }
            if (const JsonValue *v = j.find("variants");
                v != nullptr && v->array_if() != nullptr)
            {
                for (const JsonValue &x : *v->array_if())
                {
                    const auto w
                        = x.find("weight")
                              ? int_of(*x.find("weight"))
                                    .value_or(1)
                              : 1;
                    if (auto i = image_of(
                            x.find("image"),
                            where + " variant",
                            faults))
                    {
                        s.variants.emplace_back(
                            static_cast<std::int32_t>(
                                std::max<std::int64_t>(
                                    1,
                                    w)),
                            *i);
                    }
                }
                if (!s.image && !s.variants.empty())
                {
                    s.image = s.variants[0].second;
                }
            }
            if (const JsonValue *f = j.find("facings"))
            {
                s.facings = static_cast<std::int32_t>(
                    int_of(*f).value_or(1));
                if (s.facings != 1 && s.facings != 4
                    && s.facings != 8)
                {
                    faults.push_back(
                        where + ": facings is 1, 4 or 8");
                    s.facings = 1;
                }
            }
            if (const JsonValue *f
                = j.find("facing_images");
                f != nullptr && f->array_if() != nullptr)
            {
                for (const JsonValue &x : *f->array_if())
                {
                    if (auto i = image_of(
                            &x,
                            where + " facing",
                            faults))
                    {
                        s.facing_images.push_back(*i);
                    }
                }
            }
            if (const JsonValue *o = j.find("offset");
                o != nullptr && o->array_if() != nullptr
                && o->array_if()->size() == 2)
            {
                s.offset
                    = {static_cast<std::int32_t>(
                           int_of((*o->array_if())[0])
                               .value_or(0)),
                       static_cast<std::int32_t>(
                           int_of((*o->array_if())[1])
                               .value_or(0))};
            }
            if (const JsonValue *c = j.find("clips");
                c != nullptr && c->object_if() != nullptr)
            {
                for (const auto &[name, clip] :
                     *c->object_if())
                {
                    Clip cl;
                    if (clip.find("parts") != nullptr)
                    {
                        cl.parts = true;
                    }
                    if (const JsonValue *fr
                        = clip.find("frames");
                        fr != nullptr
                        && fr->array_if() != nullptr)
                    {
                        for (const JsonValue &x :
                             *fr->array_if())
                        {
                            Frame f;
                            if (auto i = image_of(
                                    x.find("image"),
                                    where + " clip " + name,
                                    faults))
                            {
                                f.image = *i;
                            }
                            f.ms = x.find("ms")
                                       ? static_cast<
                                             std::int32_t>(
                                             int_of(
                                                 *x.find(
                                                     "ms"))
                                                 .value_or(
                                                     100))
                                       : 100;
                            if (f.ms <= 0)
                            {
                                faults.push_back(
                                    where + " clip " + name
                                    + ": a frame lasts at "
                                      "least 1 ms");
                                f.ms = 1;
                            }
                            cl.frames.push_back(f);
                        }
                    }
                    if (!s.image && !cl.frames.empty())
                    {
                        s.image = cl.frames[0].image;
                    }
                    s.clips.emplace(name, std::move(cl));
                }
            }
            s.art = image_of(
                j.find("art"),
                where + " art",
                faults);
            if (s.art && (s.art->w > 128 || s.art->h > 128))
            {
                faults.push_back(
                    where
                    + ": art is at most 128 by 128 pixels");
            }
            if (!s.image && s.facing_images.empty())
            {
                faults.push_back(where + ": no image");
            }
            if (!s.image && !s.facing_images.empty())
            {
                s.image = s.facing_images[0];
            }
            t.sprites.push_back(std::move(s));
        }
    }
    for (std::size_t i = 0; i < t.sprites.size(); ++i)
    {
        for (const std::string &target :
             t.sprites[i].targets)
        {
            t.by_target_.emplace(target, i);
        }
    }
    if (const JsonValue *l = root.find("looks_like");
        l != nullptr && l->object_if() != nullptr)
    {
        for (const auto &[from, to] : *l->object_if())
        {
            t.looks_like_.emplace(from, text_of(&to));
        }
    }
    if (const JsonValue *g = root.find("glyphs");
        g != nullptr && g->object_if() != nullptr)
    {
        for (const auto &[target, v] : *g->object_if())
        {
            const auto *a = v.array_if();
            if (a != nullptr && a->size() == 2)
            {
                t.glyphs_.emplace(
                    target,
                    std::pair{
                        text_of(&(*a)[0]),
                        text_of(&(*a)[1])});
            }
        }
    }
    for (const Sprite &s : t.sprites)
    {
        auto check = [&](const Image &i)
        {
            if (i.page < 0
                || static_cast<std::size_t>(i.page)
                       >= t.pages.size())
            {
                faults.push_back(
                    std::format(
                        "sprite {}: page {} is not one of "
                        "its {}",
                        s.id,
                        i.page,
                        t.pages.size()));
            }
        };
        if (s.image)
        {
            check(*s.image);
        }
        for (const Image &i : s.masks)
        {
            check(i);
        }
    }
    if (!faults.empty())
    {
        return std::unexpected(std::move(faults));
    }
    return t;
}

const Sprite *
Tileset::find(std::string_view target) const
{
    std::string_view at = target;
    for (int step = 0; step <= 8; ++step)
    {
        if (const auto it = by_target_.find(at);
            it != by_target_.end())
        {
            return &sprites[it->second];
        }
        const auto next = looks_like_.find(at);
        if (next == looks_like_.end())
        {
            return nullptr;
        }
        at = next->second;
    }
    return nullptr;
}

Look
Tileset::look(
    std::string_view target,
    std::string_view symbol,
    std::string_view color) const
{
    Look l;
    if (const Sprite *s = find(target))
    {
        l.kind = Look::Kind::sprite;
        l.sprite = s;
        return l;
    }
    if (const auto it = glyphs_.find(target);
        it != glyphs_.end())
    {
        l.kind = Look::Kind::glyph;
        l.glyph = it->second.first;
        l.color = it->second.second;
        return l;
    }
    if (!symbol.empty())
    {
        l.kind = Look::Kind::glyph;
        l.glyph = std::string(symbol);
        l.color
            = color.empty() ? "white" : std::string(color);
        return l;
    }
    return l;
}

std::vector<std::string>
Tileset::check_images() const
{
    std::vector<std::string> out;
    for (std::size_t p = 0; p < page_sizes.size(); ++p)
    {
        const auto [w, h] = page_sizes[p];
        if (w > max_page_side || h > max_page_side)
        {
            out.push_back(
                std::format(
                    "page {} is {} by {}: over {}",
                    p,
                    w,
                    h,
                    max_page_side));
        }
    }
    auto inside = [&](const Sprite &s, const Image &i)
    {
        const auto p = static_cast<std::size_t>(i.page);
        if (p >= page_sizes.size())
        {
            return;
        }
        const auto [w, h] = page_sizes[p];
        if (i.x + i.w > w || i.y + i.h > h)
        {
            out.push_back(
                std::format(
                    "sprite {}: an image lies outside page "
                    "{}",
                    s.id,
                    i.page));
        }
    };
    for (const Sprite &s : sprites)
    {
        if (s.image)
        {
            inside(s, *s.image);
        }
        for (const auto &j : s.joins)
        {
            if (j)
            {
                inside(s, *j);
            }
        }
        for (const Image &i : s.masks)
        {
            inside(s, i);
        }
        for (const auto &[w, i] : s.variants)
        {
            inside(s, i);
        }
        for (const Image &i : s.facing_images)
        {
            inside(s, i);
        }
        for (const auto &[name, c] : s.clips)
        {
            for (const Frame &f : c.frames)
            {
                inside(s, f.image);
            }
        }
        if (s.art)
        {
            inside(s, *s.art);
        }
    }
    return out;
}

std::pair<Join, std::int32_t>
join_of(std::uint8_t mask) noexcept
{
    const bool n = (mask & 1) != 0;
    const bool e = (mask & 2) != 0;
    const bool s = (mask & 4) != 0;
    const bool w = (mask & 8) != 0;
    const int count = n + e + s + w;
    switch (count)
    {
        case 0:
            return {Join::alone, 0};
        case 4:
            return {Join::center, 0};
        case 1:
            return {Join::end, s ? 0 : e ? 1 : n ? 2 : 3};
        case 2:
            if (n && s)
            {
                return {Join::edge, 0};
            }
            if (e && w)
            {
                return {Join::edge, 1};
            }
            return {
                Join::corner,
                (s && e)   ? 0
                : (n && e) ? 1
                : (n && w) ? 2
                           : 3};
        default:
            // Which side is missing.
            return {Join::t, !n ? 0 : !w ? 1 : !s ? 2 : 3};
    }
}

std::optional<std::pair<Image, std::int32_t>>
joined(const Sprite &s, std::uint8_t mask)
{
    mask &= 15;
    if (s.masks.size() == 16)
    {
        return std::pair{s.masks[mask], 0};
    }
    const auto [form, turn] = join_of(mask);
    if (const auto &i
        = s.joins[static_cast<std::size_t>(form)])
    {
        return std::pair{*i, turn};
    }
    if (s.image)
    {
        return std::pair{*s.image, 0};
    }
    return std::nullopt;
}

std::uint32_t
cell_hash(
    std::int32_t x,
    std::int32_t y,
    std::int32_t z) noexcept
{
    std::uint64_t h = static_cast<std::uint32_t>(x);
    h = h * 0x9e3779b97f4a7c15ULL
        ^ static_cast<std::uint32_t>(y);
    h = h * 0xbf58476d1ce4e5b9ULL
        ^ static_cast<std::uint32_t>(z);
    h ^= h >> 31;
    h *= 0x94d049bb133111ebULL;
    h ^= h >> 29;
    return static_cast<std::uint32_t>(h);
}

Image
variant(const Sprite &s, std::uint32_t hash)
{
    if (s.variants.empty())
    {
        return s.image.value_or(Image{});
    }
    std::int64_t total = 0;
    for (const auto &[w, i] : s.variants)
    {
        total += w;
    }
    std::int64_t pick = hash % total;
    for (const auto &[w, i] : s.variants)
    {
        if (pick < w)
        {
            return i;
        }
        pick -= w;
    }
    return s.variants.back().second;
}

std::optional<Image>
frame_at(
    const Clip &clip,
    std::int64_t ms,
    std::uint32_t offset)
{
    if (clip.parts || clip.frames.empty())
    {
        return std::nullopt;
    }
    const std::int64_t length = clip.length_ms();
    std::int64_t at = (ms + offset) % length;
    if (at < 0)
    {
        at += length;
    }
    for (const Frame &f : clip.frames)
    {
        if (at < std::max(1, f.ms))
        {
            return f.image;
        }
        at -= std::max(1, f.ms);
    }
    return clip.frames.back().image;
}

const Clip *
clip_of(const Sprite &s, std::string_view name)
{
    if (const auto it = s.clips.find(name);
        it != s.clips.end())
    {
        return &it->second;
    }
    if (const auto it = s.clips.find("idle");
        it != s.clips.end())
    {
        return &it->second;
    }
    return nullptr;
}

bool
PageCache::use(std::int32_t page, std::int64_t bytes)
{
    auto [it, fresh] = pages_.try_emplace(page);
    it->second.last = frame_;
    if (fresh)
    {
        it->second.bytes = bytes;
        resident_ += bytes;
    }
    return fresh;
}

std::vector<std::int32_t>
PageCache::trim()
{
    std::vector<std::int32_t> out;
    while (resident_ > budget_)
    {
        auto oldest = pages_.end();
        for (auto it = pages_.begin(); it != pages_.end();
             ++it)
        {
            if (it->second.last != frame_
                && (oldest == pages_.end()
                    || it->second.last
                           < oldest->second.last))
            {
                oldest = it;
            }
        }
        if (oldest == pages_.end())
        {
            break;
        }
        out.push_back(oldest->first);
        resident_ -= oldest->second.bytes;
        pages_.erase(oldest);
    }
    return out;
}

std::vector<std::int32_t>
PageCache::drop_unused()
{
    std::vector<std::int32_t> out;
    for (auto it = pages_.begin(); it != pages_.end();)
    {
        if (it->second.last != frame_)
        {
            out.push_back(it->first);
            resident_ -= it->second.bytes;
            it = pages_.erase(it);
        }
        else
        {
            ++it;
        }
    }
    return out;
}

void
PageCache::forget(std::int32_t page)
{
    if (const auto it = pages_.find(page);
        it != pages_.end())
    {
        resident_ -= it->second.bytes;
        pages_.erase(it);
    }
}

} // namespace sqgame
