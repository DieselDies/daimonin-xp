
--------------------------------------------------
-- Class declaration
--------------------------------------------------
Map = 
{
    width = 24,
    height = 24,
}
Map.__index = Map

function Map:Create(name, music)
    map = {}
    map.name = name
    map.music = music
    map.tiles = {}

    setmetatable(map, self)
end

function Map:SetTile(x, y, tile)
    self.tiles[y * self.width + x] = tile
end

