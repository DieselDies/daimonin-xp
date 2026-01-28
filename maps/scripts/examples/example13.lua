-- example13.lua
-- Visual elements: Header customization, Title, and AddIcon logic.

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

local function topicDefault()
    -- HEADER (Icon and Text at the very top)
    -- Default: npc.face and npc.name.
    ib:SetHeader("st_002", "The nice looking " .. npc.name .. "!")
    -- BEST PRACTICE: Usually, showing the NPC's own face or using the st_00x standards is best for consistency.
    -- Standard "st_00x" faces are: 1:Greeting, 2:Background, 3:Quest, 4:Rumors, 5:Services.

    -- TITLE (Headline above the body message)
    -- Default: "Topic: <event.message>"
    ib:SetTitle("Hello")
    -- BEST PRACTICE: Set a clean, contextual title for every topic.

    ib:SetMsg(string.format(
[[
|%s welcomes you|.

'Hi, what's up %s?

You said ~'%s'~ to me.

You wanna see a ^picture^ of me?]],
        npc.name,
        player.name,
        message
    ))
    ib:AddLink("Yes", "picture")
    -- NOTE: Both the "Yes" main link and the ^picture^ sidelink produce a '/talk picture' command when clicked.
end

local function topicPicture()
    ib:SetTitle("Picture")
    ib:SetMsg("That's me.")
    -- IMPORTANT: Icons are non clickable. Adding a 'command' here has NO effect in the client.
    -- If you need interaction, use 'AddSelect' (see example14.lua).
    -- ADDICON: 3-argument signature (title, face, body)
    ib:AddIcon("Picture of " .. npc.name, npc:GetFace(), "I made this picture several years ago.")
    ib:AddMsg("\n\nNote: The client displays ALL message text BEFORE any icons.")
end

local topicList = {
    {"picture", topicPicture}
}

local tm = TopicManager(topicDefault, topicList)

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** TECHNICAL NOTES: SetHeader ***
-- SetHeader(face, title, prefix)
-- face can be string or object
-- title can be string or object or nil
-- prefix can be string or nil

-- *** TECHNICAL NOTES: AddIcon & AddSelect SIGNATURES ***
-- ib:AddIcon(title, face, body)
-- ib:AddIcon(title, face, body, quantity)
-- ib:AddIcon(title, command, face, body, quantity, mode)

-- These functions use a "shifting logic". Depending on the number of arguments and type of arg#4,
-- the InterfaceBuilder decides which parameter belongs where.
-- Note: sending 6 args where the last 3 args are nil, leads to the 3 arg interpretation.

-- | Arguments | Interpretation | Use Case |
-- | :--- | :--- | :--- |
-- | **3 Args** | `title, face, body` | Simple display (no quantity). |
-- | **4 Args** AND type of arg 4 is number | `title, face, body, quantity` | Display with a number. |
-- in green for positiv numbers, in red for negative numbers, no number for 0
-- | **Full (6)** | `title, command, face, body, quantity, mode` beside you can add a (non working)command, you can also control the mode|
-- mainly you can decide to show the icon and text colored or in grey mode.
-- IMPORTANT: the client handles all icons as non clickable, so currently it makes no sense to add a command to an icon.
-- for that you need to use selects (see example 14.lua)

-- BEWARE THE 4th ARGUMENT TRAP:
-- If the 4th argument is a NUMBER and 5th and 6th is nil, the API shifts it to 'quantity' and assumes
-- you skipped the 'command' parameter.
-- If the 4th argument is a STRING, it assumes you are using the full signature.

-- PRO TIP: In most cases use the 3-arg version for basic icons
-- if you need a quantity use the 4-arg (4th type numeric)
-- the full 6-arg version makes only sense, if you want control the mode on your own.
-- for more infos about mode see example14.lua

-- NOTE: The Header slot is slightly larger than normal icon slots.
-- Standard "st_00x" icons fit perfectly here but overflow in the body.
-- The client clips (cuts) overlapping parts in the Header, but shows them in the body, also if they are overlapping.
