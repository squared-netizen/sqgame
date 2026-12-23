#!/usr/bin/env lua5.4
-- tools/dev_tiles.lua: make the debug player's art, dev/tiles/ultica/, from
-- the UltimateCataclysm sources in CDDA-Tilesets. Development builds only:
-- the art is CC BY-SA 3.0 and is never committed to sqgame (MIT).
--
--   lua5.4 tools/dev_tiles.lua              fetch the sources, then make it
--   lua5.4 tools/dev_tiles.lua CDDA_DIR     make it from a CDDA-Tilesets
--                                           checkout already on this device
--
-- Run it from the sqgame repo's root. With no CDDA_DIR it fetches the one
-- commit below, gfx/UltimateCataclysm only (about 115 MB on disk), into
-- build/cdda-tilesets/ with git, and reuses that checkout the next time.
-- It reads dev/cdda-map.json, which names for each of sqgame's records the
-- CDDA tile id that draws it, and writes dev/tiles/ultica/: tileset.json,
-- page-N.png and LICENSE-CC-BY-SA, in sqgame's format
-- (docs/specs/tileset.md). Only the sprites the map names are packed.
--
-- The sources are loose PNGs in folders named pngs_<sheet>_<w>x<h>/, with
-- JSON entries beside them ({ "id", "fg", "bg", "multitile",
-- "additional_tiles" }); a PNG with no entry is a tile of its own name.
-- tile_info.json gives each sheet's offset. A `bg` sprite is drawn under
-- its `fg` into one image; a weighted `fg` list becomes `variants`; a
-- multitile becomes `masks`, its sixteen images (section 4 of the spec).
--
-- Exit status: 0, or 1 on an error (said on stderr).

local here = arg[0]:match("^(.*)/[^/]*$") or "."
package.path = here .. "/lib/?.lua;" .. package.path
local json = require("json")
local png = require("png")

local SOURCE = "https://github.com/I-am-Erk/CDDA-Tilesets"
local COMMIT = "967a92b08518d0ff6ca5ee1d474b87929e2c6b40"
local TILESET = "gfx/UltimateCataclysm"
local FETCHED = "build/cdda-tilesets"
local MAP = "dev/cdda-map.json"
local OUT = "dev/tiles/ultica"
local ID = "ultica"

local function die(...)
  io.stderr:write("dev_tiles: ", string.format(...), "\n")
  os.exit(1)
end

local function say(...)
  io.stderr:write("dev_tiles: ", string.format(...), "\n")
end

local function q(s) return "'" .. s:gsub("'", "'\\''") .. "'" end

local function run(cmd)
  local ok = os.execute(cmd)
  if not ok then die("failed: %s", cmd) end
end

local function read(path)
  local f = io.open(path, "rb")
  if not f then die("can't read %s", path) end
  local s = f:read("a")
  f:close()
  return s
end

local function write(path, s)
  local f = io.open(path, "wb")
  if not f then die("can't write %s", path) end
  f:write(s)
  f:close()
end

local function exists(path)
  local f = io.open(path, "rb")
  if f then f:close() return true end
  return false
end

-- The sources --------------------------------------------------------------

local root = arg[1]
if not root then
  root = FETCHED
  if not exists(root .. "/" .. TILESET .. "/tile_info.json") then
    say("fetching %s at %s (%s only) into %s", SOURCE, COMMIT:sub(1, 8), TILESET, root)
    run("rm -rf " .. q(root))
    run("git init -q " .. q(root))
    run("git -C " .. q(root) .. " remote add origin " .. q(SOURCE))
    run("git -C " .. q(root) .. " sparse-checkout set " .. q(TILESET))
    run("git -C " .. q(root) .. " fetch -q --depth 1 --filter=blob:none origin " .. COMMIT)
    run("git -C " .. q(root) .. " checkout -q FETCH_HEAD")
  end
end
local dir = root .. "/" .. TILESET
if not exists(dir .. "/tile_info.json") then
  die("no %s/tile_info.json: CDDA_DIR is a CDDA-Tilesets checkout", TILESET)
end

-- tile_info.json: the cell size, then one object per sheet, by file name.
local info = json.decode(read(dir .. "/tile_info.json"))
local cell = json.get(info[1], "width")
local sheet_offset = {}
for i = 2, #info do
  for _, name in ipairs(json.keys(info[i])) do
    local s = json.get(info[i], name)
    sheet_offset[name:gsub("%.png$", "")] = {
      json.get(s, "sprite_offset_x") or 0, json.get(s, "sprite_offset_y") or 0,
    }
  end
end

-- Every PNG and every JSON entry under pngs_*/.
local listing = io.popen("cd " .. q(dir) .. " && find pngs_* -type f \\( -name '*.png' -o -name '*.json' \\) | LC_ALL=C sort")
local pngs, entries = {}, {}   -- sprite name -> path; tile id -> {entry, folder}
for path in listing:lines() do
  local folder = path:match("^([^/]+)/")
  local stem, ext = path:match("([^/]+)%.(%a+)$")
  if ext == "png" then
    pngs[folder .. "/" .. stem] = pngs[folder .. "/" .. stem] or path
    if not pngs[stem] then pngs[stem] = path end
  else
    local ok, doc = pcall(json.decode, read(dir .. "/" .. path))
    if not ok then die("%s: %s", path, doc) end
    local list = json.is_object(doc) and { doc } or doc
    for _, e in ipairs(list) do
      local ids = json.get(e, "id")
      if type(ids) ~= "table" then ids = { ids } end
      for _, tid in ipairs(ids) do
        if entries[tid] == nil then entries[tid] = { entry = e, folder = folder } end
      end
    end
  end
end
listing:close()

-- A sheet's name from its folder: pngs_tall_32x64 -> tall.
local function sheet_of(folder)
  return folder:match("^pngs_(.-)_%d+x%d+$") or die("folder %s names no sheet", folder)
end

-- Images -------------------------------------------------------------------

local decoded = {}
local function sprite_image(name, folder)
  local path = pngs[folder .. "/" .. name] or pngs[name]
  if not path then return nil end
  if not decoded[path] then
    local img, err = png.decode(read(dir .. "/" .. path))
    if not img then die("%s: %s", path, err) end
    local off = sheet_offset[sheet_of(path:match("^([^/]+)/"))] or { 0, 0 }
    decoded[path] = { w = img.width, h = img.height, rgba = img.rgba, ox = off[1], oy = off[2] }
  end
  return decoded[path]
end

-- fg over bg: straight alpha, "over", when both are the same size.
local function over(fg, bg)
  if not bg or bg.w ~= fg.w or bg.h ~= fg.h then return fg end
  local out = {}
  for p = 0, fg.w * fg.h - 1 do
    local fr, fgc, fb, fa = fg.rgba:byte(p * 4 + 1, p * 4 + 4)
    local br, bgc, bb, ba = bg.rgba:byte(p * 4 + 1, p * 4 + 4)
    if fa == 255 or ba == 0 then
      out[#out + 1] = string.char(fr, fgc, fb, fa)
    elseif fa == 0 then
      out[#out + 1] = string.char(br, bgc, bb, ba)
    else
      local a = fa + ba * (255 - fa) // 255
      local function mix(f, b) return (f * fa + b * ba * (255 - fa) // 255) // math.max(1, a) end
      out[#out + 1] = string.char(mix(fr, br), mix(fgc, bgc), mix(fb, bb), a)
    end
  end
  return { w = fg.w, h = fg.h, rgba = table.concat(out), ox = fg.ox, oy = fg.oy }
end

-- Packing: shelves across a page 512 wide, pages at most 2048 tall, each
-- sprite with PAD pixels of its own edge around it.
local PAD, WIDTH, SIDE = 2, 512, 2048
local placed, packed = {}, {}
local page, cx, cy, shelf = 0, 0, 0, 0

local function place(img)
  local w, h = img.w + 2 * PAD, img.h + 2 * PAD
  if cx + w > WIDTH then cx, cy, shelf = 0, cy + shelf, 0 end
  if cy + h > SIDE then page, cx, cy, shelf = page + 1, 0, 0, 0 end
  local at = { page = page, x = cx + PAD, y = cy + PAD, img = img }
  placed[#placed + 1] = at
  cx = cx + w
  shelf = math.max(shelf, h)
  return at
end

-- The packed image of sprite fg over sprite bg: its [page, x, y, w, h] and
-- its pixels.
local function image(folder, fg, bg)
  local key = folder .. "/" .. fg .. "/" .. tostring(bg)
  if not packed[key] then
    local img = sprite_image(fg, folder) or die("no sprite %s (in %s)", fg, folder)
    if bg then img = over(img, sprite_image(bg, folder) or die("no sprite %s", bg)) end
    packed[key] = { at = place(img), img = img }
  end
  local r = packed[key]
  return json.array({ r.at.page, r.at.x, r.at.y, r.img.w, r.img.h }), r.img
end

-- An fg or bg value: a name, "" (none), a list of names, or a list of
-- { weight, sprite }. Its first sprite's name, or nil.
local function first(v)
  if v == nil or v == "" then return nil end
  if type(v) == "string" then return v end
  local e = v[1]
  if e == nil then return nil end
  if type(e) == "string" then return e ~= "" and e or nil end
  if json.is_object(e) then return first(json.get(e, "sprite")) end
  return first(e)
end

-- Joins --------------------------------------------------------------------

-- sqgame's mask: N 1, E 2, S 4, W 8. A multitile's forms are named for
-- where the piece sits in a shape, and their lists run in the order their
-- sprites are named (t_concrete_wall.json: corner_nw, corner_ne,
-- corner_se, corner_sw). A piece joins toward the rest of its shape:
-- the north end of a line joins south, a box's north-west corner joins
-- east and south, the T on a box's north side joins east, south and west.
local N, E, S, W = 1, 2, 4, 8
local FORMS = {
  { "center", { N | E | S | W } },
  { "unconnected", { 0 } },
  { "end_piece", { S, W, N, E } },                         -- n, e, s, w
  { "edge", { N | S, E | W } },                             -- ns, ew
  { "corner", { E | S, S | W, N | W, N | E } },             -- nw, ne, se, sw
  { "t_connection", { E | S | W, N | S | W, N | E | W, N | E | S } }, -- n, e, s, w
}

-- For a multitile entry: mask -> { fg, bg } (names).
local function joins(e, folder)
  local by_mask = {}
  local default_bg = first(json.get(e, "bg"))
  for _, a in ipairs(json.get(e, "additional_tiles") or {}) do
    local form = json.get(a, "id")
    for _, f in ipairs(FORMS) do
      if f[1] == form then
        local fg = json.get(a, "fg")
        local list = (type(fg) == "table" and not json.is_object(fg)) and fg or { fg }
        for i, mask in ipairs(f[2]) do
          local pick = list[i] or list[1]
          local name = first(json.is_object(pick) and json.get(pick, "sprite") or pick)
          if name then by_mask[mask] = { name, first(json.get(a, "bg")) or default_bg } end
        end
      end
    end
  end
  return by_mask
end

-- The tileset --------------------------------------------------------------

local map = json.decode(read(MAP))
local sprites = json.array()
local missing = {}
for _, target in ipairs(json.keys(map)) do
  if target:sub(1, 2) ~= "//" then
    local tid = json.get(map, target)
    local found = entries[tid]
    local e, folder
    if found then
      e, folder = found.entry, found.folder
    elseif pngs[tid] then
      -- A PNG with no entry is a tile of its own name.
      folder = pngs[tid]:match("^([^/]+)/")
      e = json.object()
      json.set(e, "fg", tid)
    end
    local fg = e and first(json.get(e, "fg"))
    if not fg then
      missing[#missing + 1] = tid
    else
      local bg = first(json.get(e, "bg"))
      local s = json.object()
      json.set(s, "id", tid)
      json.set(s, "for", json.array({ target }))
      local im, img = image(folder, fg, bg)
      json.set(s, "image", im)
      local list = json.get(e, "fg")
      if type(list) == "table" and #list > 1 and json.is_object(list[1]) then
        local vs = json.array()
        for _, v in ipairs(list) do
          local o = json.object()
          json.set(o, "weight", json.get(v, "weight") or 1)
          json.set(o, "image", (image(folder, first(json.get(v, "sprite")), bg)))
          vs[#vs + 1] = o
        end
        json.set(s, "variants", vs)
      end
      if json.get(e, "multitile") and json.get(e, "additional_tiles") then
        local by_mask = joins(e, folder)
        local masks = json.array()
        for mask = 0, 15 do
          local j = by_mask[mask] or by_mask[0]
          masks[#masks + 1] = j and (image(folder, j[1], j[2])) or im
        end
        json.set(s, "masks", masks)
      end
      if img.ox ~= 0 or img.oy ~= 0 then
        json.set(s, "offset", json.array({ img.ox, img.oy }))
      end
      sprites[#sprites + 1] = s
    end
  end
end
if #missing > 0 then
  say("not in the tileset: %s", table.concat(missing, ", "))
end

-- Pages ----------------------------------------------------------------------

run("mkdir -p " .. q(OUT))
run("rm -f " .. q(OUT) .. "/page-*.png")
local page_names = json.array()
for p = 0, page do
  local h = 1
  for _, at in ipairs(placed) do
    if at.page == p then h = math.max(h, at.y + at.img.h + PAD) end
  end
  local buf = {}
  for i = 1, WIDTH * h do buf[i] = "\0\0\0\0" end
  for _, at in ipairs(placed) do
    if at.page == p then
      local img = at.img
      for y = -PAD, img.h - 1 + PAD do
        local sy = math.min(math.max(y, 0), img.h - 1)
        for x = -PAD, img.w - 1 + PAD do
          local sx = math.min(math.max(x, 0), img.w - 1)
          local i = (sy * img.w + sx) * 4
          buf[(at.y + y) * WIDTH + (at.x + x) + 1] = img.rgba:sub(i + 1, i + 4)
        end
      end
    end
  end
  local name = ("page-%d.png"):format(p)
  write(OUT .. "/" .. name, png.encode({ width = WIDTH, height = h, rgba = table.concat(buf) }, 4))
  page_names[#page_names + 1] = name
end

local ts = json.object()
json.set(ts, "kind", "tileset")
json.set(ts, "id", ID)
json.set(ts, "version", 1)
json.set(ts, "cell", cell)
json.set(ts, "pages", page_names)
json.set(ts, "sprites", sprites)
write(OUT .. "/tileset.json", json.encode(ts, 2) .. "\n")
write(OUT .. "/LICENSE-CC-BY-SA", table.concat({
  "These sprites are from CDDA-Tilesets (" .. SOURCE .. "),",
  "UltimateCataclysm at commit " .. COMMIT .. ",",
  "by its contributors, under CC BY-SA 3.0",
  "(https://creativecommons.org/licenses/by-sa/3.0/). Repacked by sqgame's",
  "tools/dev_tiles.lua (fg drawn over bg, packed onto pages); no sprite is",
  "redrawn. For development builds only: they are never committed to sqgame,",
  "and a release build refuses any folder holding this file.",
  "",
}, "\n"))
say("%d sprites on %d page(s) in %s", #sprites, page + 1, OUT)
