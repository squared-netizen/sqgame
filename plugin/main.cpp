// sqgame: the sqgame plugin's program (sqgame-plugin.md), an SDK tool
// (squared's docs/developer/sdk-tools.md): `sqgame describe` prints what
// it offers, `sqgame call` reads one request on stdin and prints its
// response, and `sqgame manifest` prints the plugin cartridge's manifest
// (what `sqmake plugin` writes into plugins/plugin.sqgame/).

import std;
import sq.data;
import sqgame.plugin_tool;

namespace
{

int
print(const sq::data::JsonValue &value)
{
    sq::data::JsonWriteOptions options;
    options.pretty = true;
    options.newline_at_end = true;
    const auto written = sq::data::write_json(value, options);
    if (!written.has_value())
    {
        std::println(std::cerr, "sqgame: the answer could not be written");
        return 1;
    }
    std::print("{}", *written);
    return 0;
}

} // namespace

int
main(int argc, char **argv)
{
    const std::string_view verb = argc > 1 ? argv[1] : "";
    if (verb == "describe")
    {
        return print(sqgame::plugin_tool::describe());
    }
    if (verb == "manifest")
    {
        return print(sqgame::plugin_tool::manifest());
    }
    if (verb == "call")
    {
        const std::string text{std::istreambuf_iterator<char>(std::cin), {}};
        auto request = sq::data::parse_json(text);
        if (!request.has_value())
        {
            print(sq::data::JsonValue(sq::data::JsonValue::Object{
                {"sq", sq::data::JsonValue(std::uint64_t{1})},
                {"ok", sq::data::JsonValue(false)},
                {"error",
                 sq::data::JsonValue(sq::data::JsonValue::Object{
                     {"code", sq::data::JsonValue(std::string("bad_request"))},
                     {"message", sq::data::JsonValue(std::string("the request is not JSON"))}})}}));
            return 2;
        }
        const sq::data::JsonValue response = sqgame::plugin_tool::handle(*request);
        const sq::data::JsonValue *ok = response.find("ok");
        const int printed = print(response);
        return printed != 0 ? printed : (ok != nullptr && ok->boolean_if() != nullptr && *ok->boolean_if() ? 0 : 1);
    }
    std::println(std::cerr, "usage: sqgame describe | sqgame call (a request on stdin) | sqgame manifest");
    return 2;
}
