local chest = event.me
local tlstring = event.options

for obj in obj_inventory(chest) do
    obj:Remove()
end

chest:CreateTreasureInside(tlstring)