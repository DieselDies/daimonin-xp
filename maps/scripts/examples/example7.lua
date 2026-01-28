-- example7.lua
-- Usage of a static topic list definition and the static/dynamic hybrid approach.

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

-- 1. DEFINE TOPIC HANDLERS (Functions must be defined before being referenced in the list)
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

-- 2. DEFINE THE STATIC TOPIC LIST
-- This list is part of the script's definition and is instantly available when the script loads.
local topicList = {
    { "1", topic1 },
    { "2", topic2 },
    { "3", topic3 }
}

-- Performance Note:
-- The script restarts on EVERY player interaction (t-key, /talk, links).
-- Lua caches the script code, but the topicList table structure is created anew each time.
-- The difference between static and dynamic definition:

-- Static definitions are ready immediately upon creation (fast).
-- Dynamic definitions (tm:AddTopic) require an extra function call and table insertion operation
-- on EACH player action (slower overhead).

-- 3. INITIALIZE THE MANAGER (STATIC APPROACH)
-- The TopicManager takes a reference to our static topicList as the second parameter.
local tm = TopicManager(topicDefault, topicList)

-- 4. HYBRID APPROACH (DYNAMIC ADDITION)
-- Both systems can be combined effectively.
if player.level > 100 then
    -- This conditional topic is only added when needed (e.g., player meets the level requirement).
    tm:AddTopic("hero", topicHero)
end

-- BEST PRACTICE SUMMARY:
-- Use static definition for topics that are always required.
-- Use dynamic definition (tm:AddTopic) for topics that are only situationally required (e.g., conditional access, temporary quest state).

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
