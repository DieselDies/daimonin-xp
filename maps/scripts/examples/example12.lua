-- example12.lua
-- Advanced formatting: Block-format, dynamic placeholders,
-- colors (emphasis, strong), and Side-Links "NPC GUI keyword panel" (visible & hidden).

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

local function topicDefault()
    -- string.format with [[...]] allows structured text with dynamic variables (%s).
    ib:SetMsg(string.format(
[[
%s welcomes you.

'Hi, what's up %s?

You said '%s' to me.

By default the color is white.

Use ~green for emphasis~ or |yellow for strong emphasis|.

This is a ^side link^ which appears in the keyword panel.
]],
        npc.name,
        player.name,
        message
    ))
end

local function topicSideLink()
    ib:SetMsg(
[[
Using circumflexes in the message text adds keywords to the side panel.

These links are shown in the NPC GUI keyword panel left side off the main panel.

There is also the option to use hidden links. Then the word is not showed in this text block, but generates a sidelink.
^^link1^^^link2^^^link3^]])
end

-- Navigation topics to demonstrate a clean "Back-Click-Flow"
local function topicLink1()
    ib:SetMsg("Link1")
    ib:SetLHSButton("Back", "side link") -- Quickly return to the side link topic
end

local function topicLink2()
    ib:SetMsg("Link2")
    ib:SetLHSButton("Back", "side link")
end

local function topicLink3()
    ib:SetMsg("Link3")
    ib:SetLHSButton("Back", "side link")
end

local topicList = {
    {"side link", topicSideLink},
    {"link1", topicLink1},
    {"link2", topicLink2},
    {"link3", topicLink3}
}

local tm = TopicManager(topicDefault, topicList)

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** TECHNICAL NOTES: FORMATTING & SIDE-LINKS ***

-- 1. Special Interface Characters:
-- ~  Toggles GREEN text (Emphasis).
-- |  Toggles YELLOW text (Strong).
-- ^text^ Adds "text" as a Side-Link (Visible in main text).
-- ^^text^ Adds "text" as a Side-Link (Hidden in main text).
-- Note: These characters are reserved for formatting and cannot be used as regular text.

-- 2. Side-Link Best Practices:
-- - The client allows players to TOGGLE OFF the side panel.
-- - Do not use Side-Links for critical Quest-Flow or primary story progression.
-- - Side-Links are best for optional lore, background info or shortcuts.
-- - For the main click flow, better use main links. -> ib:AddLink().
-- - Warning: If you define more than 17 side links, they will overflow the GUI frame.

-- 3. Lua Placeholder Reference (string.format):
-- %s    - String
-- %d    - ONE digit
-- %d+   - ONE or more digits
-- %.2f  - Float with 2 decimal places
-- %%    - Literal '%' character

-- 4. Navigation UX:
-- In sub-sub-topics (like topicLink1), it's good practice to set the LHS Button to
-- "Back" to sub-topic, allow fast back browsing without closing the interface or always jump back to the main root topic.
