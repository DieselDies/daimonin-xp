-- example19.lua
-- QuestAPI: Kill-Item Quests with Shared Item Templates (ID-Linking)
-- Demonstrates how to link multiple monster types to a single quest item.

local player = event.activator
local npc = event.me

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

questList =
{
    {
        name = "Purify the Crypt",
        type = game.QUEST_KILLITEM,
        description = "Collect 10 Ash Remnants from the undead. Look out for lost souls, wraith, ghouls and skeletons.",

        -- *** CENTRAL ITEM TEMPLATE ***
        -- Defining the item here allows multiple targets to drop the same object.
        kill_items =
        {
            [1] =
            {
                arch = "quest_object",
                name = "Ash Remnants",
                face = "ash.101",
                nrof = 10 -- The total amount needed to finish the quest.
            }
        },

        -- *** TARGETS ***
        -- We link each target to the central item via 'item_id'.
        -- Note: 'item_id' always takes priority over an inline 'item' definition.
        targets =
        {
            { arch = "lost_soul", item_id = 1, chance = 1 }, -- 100% drop
            { arch = "wraith",    item_id = 1, chance = 2 }, -- 50% drop
            { arch = "ghoul",     item_id = 1, chance = 1 },
            { arch = "skeleton",  item_id = 1, chance = 5 }  -- 20% drop
        }
    }
}

local qa = QuestAPI(ib, questList)
local tm = TopicManager(qa)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** DESIGN NOTE: LINKING LOGIC ***
-- 1. Centralization: Use 'item_id' to link multiple targets to the same quest item.
--    Changing 'nrof' in kill_items[1] updates all targets at once.
-- 2. Priority: If a target has both 'item_id' and an 'item' table, the API
--    prioritizes the 'item_id' (central template).
-- 3. Balancing: Use the 'chance' field on each target to simulate different drop rates.

-- *** DESIGN NOTE: TARGET SCOPE & ARCHETYPES ***
-- 1. Global Scope: Targeting an 'arch' (archetype) is global. Any mob
--    matching this arch will trigger the quest, regardless of its
--    location on the world map.
-- 2. Archetype Variety: Be aware that many monsters have multiple archetypes
--    (e.g., 'skel_fighter1', 'skel_fighter2', 'skel_fighter3'). If you only
--    target 'skel_fighter1', the other types will NOT count towards the quest.
-- 3. Precision: To limit a quest to a specific area,
--    consider using unique 'names' for those specific mobs in the Map Editor
--    instead of targeting the general archetype.
