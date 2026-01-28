-- example11.lua
-- Advanced interface design: Click-flow, buttons, and text formatting.

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

local function topicDefault()
    -- SetMsg: Overwrites previous content.
    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.")
    -- AddMsg: Appends content using '\n' for line breaks.
    ib:AddMsg("\n\nWould you like to hear a story?")
    -- AddLink: Adds a link, where 'Yes' sends the command 'story' to the server.
    ib:AddLink("Yes", "story")
end

local function topicStory()
    -- Long Bracket Format [[...]]: Preserves all formatting, returns, and spaces.
    -- Best practice for long NPC narrations.
    ib:SetMsg(
[[
Using this block format, the text is displayed exactly as written here.

Every return and space is preserved 1:1 by the InterfaceBuilder.
]])

    -- --- BUTTON LOGIC AND UX (User Experience) BEST PRACTICES ---

    -- The NPC interface features two primary buttons (LHS and RHS).
    -- While we override them here for demonstration, remember that consistency is key.

    -- LHS Button (Left Hand Side):
    -- Default: Label="Hello", Command="hello".
    -- Here, we override it to act as a "Back" button, but use "hi" as an example command.
    ib:SetLHSButton("Back", "hi")

    -- PERFORMANCE NOTE:
    -- The "hello" command is the fastest option. The client sends "hello" via the
    -- 'T' key, and the TopicManager uses a hardcoded shortcut to process it instantly.
    -- If you use custom commands like "hi", you need to either define
    -- {"hi", topicDefault} in topicList or rely on the fallback default handler.

    -- NOTE on nil: ib:SetLHSButton("Back", nil) would pass 'back' as the command.

    -- RHS Button (Right Hand Side):
    -- Default: Label="Goodbye", Command=nil (Closes GUI).
    -- If the LHS label starts with 'G', the client automatically renames the RHS to "Bye".
    -- To ensure the button closes the GUI without sending a command, use the default button or an empty string "" as the command.

    -- Note: How the client is handling the command on RHS Button.
    -- 1. If command is 'nil' (Default): The button highlights 'goodbye' but
    --    immediately CLOSES the GUI when clicked without sending a command.
    -- 2. If command is "": The button also closes the GUI, but does NOT
    --    highlight the 'goodbye'.
    -- 3. If command is "goodbye": The button highlights 'goodbye' and sends a real '/talk goodbye'
    --    command, which you must then handle in your topicList.

    -- BEST PRACTICE: Use the default 'Goodbye' button. Second best option is ib:SetRHSButton("Goodbye", "") to ensure
    -- a clean exit.

    ib:SetRHSButton("Bye", "")

    -- UX TIP 1: BUTTON CONSISTENCY
    -- Always keep the "Exit/Close" action on the RHS and "Back/Root" on the LHS.
    -- Swapping these positions between different topics confuses players.

    -- UX TIP 2: SHORTCUT KEY WARNING:
    -- The client uses the first letter as a keyboard shortcut.
    -- If you use "Back" and "Bye", only the first one (LHS) will respond to the 'B' key.
    -- Use distinct letters like "Back" and "Goodbye" or "Exit" to ensure both buttons have working shortcuts.

    -- UX TIP 3: BUTTON LABEL LENGTH
    -- Space is very limited. Use short, concise labels to prevent the text from
    -- clipping or breaking the interface design.
end

local topicList = {
    {"story", topicStory}
    -- Custom button commands like "hi" could be defined here:
    -- {"hi", topicDefault}
    -- but because all except "story" should go to the default handler, there is no significant speed gain, against the fallback default handler.
}

local tm = TopicManager(topicDefault, topicList)

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** TECHNICAL NOTES ON INTERFACE FUNCTIONS ***

-- 1. GUI Closing: Always use an empty string "" as the command to close the GUI
--    properly (e.g., ib:SetRHSButton("Bye", "")). Using 'nil' as a command is a
--    common error; the client will then use the label ("bye") as a command.
-- 2. SetMsg vs. AddMsg: SetMsg() resets the buffer; AddMsg() appends to it.
-- 3. Shortcut Logic: The client interface automatically assigns hotkeys based
--    on the first unique character of the button labels.
-- 4. Default Fallback: The TopicManager ensures that if a button/link command
--    is not found in topicList, the NPC won't "break" but return to topicDefault.

-- *** BUTTON OVERLOAD NOTES ***
-- The API provides several legacy functions for buttons:
-- - ib:SetLHSButton() / ib:SetRHSButton(): The recommended explicit way.
-- - ib:SetButton(): Sets LHS and clears RHS.
-- - ib:SetAccept() / ib:SetDecline(): These are "Smart" wrappers that try to
--   set both buttons at once to standard values.
-- BEST PRACTICE: Stick to SetLHS/RHS for full control and clarity.
