-------------------------------------------------------------------------------
-- expedition_timer.lua | Event
-- TRIGGER on a timer created when a player queues an expedition
--
-- Calculates the difficulty of the map to place players on, then finds an
-- unused dungeon from the datastore to place them on. In the event of failure,
-- the timer will be destroyed and the datastore will be reset.
-- In the event of success, the map will be loaded and all players on the
-- same tile as the timer will be teleported there.
-------------------------------------------------------------------------------

local me = event.me
local rdg_setup_ds = DataStore("random_dungeon_setup")
rdg_setup_ds:SetPersistence(false)
local mapset = rdg_setup_ds:Get(me.name)
local gds = DataStore("random_dungeons")
local players = {}
local highest_group_tier = 1
local highest_player_level = 1
local solo_tier = 1
local mod_tier

-- Clear all our setup info first to prevent the NPC from being locked up
-- if this script crashes.
me:Remove()
rdg_setup_ds:Set(me.name, nil)

if mapset == nil then
    game:Log(game.LOG_INFO, "RDG: Unable to retrieve mapset ID.")
    return
end

-- Loop through all players on the magic square, and use those players to
-- calculate difficulty and tier of the dungeon to be loaded. While we're here,
-- we also handle players who did not complete their last dungeon.
for obj in map_objects(me.map, me.x, me.y) do
    if obj.type == game.TYPE_PLAYER then
        local pds = DataStore("random_dungeons", obj)

        -- If the player is still assigned to a dungeon and they're trying to
        -- enter a new one, it must mean they failed to complete the last one.
        -- This is because the boss death script sets this value to nil.

        -- This punish is no fun for players, loosing for example 42 tier levels on a fail (also on server crash)
        -- I deactivate this ...
        --[[if pds:Get("current_dungeon") ~= nil then
            if pds:Get("current_party") == "solo" then
                pds:Set("solo_tier", 1)
            else
                pds:Set("group_tier", 1)
            end
        end]]

        local group_tier = pds:Get("group_tier") or 1
        solo_tier = pds:Get("solo_tier") or 1
        table.insert(players, obj)

        -- doing it this way allows smooth continuation of groups, so as players
        -- join and leave the party the party's progress will continue to increase.
        if group_tier > highest_group_tier then
            highest_group_tier = group_tier
        end

        -- don't let players cheat by draining their level
        local level = obj.level
        local drain = obj:CheckInventory(game.FNO_MODE_INV_ONLY, "drain")
        if drain ~= nil then
            level = level + drain.level
        end

        if level > highest_player_level then
            highest_player_level = level
        end
    end
end

if table.getn(players) == 0 then
    game:Log(game.LOG_INFO, "RDG: Attempted to load dungeon without players.")
    return
elseif table.getn(players) == 1 then
    mod_tier = solo_tier
    game:Log(game.LOG_INFO, "RDG: Prepare to load random dungeon (solo) at tier: " .. mod_tier)
else
    mod_tier = highest_group_tier
    game:Log(game.LOG_INFO, "RDG: Prepare to load random dungeon (group) at tier: " .. mod_tier)
end

local dds = DataStore("dungeon_list")
local list = dds:Get("dungeons")
local start_x, start_y, start_map, seed

for s, dungeon in pairs(list[mapset]) do
    if type(dungeon) == "table" and
        dungeon.used ~= true and
        start_map == nil then

        dungeon.used = true
        start_x = dungeon.start_x
        start_y = dungeon.start_y
        start_map = dungeon.start_map
        seed = s
        list[mapset][s] = nil
    end
end

if start_map == nil then
    game:Log(game.LOG_INFO, "RDG: No random dungeons available for use!")
    return
end

dds:Set("dungeons", list)
DataStore.Save("dungeon_list", true)

local path = "/random/" .. mapset .. "/" .. tostring(seed) .. "/" .. start_map
local map = players[1]:StartNewInstance(path, 0, game.MAP_NEW, highest_player_level)
local player_names = {}

if map ~= nil then
    -- finally place all players at the start of the dungeon
    for _, player in ipairs(players) do
        table.insert(player_names, player.name)
        player:SetPosition(map, start_x, start_y)

        if table.getn(players) == 1 then
            player:Write("Expedition map: ~" .. mapset .. "~ solo tier: ~" .. tostring(mod_tier) .. "~")
        else
            player:Write("Expedition map: ~" .. mapset .. "~ party tier: ~" .. tostring(mod_tier) .. "~")
        end

        -- store the current dungeon and party type for each player
        -- this is used to keep track of when players fail dungeons.
        local pds = DataStore("random_dungeons", player)
        pds:Set("current_dungeon", tostring(seed))
        pds:Set("current_party", table.getn(players) == 1 and "solo" or "group")
    end

    game:Log(game.LOG_INFO, "RDG: Loaded expedition instance: " .. tostring(table.getn(players)) ..
    " players. Base tier: " .. tostring(highest_player_level) .. " Tier mod: " .. tostring(mod_tier))

    -- store info which will be needed inside the dungeon
    gds:Set(tostring(seed), {tier = mod_tier, exit = me.title, players = player_names})
end
