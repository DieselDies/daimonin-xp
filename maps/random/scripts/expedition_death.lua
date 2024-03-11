
for obj in obj_inventory(event.me) do
    if obj.type == game.TYPE_SPAWN_POINT_INFO then
        obj.owner.speed = 0
        break
    end
end