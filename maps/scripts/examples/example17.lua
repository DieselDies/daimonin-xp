-- example17.lua
-- quest type game.QUEST_KILL
-- Defining a kill target.

local player = event.activator
local npc = event.me

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

questList =
{
    {
        name = "Undead Cleansing",
        type = game.QUEST_KILL,
        -- QuestApi supports adding a description string, for more complex description definition (table) see later examples
        -- Hint: Its good practice to give a short information what to do and where to go.
        description = "The crypt is overrun. Purify 5 undead creatures (Level 5+).",

        -- *** TARGET DEFINITION ***
        -- In this example we define only one target. You can define multiple targets.
        targets =
        {
            {
                race = "undead",    -- Matches the race 'undead'
                nrof = 5,           -- Total kills needed 5
                chance = 1,         -- 100% chance (1 in 1) to trigger
                level = 5           -- Only counts mobs at or above Level 5
            }
        },
    }
}

local qa = QuestAPI(ib, questList)
local tm = TopicManager(qa)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** API DOCS FOR SCRIPTERS ***
-- When defining targets, you can use:
-- arch   : Match internal archetype name (e.g. "skeleton")
-- name   : Match object name (e.g. "Skeleton Warrior")
-- title  : Match object title (e.g. "of ...")
-- race   : Match race (e.g. "undead", "orc")
-- level  : Minimum level required for the kill to count.
-- chance : 1 of x, so 1 = 100%, 2 = 50%, 3 = 33%, 4 = 25%, etc. (0 is also a 100% chance)

-- INTERN information, there is a definition shift on the target object
-- if you examine such a target via admin or look in player save files
-- arch stored in slaying, level stored in weight_limit

-- If you leave ALL criteria (arch, name, race) empty/nil,
-- EVERY kill the player makes will count towards the quest!
-- This is useful for "Slayer" quests where the target doesn't matter.
-- This could be combined with the level to force players to slay high level targets.
