-- example20.lua
-- QuestAPI: Item Quests (Manual Triggers)
-- Demonstrates quests that rely on physical triggers placed in the world.
-- Add the questtriggers via mapeditor or directly via map file manipulation,
-- or use script based triggering. See apply_trigger.lua

local player = event.activator
local npc = event.me

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

-- *** DESIGN NOTE: MANUAL TRIGGERS ***
-- This quest type requires external 'TYPE_QUEST_TRIGGER' objects
-- placed via Map Editor inside NPCs or containers (chests),
-- or the triggering must be done by scripts linked to map objects, triggering on events.
-- Advantage: Absolute control over which specific objects/mobs trigger the quest.
-- Disadvantage: Requires manual work in the Map Editor for every target.

-- NOTE: This example makes no sense to find soulstones in chests, when the chests stay in map after opening.
-- Players could simply open 5 times the same chest.
-- It makes only sense connected to kills or via scipts to special situations, where the situation vanishes after the trigger.
-- This example shows, how each trigger adds one quest item to the stack.
-- This can be done by a map quest_trigger object matching questname "Find Soulstones" containing a map quest_object matching the quest_object.

questList =
{
    {
        name = "Find Soulstones",
        type = game.QUEST_ITEM,
        description = "Find 5 soulstones within the Undead City.",

        items =
        {
            {arch = "quest_object", name = "Soulstone", face = "gem_purple.101", nrof = 5}
        }
    }
}

local qa = QuestAPI(ib, questList)
local tm = TopicManager(qa)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** TRIGGER MODES ***
-- 1. Empty Trigger: If the trigger on the map is empty, the logic attempts
--    to deliver ALL items defined in the quest at once (Batch Delivery).
-- 2. Specific Items: If the trigger contains specific quest objects,
--    only those specific items are delivered to the player.

-- see also example21.lua

