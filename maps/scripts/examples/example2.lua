-- example2.lua
-- Core logic to use the client npc interface via InterfaceBuilder.

local player = event.activator
local npc = event.me
local message = event.message

-- BEST PRACTICE: We use the full absolute path here for maximum stability and performance.
require("/lua/interface_builder.lua")

local ib = InterfaceBuilder()
-- Gets a unique instance, allowing multiple NPCs to use the same core InterfaceBuilder without conflicts.
-- Using InterfaceBuilder:SetMsg would target the non-instantiated global InterfaceBuilder (incorrect).
-- Using ib:SetMsg targets our unique instance of the interface builder (correct).

-- Sets the initial text for the interface message body.
ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.")
-- Commands the client to render and display the interface.
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** TECHNICAL NOTES: THE REQUIRE PATH TRAP (December 2025) ***
-- This section documents the unreliable search logic of the Lua loader in this environment.
-- Developers are strongly advised to use the full absolute path (require("/lua/interface_builder.lua")).

-- 1. ABSOLUTE PATH SYNTAX (The safest and fastest choice):
-- require("/lua/interface_builder.lua")
--   -> ACTION: The search looks directly and exclusively in 'maps/lua' for the file 'interface_builder.lua'.

-- require("/lua/interface_builder")
--   -> BUG/ACTION: Since the absolute path is detected, the loader *immediately* adds the '.lua' extension
--      and searches for 'interface_builder.lua'. While this works, it adds unnecessary string manipulation overhead.

-- 2. RELATIVE PATH SYNTAX WITHOUT EXTENSION (The worst choice for performance and stability):
-- require("interface_builder")
--   -> SEARCH STEPS:
--      a. Searches for the file 'interface_builder' in the 'maps' root folder.
--      b. Searches for the file 'interface_builder' in the 'maps/lua' fallback folder.
--      c. **CRITICAL BUG:** If a non-script file named 'interface_builder' is found, the loading process stops with an error, blocking the script's execution.
--      d. Only if no file is found, the extension '.lua' is added, and the search repeats steps (a) and (b).
--   -> CONCLUSION: This option is the slowest due to the multiple searches and the highest stability risk due to the file-name-only bug. (This is what most old scripts use.)

-- 3. RELATIVE PATH SYNTAX WITH EXTENSION (Medium performance/Better stability):
-- require("interface_builder.lua")
--   -> SEARCH STEPS:
--      a. Searches for the file 'interface_builder.lua' in the 'maps' root folder.
--      b. Searches for the file 'interface_builder.lua' in the 'maps/lua' fallback folder.
--   -> CONCLUSION: This is faster than the no-extension variant because it skips the search for the file without the '.lua' extension.

-- 4. RELATIVE PATH WITH FOLDER (Potential for unexpected path generation):
-- require("lua/interface_builder.lua")
--   -> SEARCH STEPS:
--      a. Searches for 'maps/lua/interface_builder.lua'.
--      b. Falls back to searching for 'maps/lua/lua/interface_builder.lua'.
--   -> CONCLUSION: Unreliable due to unpredictable folder chaining in the fallback search.

-- --- GENERAL PERFORMANCE SUMMARY ---
-- All dynamic path options (all relative syntax) introduce costly string manipulation and folder lookups on every single script run.
-- The performance cost of searching for the wrong file or building unexpected paths can be significant.
-- **BEST PRACTICE:** Always use the full absolute path (e.g., require("/lua/interface_builder.lua")) for maximum speed and zero ambiguity.
