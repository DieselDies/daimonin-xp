-- Shader to place a fading circle of walls around the center of each room.
-- Loops through dungeon.areas (area -> list of roomids) and, for every room in
-- each area, places walls within a radius of the room center. The chance goes
-- linearly from start_density at the center to end_density at the radius.

local RoomWallCircleShader = {}
RoomWallCircleShader.__index = RoomWallCircleShader

setmetatable(RoomWallCircleShader, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function RoomWallCircleShader.new(dungeon, config)
    return setmetatable({
        dungeon = dungeon,
        config = config,
    }, RoomWallCircleShader)
end


function RoomWallCircleShader:Process()
    local dungeon = self.dungeon
    local biome_name = self.config.params.biome or ""
    local radius = self.config.params.radius
    local start_density = self.config.params.start_density
    local end_density = self.config.params.end_density
    local rooms_processed = 0
    local walls_placed = 0
    local target_biome

    if biome_name ~= "" then
        for _, biome in ipairs(dungeon.biomes) do
            if biome.name == biome_name then
                if target_biome then
                    print("RoomWallCircle: more than one biome is named '" .. biome_name .. "'.")
                    return false
                end
                target_biome = biome
            end
        end

        if not target_biome then
            print("RoomWallCircle: biome '" .. biome_name .. "' does not exist")
            return false
        end
    end

    for _, room in ipairs(dungeon.rooms) do
        if room.layout and room.layout.data.area and
            (not target_biome or room.biome == target_biome) then
            rooms_processed = rooms_processed + 1
            local center = room:GetCenter()
            local r = math.ceil(radius)

            for x = center.x - r, center.x + r do
                for y = center.y - r, center.y + r do
                    local dist = math.sqrt((x - center.x) ^ 2 + (y - center.y) ^ 2)
                    if dist < radius then
                        local chance = start_density + (end_density - start_density) * dist / radius
                        if math.random() < chance then
                            local tile = dungeon.grid:GetTile(x, y)
                            if tile and not tile.floor and not tile.wall and not tile.door and not tile.prefab then
                                tile.wall = true
                                tile.floor = nil
                                tile.biome = tile.biome or room.biome
                                walls_placed = walls_placed + 1
                            end
                        end
                    end
                end
            end
        end
    end

    return true
end

return RoomWallCircleShader
