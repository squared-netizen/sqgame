#!/usr/bin/env lua5.4
-- tools/cdda_tileset.lua: turn a CDDA tileset into sqgame's tileset format
-- (docs/specs/tileset.md), for development builds only.
--
--   lua5.4 tools/cdda_tileset.lua CDDA_DIR MAP_JSON OUT_DIR [ID]
--
-- CDDA_DIR holds tile_config.json and its sheets (dev/tilesets/<name>/).
-- MAP_JSON names, for each of sqgame's records, the CDDA tile that draws
-- it: { "terrain:universe.colony:floor.concrete": "t_floor", ... }.
-- OUT_DIR gets tileset.json and page-N.png: only the sprites the map names,
-- each with 2 pixels of its own edge around it, on pages of at most
-- 2048 by 2048 (CDDA's own sheets run to 14,272 pixels tall).
--
-- A CDDA multitile (walls, floors) becomes `masks`: sixteen images, one
-- per N/E/S/W join, picked as CDDA's get_rotation_and_subtile picks them,
-- so the renderer never turns a sprite. Weighted `fg` lists become
-- `variants`. A `bg` sprite is drawn under its `fg` into one image.
--
-- The output is CC BY-SA 3.0, as its source is: the tileset record it
-- belongs to is marked debug_only, and no release build may carry it.
--
-- Exit status: 0, or 1 on an error (said on stderr).

local here = arg[0]:match("^(.*)/[^/]*$") or "."
package.path = here .. "/lib/?.lua;" .. package.path
local json = require("json")
local png = require("png")

local function die(...)
  io.stderr:write("cdda_tileset: ", string.format(...), "\n")
  os.exit(1)
end

local src, map_path, out, id = arg[1], arg[2], arg[3], arg[4]
if not (src and map_path and out) then
  die("usage: lua5.4 tools/cdda_tileset.lua CDDA_DIR MAP_JSON OUT_DIR [ID]")
end
id = id or "dev"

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

local config = json.decode(read(src .. "/tile_config.json"))
local map = json.decode(read(map_path))

local info = json.get(config, "tile_info")[1]
local base_w, base_h = json.get(info, "width"), json.get(info, "height")

-- Sheets and their sprite numbers ------------------------------------------

local sheets = {}
local tiles = {}  -- CDDA id -> { entry, sheet }
local first = 0
for _, s in ipairs(json.get(config, "tiles-new")) do
  local file = json.get(s, "file")
  local bytes = read(src .. "/" .. file):sub(1, 32)
  local w, h = (">I4I4"):unpack(bytes, 17)
  local sw = json.get(s, "sprite_width") or base_w
  local sh = json.get(s, "sprite_height") or base_h
  local cols = w // sw
  local count = cols * (h // sh)
  local sheet = {
    file = file, sw = sw, sh = sh, cols = cols, first = first, count = count,
    ox = json.get(s, "sprite_offset_x") or 0, oy = json.get(s, "sprite_offset_y") or 0,
  }
  sheets[#sheets + 1] = sheet
  first = first + count
  for _, t in ipairs(json.get(s, "tiles") or {}) do
    local ids = json.get(t, "id")
    if type(ids) ~= "table" or json.is_object(ids) then ids = { ids } end
    for _, tid in ipairs(ids) do
      if tiles[tid] == nil then tiles[tid] = { entry = t, sheet = sheet } end
    end
  end
end

local function sheet_of(n)
  for _, s in ipairs(sheets) do
    if n >= s.first and n < s.first + s.count then return s end
  end
  die("sprite %d is on no sheet", n)
end

-- Pixels ------------------------------------------------------------------

local decoded = {}
local function pixels(sheet)
  if not decoded[sheet.file] then
    io.stderr:write("cdda_tileset: decoding ", sheet.file, "\n")
    local img, err = png.decode(read(src .. "/" .. sheet.file))
    if not img then die("%s: %s", sheet.file, err) end
    decoded[sheet.file] = img
  end
  return decoded[sheet.file]
end

-- A sprite's pixels: { w, h, rgba (rows), ox, oy }.
local function sprite(n)
  local s = sheet_of(n)
  local img = pixels(s)
  local i = n - s.first
  local x0, y0 = (i % s.cols) * s.sw, (i // s.cols) * s.sh
  local rows = {}
  for y = 0, s.sh - 1 do
    local at = ((y0 + y) * img.width + x0) * 4
    rows[#rows + 1] = img.rgba:sub(at + 1, at + s.sw * 4)
  end
  return { w = s.sw, h = s.sh, rgba = table.concat(rows), ox = s.ox, oy = s.oy }
end

-- fg over bg, when both are the same size.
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

-- Packing -----------------------------------------------------------------

local PAD, SIDE = 2, 2048
local pages = {}      -- each: { w, h, rows = {[y] = {strings}} } built at the end
local placed = {}     -- list of { page, x, y, img }
local page, cx, cy, shelf = 0, 0, 0, 0
local width = 512
local key_of = {}     -- sprite number .. bg -> image record

local function place(img)
  local w, h = img.w + 2 * PAD, img.h + 2 * PAD
  if cx + w > width then cx, cy, shelf = 0, cy + shelf, 0 end
  if cy + h > SIDE then page, cx, cy, shelf = page + 1, 0, 0, 0 end
  local at = { page = page, x = cx + PAD, y = cy + PAD, img = img }
  placed[#placed + 1] = at
  cx = cx + w
  shelf = math.max(shelf, h)
  return at
end

local function image(fg, bg)
  local key = tostring(fg) .. "/" .. tostring(bg)
  if not key_of[key] then
    local img = sprite(fg)
    if bg then img = over(img, sprite(bg)) end
    local at = place(img)
    key_of[key] = { at = at, img = img }
  end
  local r = key_of[key]
  return json.array({ r.at.page, r.at.x, r.at.y, r.img.w, r.img.h }), r.img
end

-- The first sprite number of an fg or bg value (a number, a list of
-- numbers, or a list of { weight, sprite }).
local function first_of(v)
  if v == nil then return nil end
  if type(v) == "number" then return v end
  local e = v[1]
  if type(e) == "number" then return e end
  if json.is_object(e) then return json.get(e, "sprite") end
  return nil
end

-- CDDA's join bits: south 1, east 2, west 4, north 8. sqgame's: N 1, E 2,
-- S 4, W 8. CDDA's get_rotation_and_subtile, by its val.
local CDDA = {
  [0] = { "unconnected", 0 }, [15] = { "center", 0 },
  [8] = { "end_piece", 2 }, [4] = { "end_piece", 3 }, [2] = { "end_piece", 1 }, [1] = { "end_piece", 0 },
  [9] = { "edge", 0 }, [6] = { "edge", 1 },
  [12] = { "corner", 2 }, [10] = { "corner", 1 }, [3] = { "corner", 0 }, [5] = { "corner", 3 },
  [14] = { "t_connection", 2 }, [11] = { "t_connection", 1 }, [7] = { "t_connection", 0 },
  [13] = { "t_connection", 3 },
}

local function cdda_val(mask)
  local v = 0
  if mask & 1 ~= 0 then v = v | 8 end  -- N
  if mask & 2 ~= 0 then v = v | 2 end  -- E
  if mask & 4 ~= 0 then v = v | 1 end  -- S
  if mask & 8 ~= 0 then v = v | 4 end  -- W
  return v
end

-- The tileset ---------------------------------------------------------------

local sprites = json.array()
local missing = {}
for _, target in ipairs(json.keys(map)) do
  local tid = json.get(map, target)
  local t = tiles[tid]
  if target:sub(1, 2) == "//" then
    -- a comment
  elseif not t then
    missing[#missing + 1] = tid
  else
    local e = t.entry
    local s = json.object()
    json.set(s, "id", tid)
    json.set(s, "for", json.array({ target }))
    local fg, bg = json.get(e, "fg"), first_of(json.get(e, "bg"))
    local still = first_of(fg)
    local img
    if still then
      local im
      im, img = image(still, bg)
      json.set(s, "image", im)
    end
    -- Weighted variants.
    if type(fg) == "table" and #fg > 1 and json.is_object(fg[1]) then
      local vs = json.array()
      for _, v in ipairs(fg) do
        local o = json.object()
        json.set(o, "weight", json.get(v, "weight") or 1)
        json.set(o, "image", (image(json.get(v, "sprite"), bg)))
        vs[#vs + 1] = o
      end
      json.set(s, "variants", vs)
    end
    -- Joins.
    local extra = json.get(e, "additional_tiles")
    if json.get(e, "multitile") and extra then
      local forms = {}
      for _, a in ipairs(extra) do forms[json.get(a, "id")] = a end
      local masks = json.array()
      for mask = 0, 15 do
        local form, turn = table.unpack(CDDA[cdda_val(mask)])
        local a = forms[form] or forms.unconnected
        local n
        if a then
          local f = json.get(a, "fg")
          if type(f) == "number" then
            n = f
          elseif type(f) == "table" then
            local pick = f[turn + 1] or f[1]
            n = type(pick) == "number" and pick or json.get(pick, "sprite")
          end
        end
        n = n or still
        masks[#masks + 1] = (image(n, first_of(a and json.get(a, "bg")) or bg))
      end
      json.set(s, "masks", masks)
    end
    if img and (img.ox ~= 0 or img.oy ~= 0) then
      json.set(s, "offset", json.array({ img.ox, img.oy }))
    end
    if still then sprites[#sprites + 1] = s else missing[#missing + 1] = tid end
  end
end
if #missing > 0 then
  io.stderr:write("cdda_tileset: not in the tileset: ", table.concat(missing, ", "), "\n")
end

-- Pages: each sprite with its edge repeated PAD pixels around it.
os.execute("mkdir -p '" .. out:gsub("'", "'\\''") .. "'")
local page_names = json.array()
for p = 0, page do
  local w, h = width, 0
  for _, at in ipairs(placed) do
    if at.page == p then h = math.max(h, at.y + at.img.h + PAD) end
  end
  h = math.max(h, 1)
  local buf = {}
  for i = 1, w * h do buf[i] = "\0\0\0\0" end
  for _, at in ipairs(placed) do
    if at.page == p then
      local img = at.img
      for y = -PAD, img.h - 1 + PAD do
        local sy = math.min(math.max(y, 0), img.h - 1)
        for x = -PAD, img.w - 1 + PAD do
          local sx = math.min(math.max(x, 0), img.w - 1)
          local i = (sy * img.w + sx) * 4
          buf[(at.y + y) * w + (at.x + x) + 1] = img.rgba:sub(i + 1, i + 4)
        end
      end
    end
  end
  local name = ("page-%d.png"):format(p)
  write(out .. "/" .. name, png.encode({ width = w, height = h, rgba = table.concat(buf) }, 4))
  page_names[#page_names + 1] = name
end

local ts = json.object()
json.set(ts, "kind", "tileset")
json.set(ts, "id", id)
json.set(ts, "version", 1)
json.set(ts, "cell", base_w)
json.set(ts, "pages", page_names)
json.set(ts, "sprites", sprites)
write(out .. "/tileset.json", json.encode(ts, 2) .. "\n")
write(out .. "/LICENSE-CC-BY-SA", table.concat({
  "These sprites are from CDDA-Tilesets (https://github.com/I-am-Erk/CDDA-Tilesets),",
  "by its contributors, under CC BY-SA 3.0",
  "(https://creativecommons.org/licenses/by-sa/3.0/). Repacked by",
  "tools/cdda_tileset.lua; no sprite is redrawn. Development builds only:",
  "a release build refuses any folder holding this file.",
  "",
}, "\n"))
print(("cdda_tileset: %d sprites on %d page(s) in %s"):format(#sprites, page + 1, out))
