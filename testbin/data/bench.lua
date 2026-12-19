local n = tonumber(arg[1]) or 1
local function fib(k) if k < 2 then return k end return fib(k - 1) + fib(k - 2) end
local t0 = os.clock()
local r = fib(24 + n)
local t = {}
for i = 1, 200000 * n do t[i] = tostring(i):rep(2) end
local s = 0
for i = 1, #t do s = s + #t[i] end
table.sort(t)
local words = {}
for w in (("the quick brown fox jumps over the lazy dog "):rep(20000)):gmatch("%a+") do
  words[w] = (words[w] or 0) + 1
end
local ok, err = pcall(function() error({code = 42}) end)
print(r, s, t[1], t[#t], words.the, words.fox, ok, err.code)
io.stderr:write(string.format("lua %.3fs\n", os.clock() - t0))
