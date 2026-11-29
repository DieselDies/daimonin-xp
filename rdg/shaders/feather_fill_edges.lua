-- Shader to feather walls around the edges of layout areas.
-- Ring 1 is the outermost tile row/column inside each area. Wall chance
-- decreases linearly with each further ring.

require("tools.table_ext")

local FeatherFillEdgesShader = {}
FeatherFillEdgesShader.__index = FeatherFillEdgesShader

setmetatable(FeatherFillEdgesShader, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function FeatherFillEdgesShader.new(dungeon, config)
    return setmetatable({
        dungeon = dungeon,
        config = config,
    }, FeatherFillEdgesShader)
end

local function area_key(area_pos, area_width, area_height)
    return area_pos.x .. "," .. area_pos.y .. "," .. area_width .. "," .. area_height
end

function FeatherFillEdgesShader:GetLength()
    return math.max(0, math.floor(self.config.params.length))
end

function FeatherFillEdgesShader:Process()
    local dungeon = self.dungeon
    local length = self:GetLength()
    local start_density_range = self.config.params.start_density
    local min_density = start_density_range.min and start_density_range.min[0] or start_density_range[1]
    local max_density = start_density_range.max and start_density_range.max[0] or start_density_range[2]
    local start_density = math.random(min_density, max_density) / 100
    local seen = {}
    local areas = {}

    for _, room in ipairs(dungeon.rooms) do
        local data = room.layout and room.layout.data
        if data and data.area and data.area.pos then
            local key = area_key(data.area.pos, data.area.width, data.area.height)
            if not seen[key] then
                seen[key] = true
                table.insert(areas, {
                    x = data.area.pos.x,
                    y = data.area.pos.y,
                    width = data.area.width,
                    height = data.area.height,
                    biome = room.biome,
                })
            end
        end
    end

    for _, area in ipairs(areas) do
        local x1, y1 = area.x, area.y
        local x2, y2 = area.x + area.width - 1, area.y + area.height - 1

        for x = x1, x2 do
            for y = y1, y2 do
                local ring = math.min(x - x1, x2 - x, y - y1, y2 - y) + 1

                if ring <= length then
                    local chance = start_density * (1 - (ring - 1) / length)
                    if math.random() < chance then
                        local tile = dungeon.grid:GetTile(x, y)
                        if tile and not tile.floor and not tile.wall and not tile.prefab then
                            tile.wall = true
                            tile.biome = tile.biome or area.biome
                        end
                    end
                end
            end
        end
    end

    return true
end

return FeatherFillEdgesShader
