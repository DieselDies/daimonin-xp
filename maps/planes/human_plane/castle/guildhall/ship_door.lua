local player = event.activator

if player:GetEquipment(game.EQUIP_LEGS) then
    pants_worn = true
end
if player:GetEquipment(game.EQUIP_MAIL) then
    shirt_worn = true
end

if pants_worn and shirt_worn then
    local force = game:LoadObject("arch force\nname dressed\nfood 2000\nend")
    
    force:InsertInside(player)
end