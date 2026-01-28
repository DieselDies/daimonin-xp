-- example15.lua
-- Description block and coin bar.

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

local function topicDefault()
    ib:SetTitle("Hello")

    ib:SetMsg(string.format(
[[
|%s welcomes you|.

'Hi, what's up %s?

You said ~'%s'~ to me.]],
        npc.name,
        player.name,
        message
    ))

    -- ib:SetDesc(body, copper, silver, gold, mithril, title)
    -- Sets a secondary text block. Note: 'title' is the LAST parameter.
    ib:SetDesc("This is a description text.\n\nWe show also each ^coin^ type.", 1, 1, 1, 1, "Title of the description")

    -- Note: The order of adding elements to the interface, is not the order the client is showing it.
    ib:AddMsg("\n\nThe description text is always showed |under| the body text.")
    ib:AddDesc("\n\nThe coin line is always showed |under| the description text.")
    ib:AddDesc("\n\nLinks are always showed |under| the description text/coin line.")

    ib:AddLink("Show Coin Exchange", "coin")
end

local function topicCoin()
    ib:SetTitle("Coins")

    ib:SetMsg(
[[
If you set a description without a title, the default title is '|description|'.

If you set a coin type with ~0~, its ~not showed~.

If you set a coin type with ~10000 or more~, it's displayed as ~+many~.

You can also show |max. one coin line| per interface view (topic).

These are the coin exchange rates.
]]
    )

    ib:SetDesc(
[[
~1 mithril~ is ~1000 gold ~ or ~100.000 silver~ or ~10.000.000 copper~.
~1 gold~ is ~100 silver~ or ~10.000 copper~.
~1 silver~ is ~100 copper~.]]
    )

    -- SetCoins(copper, silver, gold, mithril)
    -- Negative values display in RED. 0 or nil values are HIDDEN.
    ib:SetCoins(10000, -50, 1, 0)
    -- Result: "+many" copper, "-50" silver (RED), "1" gold. Mithril is hidden.

    ib:SetSubtitle("Rates")
    ib:SetLHSButton("Back", "hello")
end

local topicList = {
    {"coin", topicCoin}
}

local tm = TopicManager(topicDefault, topicList)

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** TECHNICAL NOTES: THE INTERFACE STACK ***

-- Elements are rendered in a fixed vertical order. You cannot change this!
-- 1. Header (Face & Text) - Default: npc.face / npc.name
-- 2. Title Bar (Yellow underlined) - Default: "Topic: " .. event.message
-- 3. Message Body (SetMsg / AddMsg)
-- 4. Description Title (SetSubtitle or 6th arg of SetDesc) - Yellow text - Default "Description"
-- 5. Description Body (SetDesc / AddDesc)
-- 6. Coin Line (SetCoins or via SetDesc params)
-- 7. Icons & Selects (AddIcon / AddSelect)
-- 8. Links (AddLink)
-- 9. Buttons (Bottom)

-- Warning: Using a '/n' in a link/sidelink could adjust the visuell output, but will lead to unclean click areas.

-- *** CURRENCY & SPACING CAVEATS ***
-- - Spacing Bug: The Coin Line has almost no margin. Elements below it
--   (Icons/Links) will "stick" to it, which can look messy.
-- - Colors: Positive numbers are GREEN, negative numbers are RED.
-- - Overflow: Any value >= 10,000 displays as '+many'.
-- - Hiding: Set a value to '0' or 'nil' to hide that specific coin type.
-- - Exclusivity: Only ONE coin line can exist per view.

-- *** FUNCTION SIGNATURES ***
-- ib:SetDesc(body, copper, silver, gold, mithril, title)
-- ib:AddDesc(body)
-- ib:SetCoins(copper, silver, gold, mithril)
-- ib:SetSubtitle(title)
-- body = string
-- copper, silver, gold, mithril = number or nil
-- title = string or or nil


