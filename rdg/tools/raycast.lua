local bresenham = require("tools.bresenham")
local delaunay = require("tools.delaunay")

-- Sends a Bresenham line from ox, oy to dx, dy. Returns the point at which
-- grid[status] is something other than 0, false, or nil.
function getStatusBetweenPoints(o, d, grid, status, ignore_ends)
    local tile = nil

    local function check_wall(x, y)
        if ignore_ends and ((x == o.x and y == o.y) or (x == d.x and y == d.y)) then
            return true
        end

        tile = grid:GetTile(x, y)

        if tile[status] then
            return false
        end

        tile = nil
        return true
    end

    bresenham.line(o.x, o.y, d.x, d.y, check_wall)

    return tile
end

function getPointsBetweenPoints(o, d)
    local points = {}

    local function traverse(x, y)
        table.insert(points, delaunay.Point(x, y))
        return true
    end

    bresenham.line(o.x, o.y, d.x, d.y, traverse)

    return points
end

return {
    ["getStatusBetweenPoints"] = getStatusBetweenPoints,
    ["getPointsBetweenPoints"] = getPointsBetweenPoints,
}