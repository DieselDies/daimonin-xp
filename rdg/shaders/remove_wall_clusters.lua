-- Shader to erase walls in circles within the last room of a given biome.
-- Each circle is centered on a random point inside that room.

local RemoveWallClustersShader = {}
RemoveWallClustersShader.__index = RemoveWallClustersShader

setmetatable(RemoveWallClustersShader, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function RemoveWallClustersShader.new(dungeon, config)
    return setmetatable({
        dungeon = dungeon,
        config = config,
    }, RemoveWallClustersShader)
end

function RemoveWallClustersShader:Process()
    local dungeon = self.dungeon
    local biome_index = math.floor(self.config.params.biome)
    local radius = math.max(1, self.config.params.radius)
    local count = math.max(1, math.floor(self.config.params.count))
    local biome = dungeon.biomes[biome_index]

    if not biome then
        print("RemoveWallClusters: biome " .. biome_index .. " does not exist")
        return false
    end

    local last_room
    for _, room in ipairs(dungeon.rooms) do
        if room.biome == biome and room.layout and room.layout.path == "main_path" then
            last_room = room
        end
    end

    if not last_room then
        print("RemoveWallClusters: no main path rooms in biome " .. biome_index)
        return true
    end

    local walls_removed = 0
    local r = math.ceil(radius)

    for _ = 1, count do
        local cx = math.random(last_room.pos.x, last_room.pos.x + last_room.width)
        local cy = math.random(last_room.pos.y, last_room.pos.y + last_room.height)

        for x = cx - r, cx + r do
            for y = cy - r, cy + r do
                if (x - cx) ^ 2 + (y - cy) ^ 2 <= radius ^ 2 then
                    local tile = dungeon.grid:GetTile(x, y)
                    if tile and tile.wall and not tile.prefab then
                        tile.wall = false
                        tile.floor = true
                        walls_removed = walls_removed + 1
                    end
                end
            end
        end
    end

    return true
end

return RemoveWallClustersShader
