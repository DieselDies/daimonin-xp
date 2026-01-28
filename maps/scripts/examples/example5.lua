-- example5.lua
-- A switch that triggers two different NPC answers using Lua-Pattern-Matching-Syntax.
-- This example handles leading and trailing whitespaces automatically.
-- NOTE: The search is performed directly on 'event.message', which is guaranteed to be lowercase (client-side preprocessing).

-- Lua Pattern Syntax Used Here:
-- ^ (start anchor): The search must match from the start of the string.
-- $ (end anchor): The search must match until the end of the string.
-- Using both means no inline matches are allowed (i.e., the entire string must match).
-- %s (whitespace): Matches one whitespace character.
-- %s* (zero or more): Matches zero or more whitespaces (used for trimming).
-- Result: "^%s*secret%s*$" is a pattern that matches the word "secret" exactly, allowing only optional whitespaces as leading/ending characters.

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
local ib = InterfaceBuilder()

local function topicDefault()
    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.")
end

local function topicSecret()
    ib:SetMsg("You found my secret.")
end

if string.find(message, "^%s*secret%s*$") then
    topicSecret()
else
    topicDefault()
end

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- --- BACKGROUND INFO: string.find vs. string.match ---
-- In Lua, string.find() returns the start and end position of a match.
-- If no match is found, it returns 'nil'.
-- Since in Lua any value except 'false' or 'nil' evaluates to 'true'
-- (even the number 0 would be true!), string.find() works perfectly inside an if-statement.
-- Later, we will use string.match() to extract specific parts of a message.
