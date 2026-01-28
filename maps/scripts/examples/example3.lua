-- example3.lua
-- Build the interface topic via a sub function.

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
local ib = InterfaceBuilder()

local function topicDefault()
    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.")
end
-- IMPORTANT: The function must be defined before the Lua interpreter is ordered to call it.
topicDefault()
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
