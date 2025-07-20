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
local data

if event.options == "testing" then
    npc.max_hitpoints = 1
    data = { tier = 50}
else
    local ds = DataStore("random_dungeons")
    local seed = string.match(npc.map.path, ".+\$(%d+)\$.*$")
    data = ds:Get(seed)
end

-- map was directly accessed, so no ds info
if data == nil or not spawn then
    return
end

-- add the mod tier to the base exp
npc.experience = npc.experience + data.tier

require("/random/scripts/buff_list")
require("/random/scripts/treasure_option")
local buffstr = ""
local next_po2 = 1
local treasures = {}

for i = 1, data.tier do
    local additional_treasure = math.random(next_po2 / 2, next_po2)
    buffstr = buffstr .. RDGBuffs[math.random(1, table.getn(RDGBuffs))] .. ";"

    if i == next_po2 or additional_treasure <= i then
        local new = TreasureOption.Static[math.random(table.getn(TreasureOption.Static))]
        table.insert(treasures, TreasureOption:New(unpack(new)))

        if additional_treasure <= i then
            next_po2 = next_po2 * 2
        end
    else
        treasures[math.random(table.getn(treasures))]:AddPoints()
    end
end

for _, treasure in ipairs(treasures) do
    npc:CreateTreasureInside(tostring(treasure))
end

if spawn.name ~= "updated" then
    spawn:AddMobMasks(buffstr)
    spawn.name = "updated"
end
