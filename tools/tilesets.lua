#!/usr/bin/env lua5.4
-- tools/tilesets.lua: refresh the Ulti tilesets in sqgame's assets from a
-- checkout of CDDA-Tilesets (https://github.com/I-am-Erk/CDDA-Tilesets).
--
--   git clone --depth 1 https://github.com/I-am-Erk/CDDA-Tilesets
--   lua5.4 tools/tilesets.lua CDDA-Tilesets
--
-- Each tileset is composed with tools/compose.lua and the flags
-- CDDA-Tilesets' own release workflow uses, into
-- cartridge/tree/sq_app/assets/sqgame/tilesets/<name>/, with the files the
-- game reads beside the sheets (tileset.txt, layering.json, fallback.png
-- and any README.md). A tileset's folder is emptied first, so a sheet
-- upstream dropped goes too. SOURCE records the commit it came from.
-- Run from the repo's root.

local here = arg[0]:match("^(.*)/[^/]*$") or "."
local TILESETS = {
  { name = "UltimateCataclysm", flags = "--use-all --obsolete-fillers" },
  { name = "Ultica_iso", flags = "--use-all --obsolete-fillers" },
  { name = "Chibi_Ultica", flags = "--use-all" },
}
local DEST = "cartridge/tree/sq_app/assets/sqgame/tilesets"
local EXTRAS = { "tileset.txt", "layering.json", "fallback.png", "README.md" }

local function q(s) return "'" .. s:gsub("'", "'\\''") .. "'" end
local function run(cmd)
  local ok = os.execute(cmd)
  if not ok then
    io.stderr:write("failed: ", cmd, "\n")
    os.exit(1)
  end
end

local upstream = (arg[1] or ""):gsub("/+$", "")
if upstream == "" then
  io.stderr:write("usage: lua5.4 tools/tilesets.lua CDDA_TILESETS_DIR\n")
  os.exit(1)
end

local p = io.popen("git -C " .. q(upstream) .. " rev-parse HEAD 2>/dev/null")
local commit = (p:read("a") or ""):match("%x+")
p:close()

for _, t in ipairs(TILESETS) do
  local src = upstream .. "/gfx/" .. t.name
  local out = DEST .. "/" .. t.name
  print("composing " .. t.name)
  run("mkdir -p " .. q(out) .. " && find " .. q(out) .. " -mindepth 1 -maxdepth 1 -type f -delete")
  run("lua5.4 " .. q(here .. "/compose.lua") .. " " .. t.flags .. " " .. q(src) .. " " .. q(out))
  for _, f in ipairs(EXTRAS) do
    -- cp -L: Chibi_Ultica's layering.json is a link into UltimateCataclysm.
    run("[ ! -e " .. q(src .. "/" .. f) .. " ] || cp -L " .. q(src .. "/" .. f) .. " " .. q(out .. "/" .. f))
  end
end

local f = assert(io.open(DEST .. "/SOURCE", "w"))
f:write("https://github.com/I-am-Erk/CDDA-Tilesets\n", commit or "unknown commit", "\n")
f:close()
