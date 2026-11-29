require "tile"

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Grid = {}
Grid.__index = Grid

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Grid:Create(width, height)
    local grid = {}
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

    if not self.tiles[c.x] then
        return nil
    end

    return self.tiles[c.x][c.y]
end

function Grid:Compress(min_x, min_y, max_x, max_y, move_tiles)
    local new_width = max_x - min_x + 1
    local new_height = max_y - min_y + 1

    if move_tiles then
        local tiles = {}

        for x = 1, new_width do
            tiles[x] = {}
            for y = 1, new_height do
                local tile = self.tiles[x + min_x - 1][y + min_y - 1]
                tiles[x][y] = tile
                tile.x = x
                tile.y = y
            end
        end

        self.tiles = tiles
    else
        for x = 1, self.width do
            if x > new_width then
                self.tiles[x] = nil
            else
                for y = new_height + 1, self.height do
                    self.tiles[x][y] = nil
                end
            end
        end
    end

    self.width = new_width
    self.height = new_height
end

function Grid:Expand(width, height)
    width = math.max(width, self.width)
    height = math.max(height, self.height)

    for x = 1, width do
        if not self.tiles[x] then
            self.tiles[x] = {}
        end

        for y = 1, height do
            if not self.tiles[x][y] then
                self.tiles[x][y] = Tile(x, y)
            end
        end
    end

    self.width = width
    self.height = height
end

function Grid:CopyTo(other, off_x, off_y)
    if off_x < 1 or off_y < 1 or
        not other.tiles[off_x + self.width - 1] or
        not other.tiles[off_x + self.width - 1][off_y + self.height - 1] then
        return false
    end

    for x = 1, self.width do
        for y = 1, self.height do
            self.tiles[x][y]:CopyTo(other.tiles[off_x + x - 1][off_y + y - 1])
        end
    end

    return true
end

-- Checks a tile's 8 neighbors for a specific status (wall, floor, etc.) and returns a table of all
-- matching neighbors, as well as the number of neighbor tiles which exist (should be 8 except in
-- the case of a check at the boundary of the grid).
function Grid:CheckNeighbors(x, y, check)
    local neighbors = {}
    local possible_neighbors = 0

    for ix = -1, 1 do
        for iy = -1, 1 do
            if ix ~= 0 or iy ~= 0 then
                if self.tiles[x + ix] and self.tiles[x + ix][y + iy] then
                    possible_neighbors = possible_neighbors + 1

                    if type(check) == "table" then
                        for _, c in ipairs(check) do
                            if self.tiles[x + ix] and self.tiles[x + ix][y + iy][c] then
                                table.insert(neighbors, self.tiles[x + ix][y + iy])
                            end
                        end
                    else
                        if self.tiles[x + ix] and self.tiles[x + ix][y + iy][check] then
                            table.insert(neighbors, self.tiles[x + ix][y + iy])
                        end
                    end
                end
            end
        end
    end

    return neighbors, possible_neighbors
end

function Grid:UpdateNeighbors(x, y, changes)
    local changed_tiles = {}

    for k, v in pairs(changes) do
        for ix = -1, 1 do
            for iy = -1, 1 do
                if ix ~= 0 or iy ~= 0 then
                    if self.tiles[x + ix] and self.tiles[x + ix][y + iy] then
                        if self.tiles[x + ix][y + iy][k] ~= v then
                            table.insert(changed_tiles, self.tiles[x + ix][y + iy])
                            self.tiles[x + ix][y + iy][k] = v
                        end
                    end
                end
            end
        end
    end

    return changed_tiles
end
