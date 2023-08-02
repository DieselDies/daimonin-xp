require("conf")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Tile = 
{
    x = -1,
    y = -1,
    wall = false,
    floor = false,
    decor = nil,
    mob = false,
    boss = false,
    prefab = nil,
    biome = 1,
}
Tile.__index = Tile

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Tile:Create(x, y)
    tile = {}
    tile.x = x
    tile.y = y

    setmetatable(tile, self)
    return tile
end

function Tile:EmptyFloor()
    if self.floor and
        not self.wall and
        not self.mob and
        not self.prefab then

        return true
    end
    return false
end

function Tile:IsEmpty()
    if not self.floor and
        not self.prefab and
        not self.wall then

        return true
    end
end

function Tile:Clear()
    self.wall = false
    self.decor = false
    self.mob = false
    self.floor = false
    self.prefab = false
    --self.biome = 1
end

function Tile:SetBiome(biome)
    self.biome = biome
end

function Tile:AddPrefab(prefab)
    if self.prefab == nil then
        self.prefab = {}
    end

    for attr, val in pairs(prefab) do
        if self[attr] ~= nil or attr == "blocked" then
            self[attr] = val
        end
    end

    table.insert(self.prefab, prefab)
end

-- Check that a feature tile is compatible with this tile
function Tile:MatchFeature(other)
    if self.prefab then
        return false
    end

    if self.wall ~= other.wall then
        return false
    end

    -- If a tile has a floormask but not a floor, allow the generation
    -- to pick the floor tile.
    if other.floor and not self.floor then
        return false
    end

    return true
end