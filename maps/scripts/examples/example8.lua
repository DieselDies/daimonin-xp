-- example8.lua
-- Usage of pattern tables (multiple string patterns for a single handler).

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

local function topicDefault()
    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.")
end

local function topic1()
    ib:SetMsg("Topic 1.")
end

local function topic2()
    ib:SetMsg("Topic 2.")
end

local function topic3()
    ib:SetMsg("Topic 3.")
end

local function topicHero()
    ib:SetMsg("You are a hero.")
end

-- Define the Static Topic List with Pattern Tables
-- Instead of a single string pattern, we can define multiple synonyms or options using a sub-table.

-- NOTE ON CASE-SENSITIVITY:
-- 1. All incoming player input is automatically lowercased by the Client.
-- 2. The TopicManager expects lowercased patterns to match this input.
-- 3. EXCEPTION: Lua Pattern Matching syntax is case-sensitive (e.g., '%s' matches
--    whitespace, while '%S' matches non-whitespace).

-- Why TopicManager does not auto-lowercase your patterns:
-- To preserve the functionality of Lua's special pattern characters (like %S), the
-- TopicManager cannot simply lowercase the entire table. Performing a manual
-- pre-check on every pattern to distinguish between plain text and Lua syntax
-- would cause a significant performance slowdown.

-- THE RULE IS SIMPLE:
-- Any plain text intended to match player input MUST be written in lowercase.

local topicList = {
    { {"1", "one", "first", "i"} , topic1 },
    { {"2", "two", "second", "ii"} , topic2 },
    { {"3", "three", "third", "iii"} , topic3 }
}

local tm = TopicManager(topicDefault, topicList)

-- Hybrid Approach (Dynamic AddTopic also supports Pattern Tables)
if player.level > 100 then
    tm:AddTopic( {"hero", "veteran", "sir", "knight"}, topicHero)
end

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
