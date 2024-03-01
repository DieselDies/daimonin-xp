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
local gds = DataStore("random_dungeons")
local rdg_setup_ds = DataStore("random_dungeon_setup")
rdg_setup_ds:SetPersistence(false)
local mapset = rdg_setup_ds:Get(me.name)
local players = {}
local highest_group_tier = 1
local highest_level_player
local solo_tier = 1

local function fail(msg)
    game:Log(game.LOG_INFO, msg)
    rdg_setup_ds:Set(me.name, nil)
    me:Remove()
end

if mapset == nil then
    fail("RDG: Unable to retrieve mapset ID.")
    return
end

for obj in map_objects(me.map, me.x, me.y) do
    if obj.type == game.TYPE_PLAYER then
        local pds = DataStore("random_dungeons", obj)
        local group_tier = pds:Get("group_tier") or 1

        -- If the player is still assigned to a dungeon and they're trying to
        -- enter a new one, it must mean they failed to complete the last one.
        -- This is because the boss death script sets this value to nil.
        if pds:Get("current_dungeon") ~= nil then
            if pds:Get("current_party") == "solo" then
                pds:Set("solo_tier", 1)
            else
                pds:Set("group_tier", 1)
            end
        end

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

        if highest_level_player == nil or level > highest_level_player.level then
            highest_level_player = obj
            event.me:Say(tostring(highest_level_player.level))
        end 
    end
end

if table.getn(players) == 0 then
    fail("RDG: Attempted to load dungeon without players.")
    return
end

local mod_tier

if table.getn(players) == 1 then
    mod_tier = solo_tier
    game:Log(game.LOG_INFO, "Prepare to load random dungeon (solo) at tier: " .. mod_tier)
else
    mod_tier = highest_group_tier
    game:Log(game.LOG_INFO, "Prepare to load random dungeon (group) at tier: " .. mod_tier)
end

local base_difficulties = 30
--local difficulty = math.ceil(highest_level_player.level / (110 / base_difficulties))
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
    fail("RDG: No random dungeons available for use!")
    return
end

dds:Set("dungeons", list)
DataStore.Save("dungeon_list", true)

local path = "/random/" .. mapset .. "/" .. tostring(seed) .. "/" .. start_map
local map = highest_level_player:StartNewInstance(path, 0, game.MAP_NEW, highest_level_player.level)
local player_names = {}

if map ~= nil then
    -- finally place all players at the start of the dungeon
    for _, player in ipairs(players) do
        table.insert(player_names, player.name)
        player:SetPosition(map, start_x, start_y)
    end

    game:Log(game.LOG_INFO, "Loaded expedition instance: " .. table.getn(players) .. 
    " players. Base tier: " .. highest_level_player.level .. " Tier mod: " .. mod_tier)

    -- store info which will be needed inside the dungeon
    gds:Set(tostring(seed), {tier = mod_tier, exit = me.title, players = player_names})
end

rdg_setup_ds:Set(me.name, nil)
me:Remove()