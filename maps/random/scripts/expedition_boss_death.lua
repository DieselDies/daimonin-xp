-------------------------------------------------------------------------------
-- expedition_boss_death.lua | Event
-- DEATH on the final boss mob of any expedition map
--
-- This handles giving the boss mob a scroll of the same map, 1 tier higher
-- to the player. Additionally, it will create an apply-able exit near where
-- the boss died.
-------------------------------------------------------------------------------

local npc = event.me
local ds = DataStore("random_dungeons")
local seed = string.match(npc.map.path, ".+/(%d+)/.*$")
local mapset = string.match(npc.map.path, "/random/(.-)/.*$")
local data = ds:Get(seed)

-- map was directly accessed (e.g. /goto)
if data == nil then
    return
end

for _, name in data.players do
    local pl = game:FindPlayer(name)

    if pl ~= nil then
        local pds = DataStore("random_dungeons", pl)

        if table.getn(data.players) > 1 then
            local tier = pds:Get("group_tier") or 1
            pds:Set("group_tier", tier + 1)
        else
            local tier = pds:Get("solo_tier") or 1
            pds:Set("solo_tier", tier + 1)
        end
    end
end

local e_map, e_x, e_y = string.match(data.exit, "(.-) (%d-),(%d+)")
local exit = game:LoadObject("arch exit\nslaying " .. e_map .. "\nhp " ..
    e_x .. "\nsp " .. e_y .. "\nwalk_on 0\nend")

local owner = nil

for obj in obj_inventory(npc) do
    if obj.type == game.TYPE_SPAWN_POINT_INFO then
        owner = obj.owner
        break
    end
end

exit:SetPosition(owner.map, owner.x, owner.y, game.OVERLAY_FIXED)
