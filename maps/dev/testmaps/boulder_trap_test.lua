-- Creates boulders based on input parameters.
require("/scripts/bouldertrap")

local me = event.me
local x, y, dir, nrof = string.match(event.options, "(%d+) (%d+) (%d+) (%d+)")

print(x, y, dir, nrof)

CreateBoulders(tonumber(nrof), event.me.map, tonumber(x), tonumber(y), tonumber(dir))
