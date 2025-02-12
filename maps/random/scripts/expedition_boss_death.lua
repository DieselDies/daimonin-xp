-------------------------------------------------------------------------------
-- expedition_boss_death.lua | Event
-- DEATH on the final boss mob of any expedition
--
-- This handles incrementing the player or party's tier in the dungeon, and
-- creating the exit portal for them to leave.
-- We also keep the leaderboards updated here.
-- NOTE: Since the exit portal is placed at the spawn point of the boss,
-- the boss cannot spawn at a location which may be inaccessible.
-------------------------------------------------------------------------------
local npc = event.me
local ds = DataStore("random_dungeons")
local seed = string.match(npc.map.path, ".+\$(%d+)\$.*$")
local mapset = string.match(npc.map.path, "\$random\$(.-)\$.*$")
local data = ds:Get(seed)
ds:Set(seed, nil) -- remove this dungeon from the datastore to keep the file size small

-- map was directly accessed (e.g. /goto)
if data == nil then
    return
end

local function update_leaderboards(player, tier)
    -- only care about players in high-level dungeons
    if npc.map.difficulty < game.MAXLEVEL - 10 then
        return
    end

    local list = ds:Get(mapset) -- get current list
    local max_pos = 10 -- max allowed entries
    local mem_pos -- remember pos at end of a loop iteration
    local in_list = false -- flag to prevent adding a player double ranked in list
    local change = false -- flag to trigger a datastore write
    local msg_pos = 0 -- remember pos for pa message
    if list ~= nil then
        for pos, entry in ipairs(list) do
            if in_list == false and tier > entry.tier then
                table.insert(list, pos, {name = player.name, tier = tier})
                -- this insert data at this pos AND increments the size of the array
                in_list = true
                change = true
                msg_pos = pos
            elseif pos > max_pos then
                table.remove(list) -- no need to remove exactly this position
                -- we want remove all behind this, so we can also remove last entry
                change = true
                pos = pos - 1
            elseif player.name == entry.name then
                if in_list == true then
                    table.remove(list, pos) -- remove double rank
                    change = true
                    pos = pos - 1
                else
                    in_list = true -- prevent double ranking
                end
            end
            mem_pos = pos -- remember this pos, before we reach end of loop and pos goes nil
        end
        -- all others are higher tier, but there is place in list
        if in_list == false and mem_pos < max_pos then
            table.insert(list, {name = player.name, tier = tier}) -- insert at last position
            change = true
            msg_pos = mem_pos + 1
        end
    else -- first player to complete this dungeon
        list = {}
        table.insert(list, {name = player.name, tier = tier})
        change = true
        msg_pos = 1
    end

    if msg_pos == 1 then
        player:ChannelMsg("PA", "is the first player to reach |" ..
            npc.map.name .. "| tier |" .. tostring(tier) .. "|!",
            game.CHANNEL_MODE_EMOTE)
    elseif msg_pos > 1 then
        player:ChannelMsg("PA", "reaches position |" .. tostring(msg_pos) .. "| in |" ..
            npc.map.name .. "| at tier |" .. tostring(tier) .. "|!",
            game.CHANNEL_MODE_EMOTE)
    end

    if change then
        ds:Set(mapset, list)
    end
end

-- Find the highest tier in group
local highest_tier = 1
if table.getn(data.players) > 1 then

    for _, name in data.players do
        local pl = game:FindPlayer(name)

        if pl ~= nil then
            local pds = DataStore("random_dungeons", pl)
            local tier = pds:Get("group_tier") or 1

            if tier > highest_tier then
                highest_tier = tier
            end
        end
    end
end

-- Raise the tier of each player
-- If in group raise to the tier they are in and not only + 1
for _, name in data.players do
    local pl = game:FindPlayer(name)

    if pl ~= nil then
        local pds = DataStore("random_dungeons", pl)
        pds:Set("current_dungeon", nil)

        if table.getn(data.players) > 1 then
            local tier = highest_tier
            -- local tier = pds:Get("group_tier") or 1
            pds:Set("group_tier", tier + 1)
        else
            local tier = pds:Get("solo_tier") or 1
            pds:Set("solo_tier", tier + 1)

            update_leaderboards(pl, tier)
        end
    end
end

-- Create the exit portal
local e_map, e_x, e_y = string.match(data.exit, "(.-) (%d-),(%d+)")
local exit = game:LoadObject("arch exit\nslaying " .. e_map .. "\nhp " ..
    e_x .. "\nsp " .. e_y .. "\nwalk_on 0\nlast_eat 1\nend")

-- Find where to put the exit portal
local spawn = nil
for obj in obj_inventory(npc) do
    if obj.type == game.TYPE_SPAWN_POINT_INFO then
        spawn = obj.owner
        break
    end
end

if spawn then
    spawn.speed = 0
   exit:SetPosition(spawn.map, spawn.x, spawn.y, game.OVERLAY_FIXED)
else
    game:Log(game.LOG_INFO, "RDG: Unable to find boss spawn point. Falling back to boss location.")
    exit:SetPosition(npc.map, npc.x, npc.y, game.OVERLAY_FIXED)
end
