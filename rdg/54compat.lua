--------------------------------------------------
-- Love currently uses Lua 5.1, which relies on functions deprecated
-- in 5.2 onward. This file is used to ensure compatibility between
-- 5.1 and the latest Lua version.
-- See bitcompat.lua for reasoning why bitcompat.lua is separate
--------------------------------------------------
bit = bit or bit32 or require("bitcompat")
table.unpack = table.unpack or unpack

if table.getn == nil then
    table.getn = require("table_getn")
end

local _, _, version = string.find(_VERSION, "Lua (%d+%.%d+)")
if tonumber(version) < 5.4 then
    local old = math.randomseed
    math.randomseed = function(x)
        return old(x + 12)
    end
end