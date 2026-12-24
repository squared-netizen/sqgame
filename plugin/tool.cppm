// sqgame.plugin_tool: the sqgame plugin's program, `sqgame`, as a library
// (sqgame-plugin.md): what sqIDE calls through squared's sq.tool. A request
// in, a response out, both JSON (squared's docs/developer/sdk-tools.md), so
// the tests call it in process and the program (plugin/main.cpp) is a thin
// layer over it.
//
// Its commands: run and run.here answer `play` with the start file's
// contents (test-play.md, section 3), after packing the workspace's
// cartridge folders (decision 77); stop and log answer `play` too;
// validate loads the workspace's universe and campaign headless and lists
// every problem; health says what Run would miss. The game's own commands
// are declared with "runs_in": "play" and never reach this program: sqIDE
// sends them over its editor link.

export module sqgame.plugin_tool;

import std;
import sq.data;

export namespace sqgame::plugin_tool
{

/// The program's version: the sqgame package's.
inline constexpr std::string_view version = "0.1.0";

/// One request (`call`'s JSON), its response (JSON).
[[nodiscard]] sq::data::JsonValue
handle(const sq::data::JsonValue &request);

/// What `sqgame describe` prints.
[[nodiscard]] sq::data::JsonValue
describe();

/// The plugin cartridge's manifest: its program, its game
/// library, and what it declares (the tool's commands, the
/// game's commands from the debug registry, its settings).
/// plugins/plugin.sqgame/SQ-INF/manifest.json is this,
/// written by `sqmake plugin`.
[[nodiscard]] sq::data::JsonValue
manifest();

/// A campaign folder found in `workspace`: its folder and id.
struct Found
{
    std::filesystem::path folder;
    std::string id;
    std::string kind;
    std::vector<std::string> needs;
};

/// Every cartridge folder in `workspace` (an SQ-INF/manifest.json),
/// build output, .git and plugins/ left out, by id.
[[nodiscard]] std::vector<Found>
cartridges_in(const std::filesystem::path &workspace);

} // namespace sqgame::plugin_tool
