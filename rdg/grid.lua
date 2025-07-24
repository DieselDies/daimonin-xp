require "tile"

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Grid =
{
    width = 24,
    height = 24,
    num_tiles = 0,
}
Grid.__index = Grid

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Grid:Create(width, height)
    grid = {}
    grid.width = width + 1
    grid.height = height + 1
    grid.tiles = {}

    for x = 1, grid.width do
        table.insert(grid.tiles, {})
        for y = 1, grid.height do
            table.insert(grid.tiles[x], Tile:Create(x, y))
        end
    end   

    setmetatable(grid, self)
    return grid
end

function Grid:GetTile(x, y)
    local c = {["x"] = x, ["y"] = y}

    if type(x) == "table" then
        c.x = x.x
        c.y = x.y
    end

    return self.tiles[c.x][c.y]
end

function Grid:CopyTo(other, off_x, off_y)
    for x = 1, self.width do
        for y = 1, self.height do
            local biome = other.tiles[off_x + x][off_y + y].biome
            other.tiles[off_x + x][off_y + y] = self.tiles[x][y]
            other.tiles[off_x + x][off_y + y].x = off_x + x
            other.tiles[off_x + x][off_y + y].y = off_y + y

            -- maintain the underlying tileset, which is used in the connection phase
            other.tiles[off_x + x][off_y + y]:SetBiome(biome)
        end
    end
end