-- example24start.lua
-- one step normal quest splitted into two parts
-- this script can start the quest, but can't finish it

local player = event.activator
local npc = event.me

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
        on_finish = false
    }
}

local qa = QuestAPI(ib, questList)

local tm = TopicManager(qa)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
