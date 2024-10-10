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

    local top = ds:Get(mapset)
    local new_top = {}
    local change = false
    local pos = 1
    local max_pos = 10
    local found = false -- flag to prevent adding a player in empty list, if he is in before

    if top ~= nil then
        for pos, entry in ipairs(top) do
            if pos <= max_pos then -- only compare allowed amount of entries

                if player.name == entry.name then
                    found = true
                end

                if change == true then
                    -- we have added our player to list, no need to check this twice
                    -- we only need to copy the rest of the list
                    -- we also filter out all lower places with this playername
                    if player.name ~= entry.name then
                        table.insert(new_top, entry)
                    else
                        -- filter out this name
                        -- we get one more free place
                        max_pos = max_pos + 1
                    end
                else
                    -- player is not higher than this one - keep the old entry
                    if tier <= entry.tier then
                        table.insert(new_top, entry)
                    else
                        -- player is higher than this one - insert the new entry
                        table.insert(new_top, {name = player.name, tier = tier})
                        change = true

                        -- and insert the old, but only if it's not another
                        -- entry for the same player
                        if player.name ~= entry.name then
                            table.insert(new_top, entry)
                            -- adjust max_pos, this means in a full populated list, the last entry is no more
                            max_pos = max_pos - 1
                        end

                        -- don't spam - only announce the highest-tier player, and
                        -- only when they complete every 5 tiers.
                        if pos == 1 and math.mod(tier, 5) == 0 then
                            player:ChannelMsg("PA", "is the first player to reach |" ..
                                npc.map.name .. "| tier |" .. tostring(tier) .. "|!",
                                game.CHANNEL_MODE_EMOTE)
                        end
                    end
                end
            end
        end

        if not change and pos <= max_pos then
            -- player is not higher than any of the top players, but there's room
            -- for them in the list, but only enter this player, if he is not in list before
            if found == false then
                table.insert(new_top, {name = player.name, tier = tier})
                change = true
            end
        end
    else
        -- first player to complete this dungeon - guaranteed #1
        table.insert(new_top, {name = player.name, tier = tier})
        change = true

        player:ChannelMsg("PA", "is the first player to complete |" ..
                        npc.map.name .. "|!", game.CHANNEL_MODE_EMOTE)
    end

    if change then
        ds:Set(mapset, new_top)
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
