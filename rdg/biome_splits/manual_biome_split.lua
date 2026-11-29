require("tools.table_ext")

local ManualBiomeSplit = {}
ManualBiomeSplit.__index = ManualBiomeSplit

local function get_range_values(range)
    if range.min ~= nil then
        return range.min[0], range.max[0]
    end
    return range[1], range[2]
end

setmetatable(ManualBiomeSplit, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function ManualBiomeSplit.new(dungeon)
    return setmetatable({
        dungeon = dungeon,
    }, ManualBiomeSplit)
end

function ManualBiomeSplit:Process()
    local biome_count = #self.dungeon.biomes
    local configured_boundaries = self.dungeon.biome_split.boundaries

    if #configured_boundaries ~= biome_count then
        print("Manual biome split requires exactly one length for each biome index.")
        return false
    end

    local biome_boundaries = {}
    local length = 0
    for i, biome_length_range in ipairs(configured_boundaries) do
        local min_len, max_len = get_range_values(biome_length_range.length)
        local biome_length = math.random(min_len, max_len)
        length = length + biome_length
        if i < biome_count then
            biome_boundaries[i] = length
        end
    end

    self.dungeon.length = length
    self.dungeon.biome_boundaries = biome_boundaries
    return true
end

return ManualBiomeSplit
