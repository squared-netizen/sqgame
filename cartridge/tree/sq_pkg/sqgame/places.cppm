// sqgame.places: where each value of a JSON text is, by
// its JSON pointer (RFC 6901), as a line and column, so a
// problem in a record names its file, line and column
// (docs/specs/data-format.md, section 10).
//
// sq.data parses and checks the text first; this walks
// the same, already valid, text once more and notes where
// each value starts. For an object member the place is
// its key's.

export module sqgame.places;

import std;

export namespace sqgame
{

/// A line and column, both from 1.
struct Place
{
    std::uint32_t line = 0;
    std::uint32_t column = 0;
};

/// Places by JSON pointer: "" the root, "/0" the first
/// item of an array, "/0/move_cost" a member of it.
class Places
{
public:
    /// The places of `text`, which sq.data has parsed.
    [[nodiscard]] static Places
    of(std::string_view text);

    /// The place of `pointer`, or of the nearest value
    /// that holds it.
    [[nodiscard]] Place
    at(std::string_view pointer) const;

private:
    std::unordered_map<std::string, Place> places_;
};

/// "/" + key, escaped as RFC 6901 says.
[[nodiscard]] std::string
pointer_step(std::string_view key)
{
    std::string out = "/";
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

} // namespace sqgame

namespace sqgame
{

namespace
{

struct Walker
{
    std::string_view text;
    std::size_t at = 0;
    std::uint32_t line = 1;
    std::uint32_t column = 1;
    std::unordered_map<std::string, Place> *out = nullptr;

    void
    step()
    {
        if (text[at] == '\n')
        {
            ++line;
            column = 1;
        }
        else if (
            (static_cast<unsigned char>(text[at]) & 0xc0)
            != 0x80)
        {
            ++column;
        }
        ++at;
    }

    void
    skip_space()
    {
        while (at < text.size()
               && (text[at] == ' ' || text[at] == '\t'
                   || text[at] == '\n' || text[at] == '\r'))
        {
            step();
        }
    }

    /// A string's contents, its escapes undone only as
    /// far as a key needs (\" \\ \/ and \uXXXX left as
    /// written: keys in records are plain).
    std::string
    string()
    {
        std::string s;
        step(); // the opening quote
        while (at < text.size() && text[at] != '"')
        {
            if (text[at] == '\\')
            {
                step();
                if (at < text.size())
                {
                    s += text[at];
                }
            }
            else
            {
                s += text[at];
            }
            step();
        }
        if (at < text.size())
        {
            step(); // the closing quote
        }
        return s;
    }

    void
    value(const std::string &pointer)
    {
        skip_space();
        if (at >= text.size())
        {
            return;
        }
        out->try_emplace(pointer, Place{line, column});
        const char c = text[at];
        if (c == '{')
        {
            step();
            skip_space();
            while (at < text.size() && text[at] != '}')
            {
                const Place key_place{line, column};
                const std::string key = string();
                const std::string member
                    = pointer + pointer_step(key);
                out->try_emplace(member, key_place);
                skip_space();
                step(); // ':'
                skip_space();
                value(member);
                skip_space();
                if (at < text.size() && text[at] == ',')
                {
                    step();
                    skip_space();
                }
            }
            if (at < text.size())
            {
                step();
            }
        }
        else if (c == '[')
        {
            step();
            skip_space();
            std::size_t i = 0;
            while (at < text.size() && text[at] != ']')
            {
                value(pointer + "/" + std::to_string(i));
                ++i;
                skip_space();
                if (at < text.size() && text[at] == ',')
                {
                    step();
                    skip_space();
                }
            }
            if (at < text.size())
            {
                step();
            }
        }
        else if (c == '"')
        {
            (void)string();
        }
        else
        {
            while (at < text.size() && text[at] != ','
                   && text[at] != '}' && text[at] != ']'
                   && text[at] != ' ' && text[at] != '\n'
                   && text[at] != '\r' && text[at] != '\t')
            {
                step();
            }
        }
    }
};

} // namespace

Places
Places::of(std::string_view text)
{
    Places p;
    Walker w{text, 0, 1, 1, &p.places_};
    w.value("");
    return p;
}

Place
Places::at(std::string_view pointer) const
{
    std::string p(pointer);
    while (true)
    {
        if (auto it = places_.find(p); it != places_.end())
        {
            return it->second;
        }
        if (p.empty())
        {
            return Place{1, 1};
        }
        p.resize(p.rfind('/'));
    }
}

} // namespace sqgame
