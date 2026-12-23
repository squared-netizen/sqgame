// sqgame.ids: record ids (docs/specs/data-format.md,
// section 4).
//
// An id is squared's (sq.declare): 1 to 64 of a-z, 0-9,
// '.', '-' and '_', starting with a letter or a digit. A
// record's full id is <cartridge id>:<id>; ':' cannot
// appear in an id, so the split is never ambiguous.

export module sqgame.ids;

import std;
import sq.declare;

export namespace sqgame
{

/// An id as records and cartridges take one.
[[nodiscard]] bool
valid_id(std::string_view id) noexcept
{
    return sq::declare::valid_id(id);
}

/// A full id's two parts.
struct FullId
{
    std::string_view cartridge;
    std::string_view id;
};

/// `text` split at its ':', or nothing when it has none.
[[nodiscard]] std::optional<FullId>
split_full_id(std::string_view text) noexcept
{
    const std::size_t colon = text.find(':');
    if (colon == std::string_view::npos)
    {
        return std::nullopt;
    }
    return FullId{
        text.substr(0, colon),
        text.substr(colon + 1)};
}

/// <cartridge>:<id>.
[[nodiscard]] std::string
full_id(std::string_view cartridge, std::string_view id)
{
    std::string out;
    out.reserve(cartridge.size() + 1 + id.size());
    out += cartridge;
    out += ':';
    out += id;
    return out;
}

} // namespace sqgame
