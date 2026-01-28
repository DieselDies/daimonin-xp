-- example9.lua
-- Capturing arguments using the Lua Pattern Matching Syntax.

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

local function topicDefault()
    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.")
end

local function topicShop()
    ib:SetMsg("Sorry, I am mainly out of stock. I can only sell you some food.")
end

local function topicFood()
    ib:SetMsg("How many food you want to buy? Type 'buy x'")
    -- Pre-populates the player's input field with a specific string.
    ib:SetTextfield("buy ")
end

-- The 'amount' parameter receives the captured value from the pattern.
-- It is guaranteed to be a string (possibly empty) if the pattern matched.
local function topicBuy(amount)
    ib:SetMsg("You want to buy " .. amount .. " food.")
end

local topicList = {
    {"shop", topicShop},
    {"food", topicFood},
    {"buy (.*)", topicBuy} -- Captures anything that follows "buy "
    -- If the input is only "buy", this falls through to topicDefault.
    -- If the input is "buy 5", the "5" is captured by (.*).
    -- If the input is only "buy ", this triggers the topicBuy with an empty "" capture
}

local tm = TopicManager(topicDefault, topicList)

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** NOTES ON LUA PATTERN MATCHING AND CAPTURING ***

-- Pattern Components:
-- ' '   -> Matches exactly one space.
-- '%s'  -> Matches exactly one whitespace (space, tab, return).
-- '%s*' -> Matches zero or more whitespaces (used for optional trimming).
-- '%s+' -> Matches one or more whitespaces (used to require separation, e.g., 'buy%s+5').
-- '%d*' -> Matches zero or more numerical digits (useful for capturing numbers).

-- Capturing and Parameter Passing:
-- () defines a capture group. The content matched within these parentheses
-- is passed as a parameter to the handler function (e.g., topicBuy(amount)).

-- The (.*) Trap:
-- '.*' means "get the rest of the string".
-- This capture group is highly greedy and overrides the pattern's end-trimming logic ($ or %s*),
-- causing any trailing whitespaces in the user input to be included in the captured parameter.
-- Scripters must manually trim this captured value if trailing spaces are an issue.

-- See in example10.lua that using the (.-) is much better for us, than using the (.*)
