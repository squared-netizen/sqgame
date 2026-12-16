-- tools/lib/png.lua: PNG in plain Lua 5.4, for sqgame's tools.
--
--   local png = require("png")
--   local img = png.decode(bytes)   -- {width, height, rgba}, or nil, message
--   local bytes = png.encode(img)   -- RGBA8, zlib-compressed
--
-- An image is {width = w, height = h, rgba = s}: s holds w * h * 4 bytes,
-- top row first, red, green, blue, alpha. decode reads every PNG colour
-- type, bit depth and Adam7 interlacing and always gives RGBA8: grey
-- becomes RGB, no alpha becomes opaque, 16 bits keep their high byte, and a
-- palette's tRNS gives alpha. Gamma and colour profiles are not applied:
-- the tilesets this is for are sRGB.
--
-- inflate and deflate are here too, because PNG needs them and nothing else
-- in the tools does yet.

local M = {}

local byte, char, concat = string.byte, string.char, table.concat

-- Inflate (RFC 1951) -------------------------------------------------------

local LEN_BASE = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 }
local LEN_EXTRA = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 }
local DIST_BASE = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 }
local DIST_EXTRA = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 }
local CL_ORDER = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 }

-- A decoding table: for each bit length, how many codes, then the symbols
-- in code order (puff.c's layout). lengths is 0-based by symbol.
local function huffman(lengths, n)
  local count, offs, symbol = {}, {}, {}
  for l = 0, 15 do count[l] = 0 end
  for s = 0, n - 1 do count[lengths[s]] = count[lengths[s]] + 1 end
  offs[1] = 0
  for l = 1, 14 do offs[l + 1] = offs[l] + count[l] end
  for s = 0, n - 1 do
    local l = lengths[s]
    if l ~= 0 then
      symbol[offs[l]] = s
      offs[l] = offs[l] + 1
    end
  end
  return { count = count, symbol = symbol }
end

local FIXED_LIT, FIXED_DIST
do
  local l = {}
  for s = 0, 143 do l[s] = 8 end
  for s = 144, 255 do l[s] = 9 end
  for s = 256, 279 do l[s] = 7 end
  for s = 280, 287 do l[s] = 8 end
  FIXED_LIT = huffman(l, 288)
  local d = {}
  for s = 0, 29 do d[s] = 5 end
  FIXED_DIST = huffman(d, 30)
end

-- Inflate data from byte pos onwards. Returns the bytes as a string and the
-- position after the stream, or nil and a message.
function M.inflate(data, pos)
  pos = pos or 1
  local bitbuf, bitcnt = 0, 0
  local out, n = {}, 0 -- out[1..n]: output bytes
  local chunks = {}

  local function need(k)
    while bitcnt < k do
      local b = byte(data, pos)
      if not b then error("inflate: data ends early", 0) end
      pos = pos + 1
      bitbuf = bitbuf | (b << bitcnt)
      bitcnt = bitcnt + 8
    end
  end

  local function bits(k)
    need(k)
    local v = bitbuf & ((1 << k) - 1)
    bitbuf = bitbuf >> k
    bitcnt = bitcnt - k
    return v
  end

  local function decode(h)
    local code, first, index = 0, 0, 0
    local count, symbol = h.count, h.symbol
    for len = 1, 15 do
      if bitcnt == 0 then need(1) end
      code = code | (bitbuf & 1)
      bitbuf = bitbuf >> 1
      bitcnt = bitcnt - 1
      local c = count[len]
      if code - c < first then return symbol[index + (code - first)] end
      index = index + c
      first = (first + c) << 1
      code = code << 1
    end
    error("inflate: bad code", 0)
  end

  -- Keep the last 32 KiB in out; move what is older into chunks.
  local function spill()
    if n < 65536 then return end
    local keep = 32768
    local cut = n - keep
    local parts = {}
    for i = 1, cut, 4096 do
      parts[#parts + 1] = char(table.unpack(out, i, math.min(i + 4095, cut)))
    end
    chunks[#chunks + 1] = concat(parts)
    table.move(out, cut + 1, n, 1)
    for i = keep + 1, n do out[i] = nil end
    n = keep
  end

  local ok, err = pcall(function()
    local last = 0
    repeat
      last = bits(1)
      local kind = bits(2)
      if kind == 0 then
        bitbuf, bitcnt = 0, 0
        local len = byte(data, pos) | (byte(data, pos + 1) << 8)
        pos = pos + 4
        for i = 0, len - 1 do
          n = n + 1
          out[n] = byte(data, pos + i)
        end
        pos = pos + len
        spill()
      else
        local lit, dist
        if kind == 1 then
          lit, dist = FIXED_LIT, FIXED_DIST
        elseif kind == 2 then
          local nlen, ndist, ncode = bits(5) + 257, bits(5) + 1, bits(4) + 4
          local cl = {}
          for i = 0, 18 do cl[i] = 0 end
          for i = 1, ncode do cl[CL_ORDER[i]] = bits(3) end
          local clh = huffman(cl, 19)
          local lengths, i = {}, 0
          while i < nlen + ndist do
            local s = decode(clh)
            if s < 16 then
              lengths[i] = s
              i = i + 1
            else
              local rep, v = 0, 0
              if s == 16 then
                v = lengths[i - 1]
                rep = 3 + bits(2)
              elseif s == 17 then
                rep = 3 + bits(3)
              else
                rep = 11 + bits(7)
              end
              for _ = 1, rep do
                lengths[i] = v
                i = i + 1
              end
            end
          end
          local ll, dl = {}, {}
          for s = 0, nlen - 1 do ll[s] = lengths[s] end
          for s = 0, ndist - 1 do dl[s] = lengths[nlen + s] end
          lit, dist = huffman(ll, nlen), huffman(dl, ndist)
        else
          error("inflate: bad block type", 0)
        end
        while true do
          local s = decode(lit)
          if s < 256 then
            n = n + 1
            out[n] = s
          elseif s == 256 then
            break
          else
            s = s - 256
            local len = LEN_BASE[s] + bits(LEN_EXTRA[s])
            local d = decode(dist) + 1
            local back = DIST_BASE[d] + bits(DIST_EXTRA[d])
            if back > n then error("inflate: distance too far", 0) end
            local from = n - back
            for k = 1, len do out[n + k] = out[from + k] end
            n = n + len
            if n >= 65536 then spill() end
          end
        end
      end
    until last == 1
  end)
  if not ok then return nil, err end
  for i = 1, n, 4096 do
    chunks[#chunks + 1] = char(table.unpack(out, i, math.min(i + 4095, n)))
  end
  return concat(chunks), pos
end

-- Deflate (RFC 1951) -------------------------------------------------------

-- Code lengths for freq[0..n-1], none longer than limit.
local function code_lengths(freq, n, limit)
  local f = {}
  for s = 0, n - 1 do f[s] = freq[s] or 0 end
  while true do
    local nodes = {}
    for s = 0, n - 1 do
      if f[s] > 0 then nodes[#nodes + 1] = { w = f[s], s = s } end
    end
    local lengths = {}
    for s = 0, n - 1 do lengths[s] = 0 end
    if #nodes == 1 then
      lengths[nodes[1].s] = 1
      return lengths
    end
    if #nodes == 0 then return lengths end
    -- Two queues: the sorted leaves, then the merged nodes in order.
    table.sort(nodes, function(a, b)
      if a.w ~= b.w then return a.w < b.w end
      return a.s < b.s
    end)
    local merged, qi, mi = {}, 1, 1
    local function take()
      local a, b = nodes[qi], merged[mi]
      if a and (not b or a.w <= b.w) then
        qi = qi + 1
        return a
      end
      mi = mi + 1
      return b
    end
    for _ = 1, #nodes - 1 do
      local a, b = take(), take()
      merged[#merged + 1] = { w = a.w + b.w, l = a, r = b }
    end
    local deepest = 0
    local function walk(node, depth)
      if node.s then
        lengths[node.s] = depth
        if depth > deepest then deepest = depth end
      else
        walk(node.l, depth + 1)
        walk(node.r, depth + 1)
      end
    end
    walk(merged[#merged], 0)
    if deepest <= limit then return lengths end
    for s = 0, n - 1 do
      if f[s] > 0 then f[s] = (f[s] + 1) // 2 end
    end
  end
end

-- Canonical codes, bit-reversed for writing LSB first.
local function codes(lengths, n)
  local count, next_code = {}, {}
  for l = 0, 15 do count[l] = 0 end
  for s = 0, n - 1 do count[lengths[s]] = count[lengths[s]] + 1 end
  count[0] = 0
  local code = 0
  for l = 1, 15 do
    code = (code + count[l - 1]) << 1
    next_code[l] = code
  end
  local out = {}
  for s = 0, n - 1 do
    local l = lengths[s]
    if l > 0 then
      local c, r = next_code[l], 0
      next_code[l] = c + 1
      for _ = 1, l do
        r = (r << 1) | (c & 1)
        c = c >> 1
      end
      out[s] = r
    end
  end
  return out
end

local LEN_CODE, LEN_CODE_EXTRA = {}, {}
for c = 1, 29 do
  local top = c < 29 and LEN_BASE[c + 1] - 1 or 258
  if c == 28 then top = 257 end
  for len = LEN_BASE[c], top do
    LEN_CODE[len] = 256 + c
    LEN_CODE_EXTRA[len] = len - LEN_BASE[c]
  end
end
LEN_CODE[258], LEN_CODE_EXTRA[258] = 285, 0

local function dist_code(d)
  local lo, hi = 1, 30
  while lo < hi do
    local mid = (lo + hi + 1) // 2
    if DIST_BASE[mid] <= d then lo = mid else hi = mid - 1 end
  end
  return lo - 1, d - DIST_BASE[lo]
end

-- Compress s with LZ77 (a hash chain over a 32 KiB window) and a dynamic
-- Huffman code per block. effort is how many earlier matches to try at each
-- byte (default 16): more is smaller and slower.
function M.deflate(s, effort)
  effort = effort or 16
  local total = #s
  local WSIZE, WMASK = 32768, 32767
  local BUF, BMASK = 131072, 131071
  local HMASK = 32767
  local buf = {}
  local loaded = 0 -- bytes of s copied into buf
  local function load_to(p)
    while loaded < p and loaded < total do
      local stop = math.min(loaded + 4096, total)
      local bytes = { byte(s, loaded + 1, stop) }
      for i = 1, #bytes do buf[(loaded + i) & BMASK] = bytes[i] end
      loaded = stop
    end
  end

  local head, prev = {}, {}
  local outparts, bytesout = {}, {}
  local bitbuf, bitcnt = 0, 0
  local function put(v, k)
    bitbuf = bitbuf | (v << bitcnt)
    bitcnt = bitcnt + k
    while bitcnt >= 8 do
      bytesout[#bytesout + 1] = bitbuf & 255
      bitbuf = bitbuf >> 8
      bitcnt = bitcnt - 8
      if #bytesout == 4096 then
        outparts[#outparts + 1] = char(table.unpack(bytesout))
        bytesout = {}
      end
    end
  end

  local function hash(p)
    return ((buf[p & BMASK] << 10) ~ (buf[(p + 1) & BMASK] << 5) ~ buf[(p + 2) & BMASK]) & HMASK
  end

  local pos = 1
  local BLOCK = 49152 -- symbols per block
  repeat
    -- Find this block's symbols: literals, or (length, distance) pairs.
    local syms, nsym = {}, 0
    local lfreq, dfreq = {}, {}
    while nsym < BLOCK and pos <= total do
      load_to(pos + 260)
      local best, bestd = 0, 0
      if pos + 2 <= total then
        local h = hash(pos)
        local cand = head[h]
        local tries = effort
        local maxlen = math.min(258, total - pos + 1)
        while cand and tries > 0 and pos - cand <= WSIZE do
          if buf[(cand + best) & BMASK] == buf[(pos + best) & BMASK] then
            local len = 0
            while len < maxlen and buf[(cand + len) & BMASK] == buf[(pos + len) & BMASK] do
              len = len + 1
            end
            if len > best then
              best, bestd = len, pos - cand
              if len >= maxlen then break end
            end
          end
          local nxt = prev[cand & WMASK]
          if not nxt or nxt >= cand then break end
          cand = nxt
          tries = tries - 1
        end
        prev[pos & WMASK] = head[h]
        head[h] = pos
      end
      if best >= 3 then
        nsym = nsym + 1
        syms[nsym] = best | (bestd << 9)
        local lc = LEN_CODE[best]
        lfreq[lc] = (lfreq[lc] or 0) + 1
        local dc = dist_code(bestd)
        dfreq[dc] = (dfreq[dc] or 0) + 1
        -- Index the bytes inside a short match; skip a long one's, as
        -- zlib does, because they cost more time than they save.
        local stop = pos + best - 1
        if best <= 32 then
          for p = pos + 1, math.min(stop, total - 2) do
            local h2 = hash(p)
            prev[p & WMASK] = head[h2]
            head[h2] = p
          end
        end
        pos = stop + 1
      else
        local b = buf[pos & BMASK]
        nsym = nsym + 1
        syms[nsym] = -b - 1
        lfreq[b] = (lfreq[b] or 0) + 1
        pos = pos + 1
      end
    end
    lfreq[256] = 1
    local final = pos > total and 1 or 0

    local llen = code_lengths(lfreq, 286, 15)
    local dlen = code_lengths(dfreq, 30, 15)
    local nlen, ndist = 286, 30
    while nlen > 257 and llen[nlen - 1] == 0 do nlen = nlen - 1 end
    while ndist > 1 and dlen[ndist - 1] == 0 do ndist = ndist - 1 end
    if dlen[0] == 0 and ndist == 1 then dlen[0] = 1 end
    local lcode, dcode = codes(llen, nlen), codes(dlen, ndist)

    -- The code lengths, run-length coded.
    local all = {}
    for i = 0, nlen - 1 do all[#all + 1] = llen[i] end
    for i = 0, ndist - 1 do all[#all + 1] = dlen[i] end
    local rl, clfreq = {}, {}
    local i = 1
    while i <= #all do
      local v, run = all[i], 1
      while i + run <= #all and all[i + run] == v do run = run + 1 end
      local left = run
      if v == 0 then
        while left >= 11 do
          local r = math.min(left, 138)
          rl[#rl + 1] = { 18, r - 11, 7 }
          left = left - r
        end
        if left >= 3 then
          rl[#rl + 1] = { 17, left - 3, 3 }
          left = 0
        end
      else
        rl[#rl + 1] = { v }
        left = left - 1
        while left >= 3 do
          local r = math.min(left, 6)
          rl[#rl + 1] = { 16, r - 3, 2 }
          left = left - r
        end
      end
      for _ = 1, left do rl[#rl + 1] = { v } end
      i = i + run
    end
    for _, e in ipairs(rl) do clfreq[e[1]] = (clfreq[e[1]] or 0) + 1 end
    local cllen = code_lengths(clfreq, 19, 7)
    local clcode = codes(cllen, 19)
    local ncl = 19
    while ncl > 4 and cllen[CL_ORDER[ncl]] == 0 do ncl = ncl - 1 end

    put(final, 1)
    put(2, 2)
    put(nlen - 257, 5)
    put(ndist - 1, 5)
    put(ncl - 4, 4)
    for k = 1, ncl do put(cllen[CL_ORDER[k]], 3) end
    for _, e in ipairs(rl) do
      put(clcode[e[1]], cllen[e[1]])
      if e[3] then put(e[2], e[3]) end
    end
    for k = 1, nsym do
      local v = syms[k]
      if v < 0 then
        local b = -v - 1
        put(lcode[b], llen[b])
      else
        local len, d = v & 511, v >> 9
        local lc = LEN_CODE[len]
        put(lcode[lc], llen[lc])
        local le = LEN_EXTRA[lc - 256]
        if le > 0 then put(LEN_CODE_EXTRA[len], le) end
        local dc, dx = dist_code(d)
        put(dcode[dc], dlen[dc])
        local de = DIST_EXTRA[dc + 1]
        if de > 0 then put(dx, de) end
      end
    end
    put(lcode[256], llen[256])
  until pos > total
  if bitcnt > 0 then put(0, 8 - bitcnt) end
  if #bytesout > 0 then outparts[#outparts + 1] = char(table.unpack(bytesout)) end
  return concat(outparts)
end

-- Checksums ----------------------------------------------------------------

local CRC = {}
for i = 0, 255 do
  local c = i
  for _ = 1, 8 do
    if c & 1 == 1 then c = 0xEDB88320 ~ (c >> 1) else c = c >> 1 end
  end
  CRC[i] = c
end

local function crc32(s, c)
  c = (c or 0) ~ 0xFFFFFFFF
  for i = 1, #s, 4096 do
    local bytes = { byte(s, i, math.min(i + 4095, #s)) }
    for k = 1, #bytes do c = CRC[(c ~ bytes[k]) & 255] ~ (c >> 8) end
  end
  return c ~ 0xFFFFFFFF
end

local function adler32(s)
  local a, b = 1, 0
  for i = 1, #s, 4096 do
    local bytes = { byte(s, i, math.min(i + 4095, #s)) }
    for k = 1, #bytes do
      a = a + bytes[k]
      b = b + a
    end
    a, b = a % 65521, b % 65521
  end
  return (b << 16) | a
end

M.crc32 = crc32

-- PNG ----------------------------------------------------------------------

local SIGNATURE = "\137PNG\r\n\26\n"

local function u32(s, i)
  local a, b, c, d = byte(s, i, i + 3)
  return (a << 24) | (b << 16) | (c << 8) | d
end

local function paeth(a, b, c)
  local p = a + b - c
  local pa, pb, pc = math.abs(p - a), math.abs(p - b), math.abs(p - c)
  if pa <= pb and pa <= pc then return a end
  if pb <= pc then return b end
  return c
end

-- Undo the filters of one pass: raw holds h rows of 1 + stride bytes from
-- position at. Returns a table of rows, each a table of bytes, and the
-- position after.
local function unfilter(raw, at, stride, h, bpp)
  local rows = {}
  local prior = {}
  for i = 1, stride do prior[i] = 0 end
  for y = 1, h do
    local ftype = byte(raw, at)
    local line = { byte(raw, at + 1, at + stride) }
    at = at + 1 + stride
    if #line < stride then error("png: image data ends early", 0) end
    if ftype == 1 then
      for i = bpp + 1, stride do line[i] = (line[i] + line[i - bpp]) & 255 end
    elseif ftype == 2 then
      for i = 1, stride do line[i] = (line[i] + prior[i]) & 255 end
    elseif ftype == 3 then
      for i = 1, stride do
        local left = i > bpp and line[i - bpp] or 0
        line[i] = (line[i] + ((left + prior[i]) >> 1)) & 255
      end
    elseif ftype == 4 then
      for i = 1, stride do
        local left = i > bpp and line[i - bpp] or 0
        local upleft = i > bpp and prior[i - bpp] or 0
        line[i] = (line[i] + paeth(left, prior[i], upleft)) & 255
      end
    elseif ftype ~= 0 then
      error("png: bad filter type " .. tostring(ftype), 0)
    end
    rows[y] = line
    prior = line
  end
  return rows, at
end

-- Sample x (0-based) of a row as RGBA.
local function sampler(ctype, depth, palette, trns)
  local channels = ({ [0] = 1, [2] = 3, [3] = 1, [4] = 2, [6] = 4 })[ctype]
  local function sample(line, x, c) -- channel c (0-based) of pixel x
    if depth == 8 then return line[x * channels + c + 1] end
    if depth == 16 then return line[(x * channels + c) * 2 + 1] end
    local per = 8 // depth
    local b = line[x // per + 1]
    local shift = 8 - depth * (x % per + 1)
    return (b >> shift) & ((1 << depth) - 1)
  end
  local function raw16(line, x, c)
    local i = (x * channels + c) * 2 + 1
    return (line[i] << 8) | line[i + 1]
  end
  local scale = depth < 8 and 255 // ((1 << depth) - 1) or 1
  if ctype == 0 then
    return function(line, x)
      local g = sample(line, x, 0)
      local a = 255
      if trns then
        local raw = depth == 16 and raw16(line, x, 0) or g
        if raw == trns[1] then a = 0 end
      end
      g = g * scale
      return g, g, g, a
    end
  elseif ctype == 2 then
    return function(line, x)
      local a = 255
      if trns then
        local r, g, b
        if depth == 16 then
          r, g, b = raw16(line, x, 0), raw16(line, x, 1), raw16(line, x, 2)
        else
          r, g, b = sample(line, x, 0), sample(line, x, 1), sample(line, x, 2)
        end
        if r == trns[1] and g == trns[2] and b == trns[3] then a = 0 end
      end
      return sample(line, x, 0), sample(line, x, 1), sample(line, x, 2), a
    end
  elseif ctype == 3 then
    return function(line, x)
      local i = sample(line, x, 0)
      local p = palette[i] or error("png: palette index out of range", 0)
      return p[1], p[2], p[3], trns and trns[i + 1] or 255
    end
  elseif ctype == 4 then
    return function(line, x)
      local g = sample(line, x, 0)
      return g, g, g, sample(line, x, 1)
    end
  else
    return function(line, x)
      return sample(line, x, 0), sample(line, x, 1), sample(line, x, 2), sample(line, x, 3)
    end
  end
end

function M.decode(bytes)
  if bytes:sub(1, 8) ~= SIGNATURE then return nil, "png: not a PNG" end
  local at = 9
  local w, h, depth, ctype, interlace
  local palette, trns
  local idat = {}
  while at + 7 <= #bytes do
    local len = u32(bytes, at)
    local kind = bytes:sub(at + 4, at + 7)
    local body = bytes:sub(at + 8, at + 7 + len)
    at = at + 12 + len
    if kind == "IHDR" then
      w, h = u32(body, 1), u32(body, 5)
      depth, ctype = byte(body, 9), byte(body, 10)
      interlace = byte(body, 13)
    elseif kind == "PLTE" then
      palette = {}
      for i = 0, len // 3 - 1 do palette[i] = { byte(body, i * 3 + 1, i * 3 + 3) } end
    elseif kind == "tRNS" then
      if ctype == 3 then
        trns = { byte(body, 1, len) }
      elseif ctype == 0 then
        trns = { u32("\0\0" .. body, 1) }
      elseif ctype == 2 then
        local p = "\0\0" .. body:sub(1, 2) .. "\0\0" .. body:sub(3, 4) .. "\0\0" .. body:sub(5, 6)
        trns = { u32(p, 1), u32(p, 5), u32(p, 9) }
      end
    elseif kind == "IDAT" then
      idat[#idat + 1] = body
    elseif kind == "IEND" then
      break
    end
  end
  if not w then return nil, "png: no IHDR" end
  if w == 0 or h == 0 then return nil, "png: empty image" end
  if ctype == 3 and not palette then return nil, "png: palette image without PLTE" end
  local channels = ({ [0] = 1, [2] = 3, [3] = 1, [4] = 2, [6] = 4 })[ctype]
  if not channels then return nil, "png: bad colour type" end
  local z = concat(idat)
  local raw, err = M.inflate(z, 3) -- skip the zlib header
  if not raw then return nil, err end
  local bits_pp = channels * depth
  local bpp = math.max(1, bits_pp // 8)
  local get = sampler(ctype, depth, palette, trns)

  local ok, result = pcall(function()
    -- The common case, RGBA8 with no interlacing: rows are the pixels.
    if ctype == 6 and depth == 8 and interlace == 0 then
      local rows = unfilter(raw, 1, w * 4, h, 4)
      local lines = {}
      for y = 1, h do
        local line, parts = rows[y], {}
        for i = 1, #line, 4096 do parts[#parts + 1] = char(table.unpack(line, i, math.min(i + 4095, #line))) end
        lines[y] = concat(parts)
      end
      return concat(lines)
    end
    local px = {} -- px[y][x] = packed RGBA, 1-based
    local passes
    if interlace == 1 then
      passes = {
        { 0, 0, 8, 8 }, { 4, 0, 8, 8 }, { 0, 4, 4, 8 }, { 2, 0, 4, 4 },
        { 0, 2, 2, 4 }, { 1, 0, 2, 2 }, { 0, 1, 1, 2 },
      }
    else
      passes = { { 0, 0, 1, 1 } }
    end
    local pos = 1
    local out = {}
    for y = 1, h do out[y] = {} end
    for _, p in ipairs(passes) do
      local x0, y0, dx, dy = p[1], p[2], p[3], p[4]
      local pw = (w - x0 + dx - 1) // dx
      local ph = (h - y0 + dy - 1) // dy
      if pw > 0 and ph > 0 then
        local stride = (pw * bits_pp + 7) // 8
        local rows
        rows, pos = unfilter(raw, pos, stride, ph, bpp)
        for ry = 1, ph do
          local line = rows[ry]
          local orow = out[y0 + (ry - 1) * dy + 1]
          for rx = 0, pw - 1 do
            local r, g, b, a = get(line, rx)
            orow[x0 + rx * dx + 1] = char(r, g, b, a)
          end
        end
      end
    end
    for y = 1, h do px[y] = concat(out[y]) end
    return concat(px)
  end)
  if not ok then return nil, result end
  return { width = w, height = h, rgba = result }
end

local function chunk(kind, body)
  return (">I4"):pack(#body) .. kind .. body .. (">I4"):pack(crc32(kind .. body))
end

-- Encode an RGBA8 image. Each row gets the filter, none or up, that leaves
-- it the fewest distinct-looking bytes (the sum-of-magnitudes rule).
function M.encode(img, effort)
  local w, h, rgba = img.width, img.height, img.rgba
  local stride = w * 4
  local rows = {}
  local prior
  for y = 0, h - 1 do
    local line = rgba:sub(y * stride + 1, (y + 1) * stride)
    local chosen = "\0" .. line
    if prior then
      local a = { byte(line, 1, -1) }
      local b = { byte(prior, 1, -1) }
      local none, up = 0, 0
      local d = {}
      for i = 1, #a do
        local v = (a[i] - b[i]) & 255
        d[i] = v
        none = none + (a[i] < 128 and a[i] or 256 - a[i])
        up = up + (v < 128 and v or 256 - v)
      end
      if up < none then
        local parts = { "\2" }
        for i = 1, #d, 4096 do parts[#parts + 1] = char(table.unpack(d, i, math.min(i + 4095, #d))) end
        chosen = concat(parts)
      end
    end
    rows[#rows + 1] = chosen
    prior = line
  end
  local raw = concat(rows)
  local z = "\120\218" .. M.deflate(raw, effort) .. (">I4"):pack(adler32(raw))
  local ihdr = (">I4I4BBBBB"):pack(w, h, 8, 6, 0, 0, 0)
  return SIGNATURE .. chunk("IHDR", ihdr) .. chunk("IDAT", z) .. chunk("IEND", "")
end

return M
