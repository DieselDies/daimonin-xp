-- example1.lua
-- Core logic to handle a talk event.

-- Link this file via the map editor to an NPC's Lua Talk Event.

-- *** INFO: SEARCH PATHS ***
-- 1. Absolute Path: Starts with '/' (The 'maps' folder is the root).
-- 2. Relative Path: Does NOT start with '/'.

-- RELATIVE SEARCH LOGIC
-- A. Direct Map Events (NPC Talk):
--    The relative search starts ONLY within the specific map's folder.
-- B. Script Inclusion (#require):
--    The relative search starts from the 'maps' root folder and has a fallback search path 'maps/lua/'

-- BEST PRACTICE & FOLDER STRUCTURE:
-- - Keep NPC-specific scripts in the same folder as the map file for easy management.
-- - For organization, you can use a 'scripts' subfolder (e.g., 'scripts/myscript.lua').
-- - Note: The 'maps/lua' fallback will also search subdirectories (e.g., 'maps/lua/scripts')
--   if the relative path points there.

-- For more details on path definitions, see example2.lua.

local player = event.activator
local npc = event.me
local message = event.message
-- Currently, the default message when pressing t(alk) is 'hello', which is equivalent to players typing '/talk hello'.

player:Write(npc.name .. " welcomes you. 'Hi, what's up  " .. player.name .. "?'")
player:Write("You said '" .. message .. "' to me.")

-- *** OPTIONAL: MESSAGE COLORS ***
-- You can add a color parameter to player:Write().
-- Due to different development stages of the engine, multiple syntaxes exist:

-- 1. No color (Default White)
-- player:Write("Message")

-- 2. Legacy/Standard Syntax (Used in 99% of existing scripts)
-- player:Write("Message", game.COLOR_YELLOW)

-- 3. 'New' Syntax (Check daimonin_game.c for availability)
-- player:Write("Message", game.NDI_COLR_YELLOW)

-- 4. Technical defaults (sending 0 or nil)
-- player:Write("Message", 0)

-- *** ADDITIONAL INFO ON INCOMING EVENT PARAMETERS ***

-- Core Parameter Guarantees:
-- The talk event is only triggered if an active player is present, so we can trust that event.activator is not nil.
-- The talk event requires a targeted NPC object, so we can trust that event.me is not nil.
-- The underlying C code ensures that the event.message is never nil when the talk event is triggered.
-- Additionally, the client-side C code automatically converts all message input to lowercase before sending it.
-- This means event.message is always delivered in lowercase to Lua.

-- Other Event Parameters:
-- event.options -- An additional parameter, not commonly useful for NPC scripting.
-- event.parameter1 -- always 0 when coming from (t)alk
-- event.parameter2 -- always 0 when coming from (t)alk
-- event.parameter3 -- always 0 when coming from (t)alk
-- event.returnvalue -- Used to skip core C-logic after the plugin call, but is ignored by the 'talk' code.
