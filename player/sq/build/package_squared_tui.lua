-- sq/build/package_squared_tui.lua: sq.tui (squared's package.squared-tui)
-- in this app's build, for the debug console (player-ui-on-squared.md).
-- sqgame's own file, not the package's generated one: it takes sq.tui's
-- sources from the squared this build uses (app.squared: $SQUARED or the
-- clone beside sqgame, build.lua), where the package sits beside squared's
-- core, rather than a copy in this repository. The template's build includes
-- every sq/build/package_*.lua and adds what each returns.
local root = app and app.squared
if not root then
  error("build.lua: the debug console needs sq.tui, squared's package beside its core: " ..
        "clone squared beside sqgame (~/squared), or set SQUARED", 0)
end
local dir = root .. "/../../../package.squared-tui/tree/sq_pkg/squared_tui"
local srcs = {}
for _, f in ipairs(glob(dir .. "/*.cppm")) do srcs[#srcs + 1] = f end
for _, f in ipairs(glob(dir .. "/src/*.cpp")) do srcs[#srcs + 1] = f end
if #srcs == 0 then
  error("build.lua: no sq.tui in " .. dir .. " (git pull in your squared clone)", 0)
end
return {id = "package.squared-tui", srcs = srcs}
