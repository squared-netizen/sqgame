-- tools/test/png_test.lua: png.lua and json.lua read back what they write.
--   lua5.4 tools/test/png_test.lua
local here = arg[0]:match("^(.*)/[^/]*$") or "."
package.path = here .. "/../lib/?.lua;" .. package.path
local png = require("png")
local json = require("json")

local failures = 0
local function check(ok, what)
  if not ok then
    failures = failures + 1
    print("FAIL " .. what)
  end
end

math.randomseed(7)
local function image(w, h, fill)
  local px = {}
  for y = 0, h - 1 do
    for x = 0, w - 1 do px[#px + 1] = string.char(fill(x, y)) end
  end
  return { width = w, height = h, rgba = table.concat(px) }
end

local cases = {
  { "1x1", image(1, 1, function() return 1, 2, 3, 4 end) },
  { "blank", image(64, 64, function() return 0, 0, 0, 0 end) },
  { "gradient", image(300, 70, function(x, y) return x % 256, y % 256, (x + y) % 256, 255 end) },
  { "noise", image(97, 41, function() return math.random(0, 255), math.random(0, 255), math.random(0, 255), math.random(0, 255) end) },
  { "sprites", image(512, 200, function(x, y) return (x // 32) * 8 % 256, (y // 32) * 16 % 256, 40, ((x // 7 + y // 5) % 3 == 0) and 0 or 255 end) },
}
for _, c in ipairs(cases) do
  local back, err = png.decode(png.encode(c[2]))
  check(back and back.width == c[2].width and back.height == c[2].height and back.rgba == c[2].rgba,
    "png round trip " .. c[1] .. (err and (": " .. err) or ""))
end

for _, n in ipairs({ 0, 1, 2, 258, 70000, 200000 }) do
  local t = {}
  for i = 1, n do t[i] = string.char(math.random(0, 3) == 0 and math.random(0, 255) or 65 + i % 7) end
  local s = table.concat(t)
  local back = png.inflate(png.deflate(s))
  check(back == s, "deflate round trip of " .. n .. " bytes")
end

local text = '{"b": [1, 2.5, "x\\n\\u00e9"], "a": {}, "c": [], "d": null, "e": true, "f": 1.0}'
-- \u00e9 comes back as the character itself, as Python's ensure_ascii=False.
local want = '{"b": [1, 2.5, "x\\n\195\169"], "a": {}, "c": [], "d": null, "e": true, "f": 1.0}'
check(json.encode(json.decode(text)) == want, "json round trip keeps order and number kinds")

if failures > 0 then os.exit(1) end
print("png_test: all passed")
