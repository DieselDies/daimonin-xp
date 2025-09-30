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
            table.insert(grid.tiles[x], Tile(x, y))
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

-- Checks a tile's 8 neighbors for a specific status (wall, floor, etc.) and returns a table of all
-- matching neighbors, as well as the number of neighbor tiles which exist (should be 8 except in
-- the case of a check at the boundary of the grid).
function Grid:CheckNeighbors(x, y, check)
    local neighbors = {}
    local possible_neighbors = 0

    if self.tiles[x] and self.tiles[x][y + 1] then
        possible_neighbors = possible_neighbors + 1
        if self.tiles[x][y + 1][check] then
            table.insert(neighbors, self.tiles[x][y + 1])
        end
    end
    if self.tiles[x + 1] and self.tiles[x + 1][y + 1] then
        possible_neighbors = possible_neighbors + 1
        if self.tiles[x + 1][y + 1][check] then
            table.insert(neighbors, self.tiles[x + 1][y + 1])
        end
    end
    if self.tiles[x + 1] and self.tiles[x + 1][y] then
        possible_neighbors = possible_neighbors + 1
        if self.tiles[x + 1][y][check] then
            table.insert(neighbors, self.tiles[x + 1][y])
        end
    end
    if self.tiles[x + 1] and self.tiles[x + 1][y - 1] then
        possible_neighbors = possible_neighbors + 1
        if self.tiles[x + 1][y - 1][check] then
            table.insert(neighbors, self.tiles[x + 1][y - 1])
        end
    end
    if self.tiles[x] and self.tiles[x][y - 1] then
        possible_neighbors = possible_neighbors + 1
        if self.tiles[x][y - 1][check] then
            table.insert(neighbors, self.tiles[x][y - 1])
        end
    end
    if self.tiles[x - 1] and self.tiles[x - 1][y - 1] then
        possible_neighbors = possible_neighbors + 1
        if self.tiles[x - 1][y - 1][check] then
            table.insert(neighbors, self.tiles[x - 1][y - 1])
        end
    end
    if self.tiles[x - 1] and self.tiles[x - 1][y] then
        possible_neighbors = possible_neighbors + 1
        if self.tiles[x - 1][y][check] then
            table.insert(neighbors, self.tiles[x - 1][y])
        end
    end
    if self.tiles[x - 1] and self.tiles[x - 1][y + 1] then
        possible_neighbors = possible_neighbors + 1
        if self.tiles[x - 1][y + 1][check] then
            table.insert(neighbors, self.tiles[x - 1][y + 1])
        end
    end

    return neighbors, possible_neighbors
end
