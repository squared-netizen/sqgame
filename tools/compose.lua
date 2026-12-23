#!/usr/bin/env lua5.4
-- tools/compose.lua: build a tileset that the game reads (tile_config.json
-- and one PNG sheet per sprite size) from a tileset's sources (one PNG per
-- sprite, and JSON that names them). A Lua rewrite of CDDA's
-- tools/gfx_tools/compose.py, which needs Python and libvips: this needs
-- only Lua 5.4 and find(1). As a rewrite of CDDA's code it stays under
-- CC BY-SA 3.0, not sqgame's MIT (LICENSE).
--
--   lua5.4 tools/compose.lua [options] SOURCE_DIR [OUTPUT_DIR]
--
-- SOURCE_DIR holds tile_info.json, tileset.txt and pngs_<sheet>_<w>x<h>/
-- folders, as a CDDA-Tilesets tileset does. OUTPUT_DIR defaults to
-- SOURCE_DIR. Options, as compose.py's:
--
--   --no-use-all        warn about sprites no entry names, instead of
--                       adding each as a tile of its own name
--   --use-all           accepted; the default
--   --obsolete-fillers  warn when a filler sheet repeats a sprite or ID
--   --only-json         write tile_config.json and no sheets
--   --format-json       indent tile_config.json
--   --fail-fast         stop at the first error
--   --loglevel L        INFO, WARNING (default) or ERROR
--   --effort N          how hard to compress the sheets (default 16)
--
-- compose.py's --palette and --palette-copies (8-bit sheets) and
-- --feedback (progress bars) are not here: nothing in sqgame needs them.
--
-- The output matches compose.py's: the same sprite numbers, the same
-- tile_config.json, and sheets with the same pixels. The sheets' bytes
-- differ, because the compressor does.
--
-- Exit status: 0, or 1 when anything was logged at ERROR.

local here = arg[0]:match("^(.*)/[^/]*$") or "."
package.path = here .. "/lib/?.lua;" .. package.path
local json = require("json")
local png = require("png")

os.setlocale("C")

-- Logging ------------------------------------------------------------------

local LEVELS = { INFO = 20, WARNING = 30, ERROR = 40 }
local log_level, worst, fail_fast = LEVELS.WARNING, 0, false

local function log(level, fn, fmt, ...)
  local n = LEVELS[level]
  if n > worst then worst = n end
  if n >= log_level then io.stderr:write(("%s %s: %s\n"):format(level, fn, fmt:format(...))) end
  if fail_fast and n >= LEVELS.ERROR then os.exit(1) end
end

local function die(msg)
  io.stderr:write(msg, "\n")
  os.exit(1)
end

-- Files --------------------------------------------------------------------

local function read_file(path)
  local f = io.open(path, "rb")
  if not f then return nil end
  local s = f:read("a")
  f:close()
  return s
end

local function write_file(path, s)
  local f = assert(io.open(path, "wb"))
  f:write(s)
  f:close()
end

local function shell_quote(s) return "'" .. s:gsub("'", "'\\''") .. "'" end

-- Every directory and file under root, following links, as
-- {dirs = {path...}, files = {path...}}.
local function tree(root)
  local p = io.popen("find -L " .. shell_quote(root) .. " -mindepth 1 \\( -type d -printf 'd%p\\0' \\) -o \\( -type f -printf 'f%p\\0' \\) 2>/dev/null")
  local all = p:read("a")
  p:close()
  local dirs, files = {}, {}
  for kind, path in all:gmatch("([df])([^%z]*)%z") do
    if kind == "d" then dirs[#dirs + 1] = path else files[#files + 1] = path end
  end
  return { dirs = dirs, files = files }
end

local function basename(path) return path:match("([^/]*)$") end
local function dirname(path) return path:match("^(.*)/[^/]*$") or "." end

-- Python's Path.suffixes and Path.stem.
local function suffixes(name)
  if name:sub(-1) == "." then return {} end
  local stripped = name:gsub("^%.+", "")
  local out = {}
  local first = true
  for part in (stripped .. "."):gmatch("([^.]*)%.") do
    if not first then out[#out + 1] = "." .. part end
    first = false
  end
  return out
end

local function stem(name)
  local i = name:match("^.*()%.")
  if i and i > 1 and i < #name then return name:sub(1, i - 1) end
  return name
end

local function only_suffix(name, ext)
  local s = suffixes(name)
  return #s == 1 and s[1] == ext
end

-- Python truthiness for JSON values.
local function truthy(v)
  if v == nil or v == json.null or v == false or v == 0 or v == "" then return false end
  if json.is_array(v) then return #v > 0 end
  if json.is_object(v) then return #json.keys(v) > 0 end
  return true
end

local function list_or_first(list)
  if #list == 1 then return list[1] end
  return list
end

-- An ordered set of names, with removal: Python's list with .remove.
local function names()
  return { list = {}, gone = {} }
end

local function names_add(set, name) set.list[#set.list + 1] = name end
local function names_remove(set, name)
  for i, n in ipairs(set.list) do
    if n == name and not set.gone[i] then
      set.gone[i] = true
      return
    end
  end
end
local function names_each(set)
  local out = {}
  for i, n in ipairs(set.list) do
    if not set.gone[i] then out[#out + 1] = n end
  end
  return out
end

-- Tileset ------------------------------------------------------------------

local FALLBACK_ASCII = {
  { 0, false, "BLACK" }, { 256, true, "WHITE" }, { 512, false, "WHITE" }, { 768, true, "BLACK" },
  { 1024, false, "RED" }, { 1280, false, "GREEN" }, { 1536, false, "BLUE" }, { 1792, false, "CYAN" },
  { 2048, false, "MAGENTA" }, { 2304, false, "YELLOW" }, { 2560, true, "RED" }, { 2816, true, "GREEN" },
  { 3072, true, "BLUE" }, { 3328, true, "CYAN" }, { 3584, true, "MAGENTA" }, { 3840, true, "YELLOW" },
}

local function fallback()
  local o = json.object()
  json.set(o, "file", "fallback.png")
  json.set(o, "tiles", json.array())
  local ascii = json.array()
  for _, a in ipairs(FALLBACK_ASCII) do
    local e = json.object()
    json.set(e, "offset", a[1])
    json.set(e, "bold", a[2])
    json.set(e, "color", a[3])
    ascii[#ascii + 1] = e
  end
  json.set(o, "ascii", ascii)
  return o
end

local function opt(o, k, default)
  local v = json.get(o, k)
  if v == nil then return default end
  return v
end

local Tileset = {}
Tileset.__index = Tileset

local function new_tileset(args)
  local self = setmetatable({}, Tileset)
  for k, v in pairs(args) do self[k] = v end
  self.pngnum = 0
  self.unreferenced = { main = names(), filler = names() }
  self.pngname_to_pngnum = { null_image = 0 }
  self.processed = {} -- id -> true
  local text = read_file(self.source_dir .. "/tile_info.json")
  if not text then die("Error: cannot open " .. self.source_dir .. "/tile_info.json") end
  self.info = json.decode(text)
  local head = self.info[1]
  self.sprite_width = opt(head, "width", 16)
  self.sprite_height = opt(head, "height", 16)
  self.zlevel_height = opt(head, "zlevel_height", 0)
  self.pixelscale = opt(head, "pixelscale", 1)
  self.retract_dist_min = opt(head, "retract_dist_min", -1.0)
  self.retract_dist_max = opt(head, "retract_dist_max", 1.0)
  self.iso = opt(head, "iso", false)
  return self
end

function Tileset:processed_add(id) self.processed[id] = true end

function Tileset:conf_file()
  for _, dir in ipairs({ self.source_dir, self.output_dir }) do
    local text = read_file(dir .. "/tileset.txt")
    if text then
      local props = {}
      for line in text:gmatch("[^\n]+") do
        line = line:match("^%s*(.-)%s*$")
        if line ~= "" and line:sub(1, 1) ~= "#" then
          local k, v = line:match("^([^:]*):([^:]*)$")
          if not k then die("Error: bad line in tileset.txt: " .. line) end
          props[k:match("^%s*(.-)%s*$")] = v:match("^%s*(.-)%s*$")
        end
      end
      if next(props) then
        if not props.JSON or props.JSON == "" then die("No JSON key found in tileset.txt") end
        self.output_conf_file = props.JSON
        return props.JSON
      end
    end
  end
  die("No valid tileset.txt found")
end

-- Tilesheet ----------------------------------------------------------------

local Tilesheet = {}
Tilesheet.__index = Tilesheet

local function new_sheet(tileset, config)
  local self = setmetatable({ tileset = tileset }, Tilesheet)
  self.name = json.keys(config)[1]
  local specs = json.get(config, self.name)
  self.sprite_width = opt(specs, "sprite_width", tileset.sprite_width)
  self.sprite_height = opt(specs, "sprite_height", tileset.sprite_height)
  self.offset_x = opt(specs, "sprite_offset_x", 0)
  self.offset_y = opt(specs, "sprite_offset_y", 0)
  self.offset_x_retracted = opt(specs, "sprite_offset_x_retracted", self.offset_x)
  self.offset_y_retracted = opt(specs, "sprite_offset_y_retracted", self.offset_y)
  self.pixelscale = opt(specs, "pixelscale", 1.0)
  self.sprites_across = opt(specs, "sprites_across", 16)
  self.exclude = opt(specs, "exclude", json.array())
  self.is_fallback = truthy(opt(specs, "fallback", false))
  self.is_filler = not self.is_fallback and truthy(opt(specs, "filler", false))
  local root = self.name:match("^(.-)%.png") or self.name
  self.subdir = ("%s/pngs_%s_%dx%d"):format(tileset.source_dir, root, self.sprite_width, self.sprite_height)
  self.output = tileset.output_dir .. "/" .. self.name
  self.tile_entries = {}
  self.sprites = {} -- RGBA strings; false for the null image
  self.first_index = tileset.pngnum + 1
  self.max_index = tileset.pngnum
  return self
end

function Tilesheet:is_standard()
  local t = self.tileset
  if self.offset_x ~= 0 or self.offset_y ~= 0 then return false end
  if self.offset_x_retracted ~= self.offset_x or self.offset_y_retracted ~= self.offset_y then return false end
  if self.sprite_width ~= t.sprite_width or self.sprite_height ~= t.sprite_height then return false end
  if self.pixelscale ~= 1.0 then return false end
  return true
end

function Tilesheet:walk_dirs()
  local t = tree(self.subdir)
  -- Which directories are walked: not excluded, not holding .scratch, and
  -- every ancestor below the sheet's folder walked too, as os.walk prunes.
  local excluded = {}
  for _, e in ipairs(self.exclude) do excluded[self.subdir .. "/" .. e] = true end
  local scratch = {}
  for _, f in ipairs(t.files) do
    if basename(f) == ".scratch" then scratch[dirname(f)] = true end
  end
  local walked = { [self.subdir] = true }
  table.sort(t.dirs, function(a, b) return #a < #b or (#a == #b and a < b) end)
  for _, d in ipairs(t.dirs) do
    walked[d] = walked[dirname(d)] and not excluded[d] and not scratch[d] or false
  end
  local by_dir = {}
  for _, f in ipairs(t.files) do
    local d = dirname(f)
    if walked[d] then
      by_dir[d] = by_dir[d] or {}
      local list = by_dir[d]
      list[#list + 1] = basename(f)
    end
  end
  local roots = {}
  for d in pairs(by_dir) do roots[#roots + 1] = d end
  table.sort(roots)
  for _, d in ipairs(roots) do
    local files = by_dir[d]
    table.sort(files)
    for _, name in ipairs(files) do
      local path = d .. "/" .. name
      if only_suffix(name, ".png") then
        self:process_png(path, name)
      elseif only_suffix(name, ".json") then
        self:process_json(path)
      end
    end
  end
end

function Tilesheet:process_png(path, name)
  local t = self.tileset
  local s = stem(name)
  if t.pngname_to_pngnum[s] then
    if not self.is_filler then log("ERROR", "process_png", "duplicate root name %s: %s", s, path) end
    if self.is_filler and t.obsolete_fillers then
      log("WARNING", "process_png", "root name %s is already present in a non-filler sheet: %s", s, path)
    end
    return
  end
  if not t.only_json then
    self.sprites[#self.sprites + 1] = self:load_image(path)
  else
    self.sprites[#self.sprites + 1] = false
  end
  t.pngnum = t.pngnum + 1
  t.pngname_to_pngnum[s] = t.pngnum
  names_add(t.unreferenced[self.is_filler and "filler" or "main"], s)
end

function Tilesheet:load_image(path)
  local bytes = read_file(path)
  if not bytes then die("Cannot load " .. path) end
  local img, err = png.decode(bytes)
  if not img then die("Cannot load " .. path .. ": " .. err) end
  if img.width ~= self.sprite_width or img.height ~= self.sprite_height then
    log("ERROR", "load_image", "%s is %sx%s, but %s sheet sprites have to be %sx%s.",
      path, img.width, img.height, self.name, self.sprite_width, self.sprite_height)
  end
  return img
end

function Tilesheet:process_json(path)
  local text = read_file(path)
  local ok, entries = pcall(json.decode, text or "")
  if not ok then
    log("ERROR", "process_json", "error loading %s", path)
    die(tostring(entries))
  end
  if not json.is_array(entries) then entries = { entries } end
  for _, e in ipairs(entries) do
    self.tile_entries[#self.tile_entries + 1] = { sheet = self, data = e, path = path }
  end
end

-- Lay the sprites out sprites_across to a row and save the sheet. Empty
-- cells, and the null image, are transparent; a sprite of the wrong size is
-- drawn from the cell's top left, as libvips's arrayjoin does.
function Tilesheet:write_composite_png()
  if #self.sprites == 0 then return false end
  local t = self.tileset
  local across = self.sprites_across
  t.pngnum = t.pngnum + across - ((#self.sprites % across) == 0 and across or (#self.sprites % across))
  if t.only_json then return true end

  local w, h = self.sprite_width, self.sprite_height
  for _, img in ipairs(self.sprites) do
    if img then
      if img.width > w then w = img.width end
      if img.height > h then h = img.height end
    end
  end
  local rows = (#self.sprites + across - 1) // across
  local blank_cell = ("\0"):rep(w * 4)
  local lines = {}
  for r = 0, rows - 1 do
    for y = 0, h - 1 do
      local parts = {}
      for c = 1, across do
        local img = self.sprites[r * across + c]
        if img and y < img.height then
          local s = img.rgba:sub(y * img.width * 4 + 1, (y + 1) * img.width * 4)
          if img.width < w then s = s .. ("\0"):rep((w - img.width) * 4) end
          parts[c] = s
        else
          parts[c] = blank_cell
        end
      end
      lines[#lines + 1] = table.concat(parts)
    end
  end
  local image = { width = across * w, height = rows * h, rgba = table.concat(lines) }
  write_file(self.output, png.encode(image, t.effort))
  log("INFO", "write_composite_png", "wrote %s (%dx%d)", self.output, image.width, image.height)
  return true
end

-- Tile entries -------------------------------------------------------------

local function append_sprite_index(entry, name, out)
  if truthy(name) then
    local t = entry.sheet.tileset
    local index = t.pngname_to_pngnum[name] or 0
    if index ~= 0 then
      names_remove(t.unreferenced[entry.sheet.is_filler and "filler" or "main"], name)
      out[#out + 1] = index
      return true
    end
    log("ERROR", "append_sprite_index",
      "%s.png file for %s value from %s was not found. It will not be added to %s",
      name, name, entry.path, t.output_conf_file)
  end
  return false
end

local function convert_random_variations(entry, names_value)
  local valid = false
  local out = json.array()
  if json.is_array(names_value) then
    for _, n in ipairs(names_value) do
      valid = append_sprite_index(entry, n, out) or valid
    end
  else
    valid = append_sprite_index(entry, names_value, out)
  end
  return out, valid
end

local function convert_layer(entry, layer)
  local out = json.array()
  if json.is_array(layer) then
    for _, part in ipairs(layer) do
      if json.is_object(part) then
        local variations, valid = convert_random_variations(entry, json.get(part, "sprite"))
        if valid then
          json.set(part, "sprite", #variations == 1 and variations[1] or variations)
          out[#out + 1] = part
        end
      else
        append_sprite_index(entry, part, out)
      end
    end
  else
    append_sprite_index(entry, layer, out)
  end
  return out
end

local function convert(entry, data, prefix)
  data = data or entry.data
  prefix = prefix or ""
  local ids = json.get(data, "id")
  local fg, bg = json.get(data, "fg"), json.get(data, "bg")
  if not truthy(ids) or (not truthy(fg) and not truthy(bg)) then
    local with = ""
    if truthy(ids) then
      with = " with IDs " .. prefix .. (type(ids) == "string" and ids or json.encode(ids):gsub('"', "'")) .. " "
    end
    log("WARNING", "convert", "skipping empty entry in %s%s", entry.path, with)
    return nil
  end
  if not json.is_array(ids) then ids = json.array({ ids }) end

  if truthy(fg) then json.set(data, "fg", list_or_first(convert_layer(entry, fg)))
  else json.del(data, "fg") end
  if truthy(bg) then json.set(data, "bg", list_or_first(convert_layer(entry, bg)))
  else json.del(data, "bg") end

  local extra = json.get(data, "additional_tiles")
  if extra then
    for _, e in ipairs(extra) do convert(entry, e, ids[1] .. "_") end
  end

  -- Python removes from the list it walks, which skips the next ID; the
  -- output depends on that, so do the same.
  local t = entry.sheet.tileset
  local i = 1
  while i <= #ids do
    local full = prefix .. ids[i]
    if not t.processed[full] then
      t:processed_add(full)
    else
      table.remove(ids, i)
      if entry.sheet.is_filler then
        if t.obsolete_fillers then
          log("WARNING", "convert", "skipping filler for %s from %s", full, entry.path)
        end
      else
        log("ERROR", "convert", "%s encountered more than once, last time in %s", full, entry.path)
      end
    end
    i = i + 1
  end

  if #ids > 0 then
    json.set(data, "id", list_or_first(ids))
    return data
  end
  return nil
end

-- Compose ------------------------------------------------------------------

function Tileset:unreferenced_sprites(kind)
  if self.no_use_all then
    for _, n in ipairs(names_each(self.unreferenced[kind])) do
      if self.processed[n] then
        log("ERROR", "handle_unreferenced_sprites", "%s.png not used when %s ID is mentioned in a tile entry", n, n)
      else
        log("WARNING", "handle_unreferenced_sprites", "sprite filename %s was not used in any %s %s entries",
          n, kind, self.output_conf_file)
      end
    end
    return {}
  end
  return names_each(self.unreferenced[kind])
end

function Tileset:compose()
  os.execute("mkdir -p " .. shell_quote(self.output_dir))
  local conf_path = self.output_dir .. "/" .. self:conf_file()
  local typed = { main = {}, filler = {}, fallback = {} }
  local fallback_name = "fallback.png"
  local FALLBACK = fallback()

  local added_null = false
  for i = 2, #self.info do
    local sheet = new_sheet(self, self.info[i])
    if not added_null then
      sheet.sprites[#sheet.sprites + 1] = false
      added_null = true
    end
    local kind = sheet.is_filler and "filler" or sheet.is_fallback and "fallback" or "main"
    log("INFO", "compose", "parsing %s tilesheet %s", kind, sheet.name)
    local keep = true
    if kind ~= "fallback" then
      sheet:walk_dirs()
      if not sheet:write_composite_png() then
        keep = false
      else
        sheet.max_index = self.pngnum
      end
    end
    if keep then typed[kind][#typed[kind] + 1] = sheet end
  end

  local configs = {}
  for _, k in ipairs({ "main", "filler", "fallback" }) do
    for _, s in ipairs(typed[k]) do configs[#configs + 1] = s end
  end

  -- tiles-new by each sheet's last index, in order, a later sheet with the
  -- same last index replacing the earlier's config in place.
  local order, by_max = {}, {}
  local function put_sheet(max, conf)
    if not by_max[max] then order[#order + 1] = max end
    by_max[max] = conf
  end

  local function add_unused(unused, fillers)
    for _, n in ipairs(unused) do
      if self.processed[n] then
        if not fillers then
          log("WARNING", "create_tile_entries_for_unused",
            "%s sprite was not mentioned in any tile entry but there is a tile entry for the %s ID", n, n)
        end
        if fillers and self.obsolete_fillers then
          log("WARNING", "create_tile_entries_for_unused", "there is a tile entry for %s in a non-filler sheet", n)
        end
      else
        local num = self.pngname_to_pngnum[n]
        local min = 0
        for _, max in ipairs(order) do
          if min < num and num <= max then
            local e = json.object()
            json.set(e, "id", n)
            json.set(e, "fg", num)
            local tiles = json.get(by_max[max], "tiles")
            tiles[#tiles + 1] = e
            self:processed_add(n)
            break
          end
          min = max
        end
      end
    end
  end

  local function size_fields(conf, sheet)
    json.set(conf, "sprite_width", sheet.sprite_width)
    json.set(conf, "sprite_height", sheet.sprite_height)
    json.set(conf, "sprite_offset_x", sheet.offset_x)
    json.set(conf, "sprite_offset_y", sheet.offset_y)
    if sheet.offset_x_retracted ~= sheet.offset_x or sheet.offset_y_retracted ~= sheet.offset_y then
      json.set(conf, "sprite_offset_x_retracted", sheet.offset_x_retracted)
      json.set(conf, "sprite_offset_y_retracted", sheet.offset_y_retracted)
    end
    if sheet.pixelscale ~= 1.0 then json.set(conf, "pixelscale", sheet.pixelscale) end
  end

  local main_done = false
  for _, sheet in ipairs(configs) do
    if sheet.is_fallback then
      fallback_name = sheet.name
      if not sheet:is_standard() then size_fields(FALLBACK, sheet) end
    else
      if sheet.is_filler and not main_done then
        add_unused(self:unreferenced_sprites("main"), false)
        main_done = true
      end
      local entries = json.array()
      for _, e in ipairs(sheet.tile_entries) do
        local c = convert(e)
        if c then entries[#entries + 1] = c end
      end
      local conf = json.object()
      json.set(conf, "file", sheet.name)
      json.set(conf, "//", ("range %d to %d"):format(sheet.first_index, sheet.max_index))
      if not sheet:is_standard() then size_fields(conf, sheet) end
      json.set(conf, "tiles", entries)
      put_sheet(sheet.max_index, conf)
    end
  end
  if not main_done then add_unused(self:unreferenced_sprites("main"), false) end
  add_unused(self:unreferenced_sprites("filler"), true)

  local tiles_new = json.array()
  for _, max in ipairs(order) do tiles_new[#tiles_new + 1] = by_max[max] end
  json.set(FALLBACK, "file", fallback_name)
  tiles_new[#tiles_new + 1] = FALLBACK

  local info = json.object()
  json.set(info, "pixelscale", self.pixelscale)
  json.set(info, "width", self.sprite_width)
  json.set(info, "height", self.sprite_height)
  json.set(info, "zlevel_height", self.zlevel_height)
  json.set(info, "iso", self.iso)
  json.set(info, "retract_dist_min", self.retract_dist_min)
  json.set(info, "retract_dist_max", self.retract_dist_max)
  local out = json.object()
  json.set(out, "tile_info", json.array({ info }))
  json.set(out, "tiles-new", tiles_new)
  write_file(conf_path, json.encode(out, self.format_json and 2 or nil))
end

-- Main ---------------------------------------------------------------------

local args = { no_use_all = false, obsolete_fillers = false, only_json = false, format_json = false, effort = 16 }
local positional = {}
local i = 1
while i <= #arg do
  local a = arg[i]
  if a == "--no-use-all" then args.no_use_all = true
  elseif a == "--use-all" then -- the default
  elseif a == "--obsolete-fillers" then args.obsolete_fillers = true
  elseif a == "--only-json" then args.only_json = true
  elseif a == "--format-json" then args.format_json = true
  elseif a == "--fail-fast" then fail_fast = true
  elseif a == "--loglevel" then
    i = i + 1
    log_level = LEVELS[arg[i] or ""] or die("--loglevel takes INFO, WARNING or ERROR")
  elseif a == "--effort" then
    i = i + 1
    args.effort = math.tointeger(tonumber(arg[i] or "")) or die("--effort takes a whole number")
  elseif a == "-h" or a == "--help" then
    io.write((read_file(arg[0]) or ""):match("^.-\n\n(.-)\n\n"), "\n")
    os.exit(0)
  elseif a:sub(1, 2) == "--" then
    die("unknown option " .. a)
  else
    positional[#positional + 1] = a
  end
  i = i + 1
end
if #positional < 1 or #positional > 2 then die("usage: compose.lua [options] SOURCE_DIR [OUTPUT_DIR]") end
args.source_dir = positional[1]:gsub("/+$", "")
args.output_dir = (positional[2] or positional[1]):gsub("/+$", "")

new_tileset(args):compose()
os.exit(worst >= LEVELS.ERROR and 1 or 0)
