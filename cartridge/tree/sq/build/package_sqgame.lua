-- sq/build/package_sqgame.lua: package.sqgame's part of the build, for
-- sqmake. GENERATED: package.sqgame owns this file and replaces it on update.
--
-- The template's build (sq/build/template.lua) includes every
-- sq/build/package_*.lua, after the kits', and adds what each returns.
return {
  id = "package.sqgame",
  srcs = {"sq_pkg/sqgame/sqgame.cppm"},
}
