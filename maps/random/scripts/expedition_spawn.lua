-------------------------------------------------------------------------------
-- expedition_spawn.lua | Event
-- PRESPAWN event on any mob in Expeditions (procedural dungeons)
--
-- When a mob is spawned in an Expedition, it is given a set of buffs randomly
-- chosen based on dungeon tier, and a treasurelist call is made to add loot
-- based on dungeon tier. Treasures generated this way are not guaranteed to
-- drop anything, because we can use standard treasurelist calls including drop
-- chance, artifact chance, treasure style, etc.
--
-- The spawn point is also disabled to encourage players to progress to higher
-- difficulty tiers, rather than safely farming the same tier repeatedly.
--
-- TODO: It is possible that calling CreateTreasureInside so frequently could
-- have a large performance penalty. If this is the case, we can combine
-- treasurelist calls to the same treasurelist into 1 call with higher drop chance.
-------------------------------------------------------------------------------

local spawn = event.me
local npc = event.activator
local ds = DataStore("random_dungeons")
local seed = string.match(npc.map.path, ".+\$(%d+)\$.*$")
local data = ds:Get(seed)

-- map was directly accessed, so no ds info
if data == nil or not spawn then
    return
end

-- add the mod tier to the base exp
npc.experience = npc.experience + data.tier

require("/random/scripts/buff_list")
local buffstr = ""

for i = 1, data.tier do
    buffstr = buffstr .. RDGBuffs[math.random(1, table.getn(RDGBuffs))] .. ";"
    npc:CreateTreasureInside(RDGTreasures[math.random(1, table.getn(RDGTreasures))])
end

if spawn.name ~= "updated" then
    spawn:AddMobMasks(buffstr)
    spawn.name = "updated"
end
