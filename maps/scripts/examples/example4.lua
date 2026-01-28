-- example4.lua
-- A simple switch that triggers two different NPC responses based on the incoming message string.
-- Players need to type exactly "secret" in the NPC interface (using the DEL key to switch to input mode)
-- or use the server command "/talk secret" (activated via the RETURN key).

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

-- --- Logic: Simple conditional message check ---
-- Note: event.message is already lowercase, so we only check against "secret".
if message == "secret" then
    topicSecret()
else
    topicDefault()
end

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
