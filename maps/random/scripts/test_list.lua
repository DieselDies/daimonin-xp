-- script to test the update_leaderboard list logic
-- script is a little different, it works with parameter name instead player.name
-- focus is to see if all the inserts and removes are working correctly

local player = event.activator
local npc = event.me

require("interface_builder")
local ib = InterfaceBuilder()

local function topicDefault()
    ib:SetMsg("Current list: \n\n")
    local ds = DataStore("listtest")
    local list = ds:Get("list")
    if list ~= nil then
        for pos, entry in ipairs(list) do
            ib:AddMsg(tostring(pos) .. ". " .. entry.name .. " - tier " .. tostring(entry.tier) .. "\n")
        end
    else
        ib:AddMsg("empty list\n")
    end

    ib:AddMsg("\n\n|type - > name tier|\n\n")
    ib:AddMsg("to simulate name has finished this tier in dungeons")
end

local function topicAdd(name, tier)
    if name ~= nil and tier ~= nil then
        tier = tonumber(tier)
        if tier > 0 then
--
    local ds = DataStore("listtest")
    local list = ds:Get("list")
    local max_pos = 10 -- max entries
    local mem_pos -- remember pos at end of a loop iteration
    local in_list = false -- flag to prevent adding a player double ranked in list
    local change = false -- flag to trigger a datastore write
    local msg_pos = 0 -- remember pos for pa message
    if list ~= nil then
        for pos, entry in ipairs(list) do
            if in_list == false and tier > entry.tier then
                table.insert(list, pos, {name = name, tier = tier})                      -- player.name
                -- this insert data at this pos AND increments the size of the array
                in_list = true
                change = true
                msg_pos = pos
            elseif pos > max_pos then
                table.remove(list) -- no need to remove exactly this position
                -- we want remove all behind this, so we can also remove last entry
                change = true
                pos = pos - 1
            elseif name == entry.name then                                                -- player.name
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
            table.insert(list, {name = name, tier = tier}) -- insert at last position     -- player.name
            change = true
            msg_pos = mem_pos + 1
        end
    else -- first player to complete this dungeon
        list = {}
        table.insert(list, {name = name, tier = tier})                                    -- player.name
        change = true
        msg_pos = 1
    end

    -- modified output for this test scenario
    if msg_pos == 1 then
        player:ChannelMsg("PA", ": " .. name .. " " .. "is the first player to reach |" ..
            npc.map.name .. "| tier |" .. tostring(tier) .. "|!",
            game.CHANNEL_MODE_EMOTE)
    elseif msg_pos > 1 then
        player:ChannelMsg("PA", ": " .. name .. " " .. "reaches position |" .. tostring(msg_pos) .. "| in |" ..
            npc.map.name .. "| at tier |" .. tostring(tier) .. "|!",
            game.CHANNEL_MODE_EMOTE)
    end

    if change then
        ds:Set("list", list)
    end
--

        end
    end
    topicDefault()
end

require("topic_list")
tl = TopicList()
tl:AddGreeting(nil, topicDefault)
tl:SetDefault(topicDefault)
tl:AddTopics("(.*) (%d+)", topicAdd)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
