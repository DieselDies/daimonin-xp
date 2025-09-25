require("conf")
local delaunay = require("tools.delaunay")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Tile = {}
setmetatable(Tile,
{
    __call = function(t, ...)
        delaunay.Point.__init(t, ...)
        return t:new(t, ...)
    end,

    __index = delaunay.Point,
})

--------------------------------------------------
-- Public functions
--------------------------------------------------

local once = false

function Tile:new()
    local tile = {}
    
    setmetatable(tile, self)
    self.__index = self

    for k,v in pairs(delaunay.Point) do
        if not rawget(self,k) and k:match("^__") then
            self[k] = v
        end
    end

    tile.wall = false
    tile.floor = false
    tile.door = nil
    tile.decor = nil
    tile.mob = false
    tile.boss = false
    tile.prefab = nil
    tile.biome = nil

    return tile
end

function Tile:Clear()
    self.wall = false
    self.door = nil
    self.decor = false
    self.mob = false
    self.floor = false
    self.prefab = false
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

    if self.door ~= other.door then
        return false
    end

    -- If a tile has a floormask but not a floor, allow the generation
    -- to pick the floor tile.
    if other.floor and not self.floor then
        return false
    end

    return true
end