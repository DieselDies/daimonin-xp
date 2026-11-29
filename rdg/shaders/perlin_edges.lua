-- Shader to add Perlin-noise walls around layout area edges.
-- Fill density fades across the area edge according to the noise field.

require("tools.table_ext")
local perlin = require("tools.perlin")

local PerlinEdgesShader = {}
PerlinEdgesShader.__index = PerlinEdgesShader

setmetatable(PerlinEdgesShader, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function PerlinEdgesShader.new(dungeon, config)
    return setmetatable({
        dungeon = dungeon,
        config = config,
    }, PerlinEdgesShader)
end

local function area_key(area_pos, area_width, area_height)
    return area_pos.x .. "," .. area_pos.y .. "," .. area_width .. "," .. area_height
end

function PerlinEdgesShader:Process()
    local dungeon = self.dungeon
    local density = math.max(0, math.min(1, self.config.params.density))
    local noise_scale = math.max(0.001, self.config.params.noise_scale)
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
        local min_fill_depth = table.getrandom(self.config.params.min_fill_depth)
        local max_fill_depth = table.getrandom(self.config.params.max_fill_depth)
        min_fill_depth, max_fill_depth =
            math.min(min_fill_depth, max_fill_depth), math.max(min_fill_depth, max_fill_depth)
        local x1, y1 = area.x, area.y
        local x2, y2 = area.x + area.width - 1, area.y + area.height - 1

        for x = x1, x2 do
            for y = y1, y2 do
                local ring = math.min(x - x1, x2 - x, y - y1, y2 - y) + 1
                local depth_noise = math.max(0, math.min(1,
                    (perlin:noise(x * noise_scale, y * noise_scale, 17) + 1) / 2))
                local fill_depth = min_fill_depth + depth_noise * (max_fill_depth - min_fill_depth)

                if ring <= fill_depth then
                    local fill_density = (1 - (ring - 1) / fill_depth) * density
                    local noise = math.max(0, math.min(1,
                        (perlin:noise(x * noise_scale, y * noise_scale) + 1) / 2))
                    if noise <= fill_density then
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

return PerlinEdgesShader
