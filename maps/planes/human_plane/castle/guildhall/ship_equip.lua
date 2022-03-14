require("interface_builder")
local player = event.activator
local ev = 
{
    activator = player,
    message = "",
    me = player
}
local ib = InterfaceBuilder()

for obj in obj_inventory(event.me) do
    if obj.type == game.TYPE_EVENT_OBJECT then
        obj:Remove()
    end
end

local pants = false
local shirt = false
for obj in obj_inventory(player) do
    if obj.name == "pants" then
        pants = true
    elseif obj.name == "shirt" then
        shirt = true
    end
end

-- Only need one, because the other is this event.
if pants or shirt then
    ib:SetHeader("st_001", "Urog")
    ib:SetTitle("Get dressed!")
    ib:SetMsg("\n\nGreat, you're up. Now get your clothes on!")
    ib:AddMsg("\n\n\n\n`Hint -- Using equipment`\n\n")
    ib:AddMsg("|Hold down ~Shift~ to display your inventory. Select your shirt, then press ~A~ to put it on. Do the same for your pants.|")

    ib:ShowSENTInce(game.GUI_NPC_MODE_RHETORICAL, ev)
end