-- tools/lib/json.lua: JSON for sqgame's Lua tools, with objects that keep
-- their key order, so a tool that reads a file and writes it back changes
-- only what it meant to.
--
--   local json = require("json")
--   local v = json.decode(text)        -- error(message) on bad JSON
--   json.encode(v)                     -- one line, ", " and ": " between
--   json.encode(v, 2)                  -- indented two spaces
--
-- Objects are json.object(): read with json.get(o, k), write with
-- json.set(o, k, v) (a new key goes last, an old one keeps its place),
-- remove with json.del(o, k), walk with json.keys(o). Arrays are
-- json.array(): plain sequences, marked so an empty one writes as [].
-- null is json.null. Numbers keep integer or float: 1 writes 1, 1.0
-- writes 1.0.

local M = {}

local OBJECT = {}
local ARRAY = {}
M.null = setmetatable({}, { __tostring = function() return "null" end })

function M.object() return setmetatable({ _k = {}, _v = {} }, OBJECT) end
function M.array(t) return setmetatable(t or {}, ARRAY) end
function M.is_object(v) return getmetatable(v) == OBJECT end
function M.is_array(v) return getmetatable(v) == ARRAY end

function M.get(o, k) return o._v[k] end
function M.has(o, k) return o._v[k] ~= nil end
function M.keys(o) return o._k end

function M.set(o, k, v)
  if o._v[k] == nil then o._k[#o._k + 1] = k end
  o._v[k] = v
end

function M.del(o, k)
  if o._v[k] == nil then return end
  o._v[k] = nil
  for i, key in ipairs(o._k) do
    if key == k then
      table.remove(o._k, i)
      return
    end
  end
end

-- Decode -------------------------------------------------------------------

local escapes = { ['"'] = '"', ["\\"] = "\\", ["/"] = "/", b = "\b", f = "\f", n = "\n", r = "\r", t = "\t" }

local function decode(text)
  local pos = 1
  local function fail(what) error(("%s at byte %d"):format(what, pos), 0) end
  local function space() pos = text:find("[^ \t\r\n]", pos) or #text + 1 end

  local value

  local function str()
    pos = pos + 1
    local parts = {}
    while true do
      local s, e = text:find('["\\]', pos)
      if not s then fail("unterminated string") end
      parts[#parts + 1] = text:sub(pos, s - 1)
      if text:sub(s, s) == '"' then
        pos = e + 1
        return table.concat(parts)
      end
      local c = text:sub(s + 1, s + 1)
      if c == "u" then
        local cp = tonumber(text:sub(s + 2, s + 5), 16) or fail("bad \\u escape")
        pos = s + 6
        if cp >= 0xD800 and cp <= 0xDBFF and text:sub(pos, pos + 1) == "\\u" then
          local lo = tonumber(text:sub(pos + 2, pos + 5), 16)
          if lo and lo >= 0xDC00 and lo <= 0xDFFF then
            cp = 0x10000 + (cp - 0xD800) * 0x400 + (lo - 0xDC00)
            pos = pos + 6
          end
        end
        parts[#parts + 1] = utf8.char(cp)
      else
        parts[#parts + 1] = escapes[c] or fail("bad escape")
        pos = s + 2
      end
    end
  end

  function value()
    space()
    local c = text:sub(pos, pos)
    if c == "{" then
      local o = M.object()
      pos = pos + 1
      space()
      if text:sub(pos, pos) == "}" then
        pos = pos + 1
        return o
      end
      while true do
        space()
        if text:sub(pos, pos) ~= '"' then fail("expected a key") end
        local k = str()
        space()
        if text:sub(pos, pos) ~= ":" then fail("expected ':'") end
        pos = pos + 1
        M.set(o, k, value())
        space()
        c = text:sub(pos, pos)
        pos = pos + 1
        if c == "}" then return o end
        if c ~= "," then fail("expected ',' or '}'") end
      end
    elseif c == "[" then
      local a = M.array()
      pos = pos + 1
      space()
      if text:sub(pos, pos) == "]" then
        pos = pos + 1
        return a
      end
      while true do
        a[#a + 1] = value()
        space()
        c = text:sub(pos, pos)
        pos = pos + 1
        if c == "]" then return a end
        if c ~= "," then fail("expected ',' or ']'") end
      end
    elseif c == '"' then
      return str()
    elseif text:find("^true", pos) then
      pos = pos + 4
      return true
    elseif text:find("^false", pos) then
      pos = pos + 5
      return false
    elseif text:find("^null", pos) then
      pos = pos + 4
      return M.null
    else
      local s, e = text:find("^-?%d+%.?%d*[eE]?[-+]?%d*", pos)
      if not s then fail("unexpected character") end
      local n = text:sub(s, e)
      pos = e + 1
      if n:find("[.eE]") then return tonumber(n) + 0.0 end
      return math.tointeger(tonumber(n)) or tonumber(n)
    end
  end

  local v = value()
  space()
  if pos <= #text then fail("trailing characters") end
  return v
end

function M.decode(text)
  if text:sub(1, 3) == "\239\187\191" then text = text:sub(4) end
  return decode(text)
end

-- Encode -------------------------------------------------------------------

local function quote(s)
  return '"' .. s:gsub('[%z\1-\31"\\]', function(c)
    if c == '"' then return '\\"' end
    if c == "\\" then return "\\\\" end
    local named = { ["\b"] = "\\b", ["\f"] = "\\f", ["\n"] = "\\n", ["\r"] = "\\r", ["\t"] = "\\t" }
    return named[c] or ("\\u%04x"):format(c:byte())
  end) .. '"'
end

-- The shortest text that reads back as the same float, as Python's repr.
local function float(n)
  if n ~= n then return "NaN" end
  if n == math.huge then return "Infinity" end
  if n == -math.huge then return "-Infinity" end
  local s
  for digits = 15, 17 do
    s = ("%." .. digits .. "g"):format(n)
    if tonumber(s) == n then break end
  end
  if not s:find("[.eEn]") then s = s .. ".0" end
  return s
end

local function encode(v, indent, depth, out)
  local t = type(v)
  if t == "string" then
    out[#out + 1] = quote(v)
  elseif t == "number" then
    out[#out + 1] = math.type(v) == "integer" and tostring(v) or float(v)
  elseif t == "boolean" then
    out[#out + 1] = tostring(v)
  elseif v == M.null or v == nil then
    out[#out + 1] = "null"
  else
    local is_obj = M.is_object(v)
    local n = is_obj and #v._k or #v
    out[#out + 1] = is_obj and "{" or "["
    if n > 0 then
      local nl = indent and ("\n" .. (" "):rep(indent * (depth + 1))) or nil
      for i = 1, n do
        if i > 1 then out[#out + 1] = indent and "," or ", " end
        if nl then out[#out + 1] = nl end
        if is_obj then
          local k = v._k[i]
          out[#out + 1] = quote(k)
          out[#out + 1] = ": "
          encode(v._v[k], indent, depth + 1, out)
        else
          encode(v[i], indent, depth + 1, out)
        end
      end
      if indent then out[#out + 1] = "\n" .. (" "):rep(indent * depth) end
    end
    out[#out + 1] = is_obj and "}" or "]"
  end
end

function M.encode(v, indent)
  local out = {}
  encode(v, indent, 0, out)
  return table.concat(out)
end

return M
