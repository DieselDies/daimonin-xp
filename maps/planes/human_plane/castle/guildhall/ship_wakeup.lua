
local player = event.me.map:PlayersOnMap()[1]

-- cheat the IB, since it needs an event structure
local ev = 
{
    activator = player,
    message = "",
    me = player
}

require("interface_builder")
local ib = InterfaceBuilder()

ib:SetHeader("st_001", "Urog")
ib:SetTitle("Wake up!")
ib:SetMsg("\n\nOi! |" .. player.name .. "|! Get up! You're the last one out of bed, and the ship's setting sail soon.")
ib:AddMsg("\n\nGet dressed and head topside. Your belongings are in the chest at the foot of your bed.")
ib:AddMsg("\n\n\n\n`Hint -- Controlling your character`\n\n")
ib:AddMsg("|Use the ~Number Pad~ to the right of your keyboard to move. You can also ~Click~ on the map.|")
ib:AddMsg("\n\n|Once you're on top of the chest, press ~A~ to open it. ~Click~ on your items, or use ~Arrow Keys~ to select each item. Then press ~G~ to pick them up.|")

ib:ShowSENTInce(game.GUI_NPC_MODE_RHETORICAL, ev)