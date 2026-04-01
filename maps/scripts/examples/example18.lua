-- example18.lua
-- quest type game.QUEST_KILLITEM
-- Defining target and quest item.

local player = event.activator
local npc = event.me

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

questList =
{
    {
        name = "Ant Extermination",
        type = game.QUEST_KILLITEM,
        description = "Bring me 5 Red Ant Heads as proof of your work.",

        -- on killitem quests the chance is still coming from the target
        -- but the nrof is coming from item (means the nrof from target is ignored)
        targets =
        {
            {
                arch = "ant_red",
                chance = 2, -- 50% chance (1 in 2) to actually trigger this kill for the quest and generate the item in

                -- template to generate the quest item
                -- Note: Only ONE item definition per target is supported!
                item =
                {
                    arch = "quest_object", -- quest item base object
                    name = "Red Ant Head", -- quest item name, if this is missing, name is the name of the arch object
                    face = "head_ant_queen.101", -- quest item face
                    nrof = 5 -- if this is missing, nrof is 1
                }
            }
        }
    }
}

local qa = QuestAPI(ib, questList)
local tm = TopicManager(qa)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** DESIGN NOTE: KILL-ITEM LOGIC ***
-- 1. Progress: Unlike a normal Kill Quest, the player MUST have the
--    physical items in their inventory to finish the quest.
-- 2. Dropping Items: If a player drops/loses the items, the quest
--    cannot be completed until they are gathered again.
-- 3. Trigger: Each target definition can only drop ONE type of item.
-- 4. Multi-Targeting: You can define multiple targets, each dropping
--    different items in different amount, but all items must be present for completion.
