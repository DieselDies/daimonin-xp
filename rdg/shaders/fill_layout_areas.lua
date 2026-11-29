-- Shader to fill layout area rectangles with floor tiles
-- Iterates through all biomes and layouts, collects unique layout areas,
-- and sets all tiles within each area to be floor tiles

require("tools.table_ext")

local FillLayoutAreasShader = {}
FillLayoutAreasShader.__index = FillLayoutAreasShader

setmetatable(FillLayoutAreasShader, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function FillLayoutAreasShader.new(dungeon, config)
    return setmetatable({
        dungeon = dungeon,
        config = config,
    }, FillLayoutAreasShader)
end

local function area_key(area_pos, area_width, area_height)
    return area_pos.x .. "," .. area_pos.y .. "," .. area_width .. "," .. area_height
end

function FillLayoutAreasShader:Process()
    local dungeon = self.dungeon
    local unique_areas = {}
    local area_rectangles = {}

    -- Collect unique layout areas from all rooms across all biomes
    for _, room in ipairs(dungeon.rooms) do
        if room.layout and room.layout.data then
            local data = room.layout.data
            if data.area and data.area.pos then
                local key = area_key(data.area.pos, data.area.width, data.area.height)
                
                -- Only add if we haven't seen this area before
                if not unique_areas[key] then
                    unique_areas[key] = true
                    table.insert(area_rectangles, {
                        x = data.area.pos.x,
                        y = data.area.pos.y,
                        width = data.area.width,
                        height = data.area.height,
                        biome = room.biome,
                    })
                end
            end
        end
    end

    -- Set all tiles within each unique area to be floor tiles
    local tiles_filled = 0
    for _, rectangle in ipairs(area_rectangles) do
        for x = rectangle.x, rectangle.x + rectangle.width - 1 do
            for y = rectangle.y, rectangle.y + rectangle.height - 1 do
                local tile = dungeon.grid:GetTile(x, y)
                if tile and not tile.prefab then
                    tile.floor = true
                    tile.biome = rectangle.biome
                    tiles_filled = tiles_filled + 1
                end
            end
        end
    end

    return true
end

return FillLayoutAreasShader
