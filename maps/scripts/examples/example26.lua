-- example26.lua
-- this example links the QuestAPI not directly to 'hello', we link it only to 'quest' topic
-- additionally we use the lua plugin function player:GetQuest to get infos about the quest status. so we can micro more the dialog
-- this can be extended to build a quest npc completly without using QuestAPI (or the older questbuilder, questmanager)
-- but makes things more and more micro work
-- also when it comes to add a quest to player inventory with a functional quest->msg description, building this without api is more complex
-- beside this classic way of handling the quest flow and micro all topic dialogs works fine on one quest npc's
-- it blows up on multi quest npc's
-- adding at each dialog multiply logic checks for multiply quests with multiply quest stats will fast destroy the fun to build an npc
-- this is reason quest api delivers a meta info object, when it comes to multiply quests in one npc
-- so the scripter can react a little more micro using this meta info object, but let keep the main quest handling done by the api
-- see example27.lua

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
        name = "test2",
        type = game.QUEST_NORMAL,

        on_finish = function()
        ib:SetMsg("You made it, here is your reward.")
        ib:SetCoins(50, 0, 0, 0)
        player:AddMoney(50, 0, 0, 0)
        end
    }
}

local qa = QuestAPI(ib, questList)

local q_obj, q_stat = player:GetQuest("test2")

local function topicDefault()
    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.^^quest^\n\n")
    
    if q_stat == game.QSTAT_DONE then
        ib:AddMsg("Thanks again for helping me on that quest.")
    elseif q_stat == game.QSTAT_SOLVED then
        ib:AddMsg("Ah you maid it.")
        ib:AddLink("Finish quest", "quest 1 finish")
    elseif q_stat == game.QSTAT_ACTIVE then   
        ib:AddMsg("Please progress on that quest.")
    else
        ib:AddMsg("Perhaps you can help me on a small quest?")
        ib:AddLink("Start quest", "quest 1 start")
    end     
end

local tm = TopicManager(topicDefault)
qa:RegisterTopics(tm)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
