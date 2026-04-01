-- example24finish.lua
-- one step normal quest splitted into two parts
-- this script can't start the quest, but can finish it
-- this quest need somewhere a trigger to set the step to 1

local player = event.activator
local npc = event.me

-- in this example we trigger the step here
player:TriggerQuestStep("goto other npc stepped", 1, "You found " .. npc.name .. ".")

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

questList =
{
    {
        name = "goto other npc stepped",
        type = game.QUEST_NORMAL,
        steps = 1,
        on_start = false
    }
}

local qa = QuestAPI(ib, questList)

local tm = TopicManager(qa)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
