-- example16.lua
-- Integration of QuestAPI.

local player = event.activator
local npc = event.me

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

-- *** QUEST DEFINITION ***
-- A quest definition needs at least a name.
-- Note: In this minimal form, the quest has no requirements.
-- It can be started and finished immediately.
-- It shows the basic QuestList, QuestView, Start/Cancel/Finish functionality QuestAPI delivers via talking to the npc.
questList =
{
    {
        name = "MyQuest",
        type = game.QUEST_NORMAL, -- If the type is missing QuestAPI chooses game.QUEST_NORMAL as default
    }
}

-- Initialize QuestAPI with Reference to InterfaceBuilder and the quest definition.
local qa = QuestAPI(ib, questList)

-- *** THE TOPIC FLOW ***
-- TopicManager(qa) automatically sets QuestAPI as the default handler
-- and registers all necessary quest patterns ("quest <...>").
-- We define the QuestAPI as the default handler. This automatically shows
-- the quest root (Overview) when the player says 'hello'.
local tm = TopicManager(qa)

-- NOTE: If you want to use your OWN 'hello' (default) function, you would do:
-- local tm = TopicManager(topicDefault)
-- qa:RegisterTopics(tm) -- This is then REQUIRED to make quest links work!
-- RegisterTopics adds the necessary "quest <...>" patterns to the TopicManager

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** DESIGN NOTE ***
-- This example is NOT intended for production use in this exact form.
-- It represents a 'Courier Quest' logic where perhaps one NPC
-- starts it and potentially another finishes it.

-- *** IMPORTANT: QUEST NAMES ***
-- Each quest name MUST be unique within the entire game world.
-- Duplicate names will lead to each other blocking quests or irritating situations if players interact with the duplicate quests same time!

-- *** QUEST TYPES ***
-- 1. game.QUEST_NORMAL   : Step triggered quests. triggered by map triggers (open container, kill npc) or script.
-- 3. game.QUEST_ITEM     : Item triggered quests. triggered by map triggers (open container, kill npc) or script.
-- 2. game.QUEST_KILL     : Kill quest triggered by killing mobs matching the target definitions.
-- 4. game.QUEST_KILLITEM : Killitem quest same as QUEST_KILL but addionally adds items to player inventory defined by killitem template.
