-------------------------------------------------------------------------------
-- expedition_spawn.lua | Event
-- APPLY on any mob in Expedition maps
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
local seed = string.match(npc.map.path, ".+/(%d+)/.*$")
local data = ds:Get(seed)

-- map was directly accessed, so no ds info
if data == nil then
    return
end

local tier = data.tier

require("/random/scripts/buff_mob")

if spawn.name == "spawn point" then
    for obj in obj_inventory(spawn) do
        if obj.type == game.TYPE_SPAWN_POINT_MOB then
            buff_mob(obj, tier)
        end
    end

    spawn.name = "spawn point (updated)"
    spawn.speed = 1
    spawn.last_grace = 1

    event.returnvalue = 1
    return
else
    -- Disable the spawn point
    spawn.speed = 0
end
