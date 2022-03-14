
local players = event.me.map:PlayersOnMap()

if not players or table.getn(players) < 1 then
    return
end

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
local pants = false
local shirt = false
local pants_worn = false
local shirt_worn = false

for obj in obj_inventory(player) do
    if obj.name == "pants" then
        pants = true
    elseif obj.name == "shirt" then
        shirt = true
    end
end

if player:GetEquipment(game.EQUIP_LEGS) then
    pants_worn = true
end
if player:GetEquipment(game.EQUIP_MAIL) then
    shirt_worn = true
end

ib:SetHeader("st_001", "Urog")

if not pants or not shirt then
    ib:SetTitle("Wake up!")
    ib:SetMsg("\n\nHurry up! You need to be leaving soon.")
    ib:AddMsg("\n\nGet dressed and head topside. Your belongings are in the chest at the foot of your bed.")
    ib:AddMsg("\n\n\n\n`Hint -- Controlling your character`\n\n")
    ib:AddMsg("|Use the ~Number Pad~ to the right of your keyboard to move. You can also ~Click~ on the map.|")
    ib:AddMsg("\n\n|Once you're on top of the chest, press ~A~ to open it. ~Click~ on your items, or use ~Arrow Keys~ to select each item. Then press ~G~ to pick them up.|")
elseif pants and shirt then
    if not pants_worn or not shirt_worn then
        ib:SetTitle("Get dressed!")
        ib:SetMsg("\n\nHurry up! You need to be leaving soon.")
        ib:AddMsg("\n\nGet dressed and head topside. Your belongings are in the chest at the foot of your bed.")
        ib:AddMsg("\n\n\n\n`Hint -- Using equipment`\n\n")
        ib:AddMsg("|Hold down ~Shift~ to display your inventory. Select your shirt, then press ~A~ to put it on. Do the same for your pants.|")
    else
        ib:SetTitle("Go upstairs!")
        ib:SetMsg("\n\nWhat are you still doing here!? You need to get off the ship before it sets sail.")
        ib:AddMsg("\n\nHead out through the doors and up the stairs. ")
        ib:AddMsg("\n\n\n\n`Hint -- Interacting with the environment`\n\n")
        ib:AddMsg("|Walk through the doors, take a left in the hallway, and through the double-doors.|")
        ib:AddMsg("\n\n|When you're standing on top of the stairs, press ~A~ to go upstairs.|")
    end
end

ib:ShowSENTInce(game.GUI_NPC_MODE_RHETORICAL, ev)