-- example27.lua
-- this example links the QuestAPI not directly to 'hello', we link it only to 'quest' topic
-- we use qa:GetSummary to build a small interactive hello topic
-- this is less micro and can easy handle multi quest npc's without scripters are falling in chains of micro logics

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

questList =
{
    {
        name = "test3",
        type = game.QUEST_NORMAL,

        on_finish = function()
        ib:SetMsg("You made it, here is your reward.")
        ib:SetCoins(50, 0, 0, 0)
        player:AddMoney(50, 0, 0, 0)
        end
    }
}

local qa = QuestAPI(ib, questList)

local function topicDefault()
    -- in this topic example we always show quest as a side link
    -- it makes no sense to show this not, when players can also bypass a non showed link via /talk quest

    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.^^quest^")

    local summary = qa:GetSummary(player)
    -- summary = { total , done , solved , active , available , locked , hidden , errors  }
    -- we ignore summary.errors here, to catch invalid quest list definitions is not the goal of this topic handler
    -- we log this in server logs
    -- but the scripter can check summary.errors at pre develepment stage, when he run in problems

    if summary.solved > 0 then
        ib:AddMsg("\n\nI see. You have finished a quest for me.")
        ib:AddLink("Quest", "quest")
    elseif summary.available > 0 then
        ib:AddMsg("\n\nPerhaps you can help me and do a quest for me?")
        ib:AddLink("Quest", "quest")
    elseif summary.locked > 0 then
        ib:AddMsg("\n\nHm. You are to weak. Come back later for a quest.")
        ib:AddLink("Quest", "quest")
    elseif summary.done > 0 then
        ib:AddMsg("\n\nThanks again for helping me.")
    end
end

local tm = TopicManager(topicDefault)
qa:RegisterTopics(tm)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
