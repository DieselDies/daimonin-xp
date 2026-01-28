-- example6.lua
-- The basic usage of the TopicManager for dynamic topic definition.

local player = event.activator
local npc = event.me
local message = event.message

-- Best Practice: Load dependencies at the top
require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

-- 1. DEFINE TOPIC HANDLERS (These functions must be defined before use)
-- NOTE: The TopicManager stores references to these functions. They can be defined locally
-- (Best Practice) or globally. The critical requirement is that they must be defined
-- in the script before they are passed to the TopicManager constructor or to tm:AddTopic().
local function topicDefault()
    -- This serves as the mandatory fallback (welcome/root) topic.
    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.")
end

local function topicSecret()
    ib:SetMsg("You found my secret.")
end

-- 2. INITIALIZE AND CONFIGURE THE MANAGER
-- The TopicManager requires the fallback function (topicDefault) as the first argument.
-- We use the dynamic approach here; the optional static topicList (see example7.lua) is omitted.
local tm = TopicManager(topicDefault)

-- We add topics dynamically. The TopicManager handles the trimming (see example5.lua) intern.
tm:AddTopic("secret", topicSecret)
tm:AddTopic("hidden", topicSecret)

-- 3. DISPATCH THE MESSAGE
-- The Dispatcher tries to match the message against "secret" or "hidden".
-- If no match is found, it automatically calls the topicDefault fallback.
tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
