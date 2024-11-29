
local player = event.activator
local map = game:ReadyMap("/planes/human_plane/castle/castle_0300")

player:SetPosition(map, 23, 18, game.OVERLAY_FIXED)

--local dressed = player:CheckInventory(0, "force", "dressed", nil, -1)
--if dressed ~= nil then
--    dressed:Remove()
--end

require("interface_builder")
local ib = InterfaceBuilder()

ib:SetHeader("st_001", "Captain Scott")
ib:SetTitle("Good luck!")
ib:SetMsg("\n\nWelcome to Stonehaven! |Advisor Fanrir| is waiting for you at the end of the pier. " ..
          "He'll show you the ropes.")
ib:AddMsg("\n\n\n\n`Hint -- Controlling your character`\n\n")
ib:AddMsg("|Walk down the pier and talk to Fanrir. You can speak with NPC's by pressing ~S~ " ..
          "to target them, then press ~T~ to talk to them. You can also simply press ~T~ to select " ..
          "and talk to the nearest NPC.|")

ib:ShowSENTInce(game.GUI_NPC_MODE_RHETORICAL)

event.returnvalue = 1