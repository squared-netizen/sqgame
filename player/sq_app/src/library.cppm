// sqgame.player.library: the cartridges and saves the
// player keeps in its own storage (player-app.md,
// sections 1 and 6).
//
// Cartridges start in shared storage: Import copies a
// .sq into the app's own files, where the game reads it
// packaged, and Export copies one back out, byte for byte.
// Saves are cartridges too, one slot to a campaign, kept
// beside a small note of the game turn for the Load list.
// The crash log is a file here as well; Settings exports
// it.
export module sqgame.player.library;

import std;
import sqgame;

export namespace sqgame::player
{

/// Where the app keeps its files.
struct Paths
{
    /// the app's private files (Android's filesDir)
    std::filesystem::path root;

    [[nodiscard]] std::filesystem::path
    cartridges() const
    {
        return root / "cartridges";
    }

    [[nodiscard]] std::filesystem::path
    saves() const
    {
        return root / "saves";
    }

    /// sqdrive's journals while a save is mounted
    [[nodiscard]] std::filesystem::path
    journal() const
    {
        return root / "journal";
    }

    [[nodiscard]] std::filesystem::path
    crash() const
    {
        return root / "crash";
    }
};

/// A cartridge in the app's storage.
struct Installed
{
    std::filesystem::path path;
    Manifest manifest;
};

/// A save slot, for the Load list.
struct Slot
{
    std::string slot;
    std::string campaign;
    std::int64_t turn = 0;
    /// when it was last written, seconds since 1970
    std::int64_t written = 0;
    std::filesystem::path path;
    /// why it can't be loaded (empty: it can)
    std::string problem;
};

/// The cartridges a game is made from, opened.
struct Opened
{
    std::vector<Cartridge> cartridges;

    [[nodiscard]] std::vector<const Cartridge *>
    set() const
    {
        std::vector<const Cartridge *> out;
        for (const Cartridge &c : cartridges)
        {
            out.push_back(&c);
        }
        return out;
    }
};

/// The slot a campaign's game is saved in (ours: one
/// slot to a campaign while the campaign's own player
/// character is the only one, player-app.md section 6).
[[nodiscard]] std::string
slot_of(std::string_view campaign);

/// A game turn as the Load list shows it: "day 3, 08:15"
/// (a turn is a second; day 1 starts at turn 0).
[[nodiscard]] std::string
game_date(std::int64_t turn);

class Library
{
public:
    explicit Library(Paths paths);

    [[nodiscard]] const Paths &
    paths() const noexcept
    {
        return paths_;
    }

    /// Read the folders again.
    void
    scan();

    [[nodiscard]] const std::vector<Installed> &
    cartridges() const noexcept
    {
        return cartridges_;
    }

    /// Newest first.
    [[nodiscard]] const std::vector<Slot> &
    saves() const noexcept
    {
        return saves_;
    }

    [[nodiscard]] const Installed *
    find(std::string_view id) const;

    /// Copy the .sq at `from` in: a save into the saves,
    /// anything else into the cartridges, replacing one of
    /// the same id. Returns what it is ("campaign
    /// campaign.first-landing").
    std::expected<std::string, std::string>
    import_file(const std::filesystem::path &from);

    /// Copy the cartridge or save `id` out to `to`.
    std::expected<void, std::string>
    export_file(
        std::string_view id,
        const std::filesystem::path &to) const;

    /// Open what a game of `campaign` loads: the campaign
    /// and every installed cartridge it needs.
    std::expected<Opened, std::string>
    open_for(std::string_view campaign) const;

    [[nodiscard]] std::filesystem::path
    save_path(std::string_view slot) const;

    /// Note the turn a slot was saved at (the Load list's
    /// game date).
    void
    note_turn(std::string_view slot, std::int64_t turn)
        const;

private:
    Paths paths_;
    std::vector<Installed> cartridges_;
    std::vector<Slot> saves_;
};

} // namespace sqgame::player

namespace sqgame::player
{

namespace
{

/// A file's last write, as seconds since 1970.
std::int64_t
written_at(const std::filesystem::path &p)
{
    std::error_code ec;
    const auto t = std::filesystem::last_write_time(p, ec);
    if (ec)
    {
        return 0;
    }
    // libc++'s file clock has no clock_cast: its epoch
    // is found from both clocks' now.
    const auto sys
        = t - std::filesystem::file_time_type::clock::now()
          + std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(
               sys.time_since_epoch())
        .count();
}

std::filesystem::path
turn_note(const std::filesystem::path &save)
{
    auto p = save;
    p.replace_extension(".turn");
    return p;
}

} // namespace

std::string
slot_of(std::string_view campaign)
{
    return "save." + std::string(campaign);
}

std::string
game_date(std::int64_t turn)
{
    if (turn < 0)
    {
        turn = 0;
    }
    const std::int64_t day = turn / 86400 + 1;
    const std::int64_t in_day = turn % 86400;
    // To the second: a turn is one second, so a fight's
    // minutes show it moving (Jesse's play, 2026-12-24).
    return std::format(
        "day {}, {:02}:{:02}:{:02}",
        day,
        in_day / 3600,
        (in_day / 60) % 60,
        in_day % 60);
}

Library::Library(Paths paths)
    : paths_(std::move(paths))
{
}

void
Library::scan()
{
    cartridges_.clear();
    saves_.clear();
    std::error_code ec;
    for (const auto &dir :
         {paths_.cartridges(), paths_.saves()})
    {
        std::filesystem::create_directories(dir, ec);
    }
    std::vector<std::filesystem::path> files;
    for (const auto &e :
         std::filesystem::directory_iterator(
             paths_.cartridges(),
             ec))
    {
        if (e.path().extension() == ".sq")
        {
            files.push_back(e.path());
        }
    }
    std::ranges::sort(files);
    for (const auto &f : files)
    {
        auto c = Cartridge::open(f);
        if (c.has_value())
        {
            cartridges_.push_back({f, c->manifest()});
        }
    }
    std::vector<std::filesystem::path> slots;
    for (const auto &e :
         std::filesystem::directory_iterator(
             paths_.saves(),
             ec))
    {
        if (e.path().extension() == ".sq")
        {
            slots.push_back(e.path());
        }
    }
    std::vector<const Cartridge *> none;
    for (const auto &f : slots)
    {
        Slot s;
        s.path = f;
        s.slot = f.stem().string();
        s.written = written_at(f);
        auto c = Cartridge::open(f);
        if (!c.has_value())
        {
            s.problem = c.error();
        }
        else
        {
            for (const Requirement &r : c->manifest().needs)
            {
                const Installed *i = find(r.id);
                if (i != nullptr
                    && i->manifest.kind
                           == CartridgeKind::campaign)
                {
                    s.campaign = r.id;
                }
                if (i == nullptr && s.problem.empty())
                {
                    s.problem = "needs " + r.id + " "
                                + r.range
                                + ", which is not imported";
                }
            }
        }
        if (std::ifstream in(turn_note(f)); in)
        {
            in >> s.turn;
        }
        saves_.push_back(std::move(s));
    }
    std::ranges::sort(
        saves_,
        [](const Slot &a, const Slot &b)
        {
            if (a.written != b.written)
            {
                return a.written > b.written;
            }
            return a.slot < b.slot;
        });
}

const Installed *
Library::find(std::string_view id) const
{
    for (const Installed &i : cartridges_)
    {
        if (i.manifest.id == id)
        {
            return &i;
        }
    }
    return nullptr;
}

std::expected<std::string, std::string>
Library::import_file(const std::filesystem::path &from)
{
    auto c = Cartridge::open(from);
    if (!c.has_value())
    {
        return std::unexpected(
            from.filename().string()
            + " is not a cartridge sqgame can read: "
            + c.error());
    }
    const Manifest m = c->manifest();
    const bool save = m.kind == CartridgeKind::save;
    if (m.kind == CartridgeKind::share)
    {
        return std::unexpected(
            m.id
            + " is a share pack, which the player does "
              "not take");
    }
    const auto dir
        = save ? paths_.saves() : paths_.cartridges();
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    const auto to = dir / (m.id + ".sq");
    // Not over itself (an export read back in).
    if (std::filesystem::equivalent(from, to, ec))
    {
        return std::string(kind_name(m.kind)) + " " + m.id;
    }
    const auto temp = dir / (m.id + ".sq.importing");
    std::filesystem::remove(temp, ec);
    if (!std::filesystem::copy_file(from, temp, ec) || ec)
    {
        return std::unexpected(
            "could not copy " + from.string() + ": "
            + ec.message());
    }
    std::filesystem::rename(temp, to, ec);
    if (ec)
    {
        return std::unexpected(
            "could not put " + to.string()
            + " in place: " + ec.message());
    }
    if (save)
    {
        // An imported save keeps no turn note: the list
        // shows it as unknown until it is next written.
        std::filesystem::remove(turn_note(to), ec);
    }
    scan();
    return std::string(kind_name(m.kind)) + " " + m.id;
}

std::expected<void, std::string>
Library::export_file(
    std::string_view id,
    const std::filesystem::path &to) const
{
    std::filesystem::path from;
    if (const Installed *i = find(id))
    {
        from = i->path;
    }
    for (const Slot &s : saves_)
    {
        if (s.slot == id)
        {
            from = s.path;
        }
    }
    if (from.empty())
    {
        return std::unexpected(
            std::string(id) + " is not in the library");
    }
    std::error_code ec;
    std::filesystem::copy_file(
        from,
        to,
        std::filesystem::copy_options::overwrite_existing,
        ec);
    if (ec)
    {
        return std::unexpected(
            "could not write " + to.string() + ": "
            + ec.message());
    }
    return {};
}

std::expected<Opened, std::string>
Library::open_for(std::string_view campaign) const
{
    const Installed *c = find(campaign);
    if (c == nullptr)
    {
        return std::unexpected(
            std::string(campaign) + " is not imported");
    }
    Opened out;
    std::vector<std::string> wanted{std::string(campaign)};
    std::set<std::string> seen;
    // The campaign, then what it needs, then what those
    // need (a universe needs nothing in Sprint 4).
    for (std::size_t i = 0; i < wanted.size(); ++i)
    {
        const std::string id = wanted[i];
        if (!seen.insert(id).second)
        {
            continue;
        }
        const Installed *at = find(id);
        if (at == nullptr)
        {
            return std::unexpected(
                std::string(campaign) + " needs " + id
                + ", which is not imported");
        }
        auto opened = Cartridge::open(at->path);
        if (!opened.has_value())
        {
            return std::unexpected(opened.error());
        }
        for (const Requirement &r :
             opened->manifest().needs)
        {
            wanted.push_back(r.id);
        }
        out.cartridges.push_back(std::move(*opened));
    }
    return out;
}

std::filesystem::path
Library::save_path(std::string_view slot) const
{
    return paths_.saves() / (std::string(slot) + ".sq");
}

void
Library::note_turn(std::string_view slot, std::int64_t turn)
    const
{
    std::ofstream out(turn_note(save_path(slot)));
    out << turn << '\n';
}

} // namespace sqgame::player
