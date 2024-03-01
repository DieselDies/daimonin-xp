local chest = event.me

for x = -4, 4 do
    for y = -4, 4 do
        for obj in map_objects(chest.map, chest.x + x, chest.y + y) do
            chest:Say("Found object: " .. obj.name)
            if obj and obj.name == "trap" and obj.type == game.TYPE_SPAWN_POINT then
                obj:ActivateSpawnPoint()
                coroutine.yield(0.2)
            end
        end
    end
end