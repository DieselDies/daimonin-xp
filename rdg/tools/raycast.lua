local bresenham = require("tools.bresenham")
local delaunay = require("tools.delaunay")

-- Sends a Bresenham line from ox, oy to dx, dy. Returns the point at which
-- grid[status] is something other than 0, false, or nil.
function getStatusBetweenPoints(o, d, grid, status, ignore_ends)
    local collision = nil

    local function check_wall(x, y)
        if ignore_ends and ((x == o.x and y == o.y) or (x == d.x and y == d.y)) then
            return true
        end

        if grid:GetTile(x, y)[status] then
            collision = delaunay.Point(x, y)
            return false
        end

        return true
    end

    bresenham.line(o.x, o.y, d.x, d.y, check_wall)

    return collision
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