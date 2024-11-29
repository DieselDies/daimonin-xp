local player = event.activator

if player:GetEquipment(game.EQUIP_LEGS) then
    pants_worn = true
end
if player:GetEquipment(game.EQUIP_MAIL) then
    shirt_worn = true
end

if pants_worn and shirt_worn then
    if player:CheckInventory(0, "force", "dressed", nil, -1) == nil then
        local force = game:LoadObject("arch force\nname dressed\nend")
        force.f_remove_on_jump = true
        force:InsertInside(player)
    end
end