-------------------------------------------------------------------------------
-- expedition_spawn.lua | Event
-- PRESPAWN event on any mob in Expeditions (procedural dungeons)
--
-- When a mob attempts to spawn, the spawn will be cancelled and buffs will be
-- applied to the spawn point mob within the spawn point. The spawn point is
-- then renamed and the renamed spawn point will bypass this process.
-- After the mob is updated, the spawn point is configured to spawn again
-- on the next tick. After a 0.5 sec delay, the spawn point's speed and
-- chance to spawn are reverted to normal values.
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

local tier = data.tier

require("/random/scripts/buff_list")
local buffstr = ""

for i = 1, tier do
    buffstr = buffstr .. RDGBuffs[math.random(1, table.getn(RDGBuffs))] .. ";"
    npc:CreateTreasureInside(RDGTreasures[math.random(1, table.getn(RDGTreasures))])
end

spawn:AddMobMasks(buffstr)
spawn.speed = 0
