-- example21.lua
-- QuestAPI: Item Quests (Multiple Items & Batch Delivery)
-- Demonstrates how one trigger can deliver multiple different items.

local player = event.activator
local npc = event.me

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

questList =
{
    {
        name = "Questus Items",
        type = game.QUEST_ITEM,
        description = "Questus lost his equipment in the old tower. Find his book, dagger, shirt, and pants.",
        
        -- Multiple items required for one quest
        items =
        {
            {arch = "quest_object", name = "Questus' book", face = "book.101"},
            {arch = "quest_object", name = "Questus' dagger", face = "dagger.101"},
            {arch = "quest_object", name = "Questus' shirt", face = "shirt.101"},
            {arch = "quest_object", name = "Questus' pants", face = "pants.101"}
        }
    }
}

local qa = QuestAPI(ib, questList)
local tm = TopicManager(qa)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** DESIGN NOTE: TRIGGER BEHAVIOR ***
-- This example highlights the two ways a Map-Trigger (Chest, Kill) can have:
--
-- 1. BATCH MODE (Empty Trigger): 
--    If you place a 'TYPE_QUEST_TRIGGER' with the name "Questus' Lost Gear" 
--    and LEAVE IT EMPTY, the game will automatically give the player 
--    ALL 4 items at once when the chest is opened.
--
-- 2. SPECIFIC MODE (Filled Trigger): 
--    If you place the same trigger but put ONLY the "Questus' book" inside 
--    the trigger's inventory (on the map), the player will only receive 
--    the book. You can then place 3 other chests for the other items.

-- Triggering from script side you can trigger all or one specific item.
