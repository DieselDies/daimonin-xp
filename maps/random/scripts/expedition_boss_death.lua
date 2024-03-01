-------------------------------------------------------------------------------
-- expedition_boss_death.lua | Event
-- DEATH on the final boss mob of any expedition
--
-- This handles incrementing the player or party's tier in the dungeon, and
-- creating the exit portal for them to leave.
-- NOTE: Since the exit portal is placed at the spawn point of the boss,
-- the boss cannot spawn at a location which may be inaccessible.
-------------------------------------------------------------------------------

local npc = event.me
local ds = DataStore("random_dungeons")
local seed = string.match(npc.map.path, ".+\$(%d+)\$.*$")
local mapset = string.match(npc.map.path, "\$random\$(.-)\$.*$")
local data = ds:Get(seed)

-- map was directly accessed (e.g. /goto)
if data == nil then
    return
end

for _, name in data.players do
    local pl = game:FindPlayer(name)

    if pl ~= nil then
        local pds = DataStore("random_dungeons", pl)
        pds:Set("current_dungeon", nil)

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
    e_x .. "\nsp " .. e_y .. "\nwalk_on 0\nlast_eat 1\nend")

local owner = nil

for obj in obj_inventory(npc) do
    if obj.type == game.TYPE_SPAWN_POINT_INFO then
        owner = obj.owner
        break
    end
end

exit:SetPosition(owner.map, owner.x, owner.y, game.OVERLAY_FIXED)
