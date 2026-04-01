-- example22.lua
-- QuestSteps
-- Showing a quest with one quest step.
-- Need a map chest/kill trigger or a script based trigger.

local player = event.activator
local npc = event.me

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

questList =
{
    {
        name = "QuestSteps",
        type = game.QUEST_NORMAL,
        steps = 1
    }
}

local qa = QuestAPI(ib, questList)

local tm = TopicManager(qa)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- this would be a script based trigger
-- player:TriggerQuestStep("QuestSteps", 1, nil)
-- see also example24finish.lua