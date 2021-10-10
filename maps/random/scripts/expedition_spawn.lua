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
    event.returnvalue = 1
    for obj in obj_inventory(spawn) do
        if obj.type == game.TYPE_SPAWN_POINT_MOB then
            buff_mob(obj, tier)
        end
    end

    local speed_old = spawn.speed
    local lg_old = spawn.last_grace

    if spawn.name == "spawn point" then
        spawn.name = "spawn point (updated)"

        local map = spawn.map
        local x = spawn.x
        local y = spawn.y

        event.returnvalue = 1

        -- Dunno why, but the mob has to be re-placed upon the map.
        npc:SetPosition(map, x, y)

        -- Give the spawn point time to spawn the mob.
        coroutine.yield(0.05)

        -- Delete the spawn point - It is no longer needed as more will be created as needed.
        spawn:Remove()

        npc:Fix()
        return
    end

    spawn.speed = 1
    spawn.last_grace = 1

    coroutine.yield(0.5)

    if game:IsValid(spawn) then
        spawn.speed = speed_old
        spawn.last_grace = lg_old
    end
end