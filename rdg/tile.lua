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
    if self.floor and not self.wall and not self.mob and not self.prefab then
        return true
    end
    return false
end

function Tile:Empty()
    -- Objects are not placed on tiles without floor, so this is the
    -- only necessary check
    if not self.floor and not self.prefab then
        return true
    end
end

function Tile:Clear()
    self.wall = nil
    self.decor = nil
    self.mob = nil
    self.floor = nil
    self.prefab = nil
    --self.biome = 1
end

function Tile:SetBiome(biome)
    self.biome = biome
end

function Tile:AddPrefabArch(data)
    if self.prefab == nil then
        self.prefab = {}
    end

    table.insert(self.prefab, data)
end