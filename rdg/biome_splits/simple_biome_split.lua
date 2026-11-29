require("tools.table_ext")

local SimpleBiomeSplit = {}
SimpleBiomeSplit.__index = SimpleBiomeSplit

local function get_range_values(range)
    if range.min ~= nil then
        return range.min[0], range.max[0]
    end
    return range[1], range[2]
end

setmetatable(SimpleBiomeSplit, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function SimpleBiomeSplit.new(dungeon)
    return setmetatable({
        dungeon = dungeon,
    }, SimpleBiomeSplit)
end

function SimpleBiomeSplit:Process()
    local length_range = self.dungeon.biome_split.length
    local min_length, max_length = get_range_values(length_range)
    local length = math.random(min_length, max_length)
    local biome_count = #self.dungeon.biomes
    local biome_length = length / biome_count
    local biome_boundaries = {}

    for i = 1, biome_count - 1 do
        table.insert(biome_boundaries, math.floor(i * biome_length + math.random(0.5, 1)))
    end

    self.dungeon.length = length
    self.dungeon.biome_boundaries = biome_boundaries
    return true
end

return SimpleBiomeSplit
