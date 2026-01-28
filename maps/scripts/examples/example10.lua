-- example10.lua
-- Multi-Parameter-Capturing.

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
    ib:SetMsg("What do you want to buy? Type amount and name of the item you want to buy, like 'buy 1 leather armour'")
end

-- This function receives two captured parameters: 'amount' (string from %d*) and 'item' (string from (.-)).
local function topicBuy(amount, item)
    -- IMPORTANT: Captured values from patterns are always strings (even if from %d*).
    -- We use tonumber() to safely convert the captured amount.
    -- If the input is "nonumber", tonumber() returns nil and the amount is set to 0.
    local numeric_amount = tonumber(amount) or 0

    -- If we catch with (.*) all chars to the end, we bypass the end trimming of Dispatch.
    -- In this case, when input comes from the interface console, there could be spaces at the end.
    -- If we also want to match such input, we need to trim the ending spaces on our own, e.g.
    -- local trimmed_item = string.gsub(item, "^(.-)%s*$", "%1")

    -- But because we use the lazy quantor (.-) in the pattern, manual trimming is not required here,
    -- as the dispatcher's end-trimming (%s*$) handles the trailing spaces for us.

    if numeric_amount <= 0 then
        ib:SetMsg("Please enter a valid amount to buy.")
    elseif item == "" then
        ib:SetMsg("What item do you want to buy?")
    else
        ib:SetMsg("You want to buy " .. numeric_amount .. " '" .. item .. "'.")
    end
end

local topicList = {
    {"shop", topicShop},
    -- Pattern: 'buy' + [1 or more spaces] + [0 or more digits, captured] + [0 or more spaces] + [the rest, captured LAZILY]
    {"buy%s+(%d*)%s*(.-)", topicBuy}
}

local tm = TopicManager(topicDefault, topicList)

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** TECHNICAL NOTES ON CAPTURING AND MESSAGING ***

-- 1. Multi-Parameter Capturing:
-- The parentheses () define the capture groups. 'topicBuy' receives parameters in the order
-- they appear in the pattern: (%d*) becomes 'amount', and (.-) becomes 'item'.

-- 2. Data Type Coercion:
-- Even if a number pattern like (%d*) is used, the captured value passed to the function is a string.
-- Robust scripts must use tonumber() to ensure correct numerical operations, handling non-numeric input gracefully (e.g., setting amount to 0).

-- 3. The Superior Lazy Quantor (.-):
-- We use the lazy quantor (.-) instead of the greedy (.*).
-- This is Best Practice because the lazy quantor stops matching just before the dispatcher's automatic
-- end-trimming (%s*$) takes effect. This ensures the 'item' parameter is captured without trailing whitespaces.

-- 4. Whitespace Handling:
-- %s+ (one or more whitespaces) is used here to ensure a clean separation between the command ('buy') and the amount.
-- %s* (zero or more whitespaces) after the amount allows input like 'buy 1leather' to match, which might be undesirable,
-- but demonstrates that spaces are optional between the amount and the item name.

-- NOTE: Due to the client-side trimming of the command console, some complex whitespace patterns (e.g., matching multiple spaces)
-- might not work as expected when the input is sent via /talk.
