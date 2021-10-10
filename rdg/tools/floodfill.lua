
--------------------------------------------------
-- Flood-fills a given shape by calling the callback on each point
-- within the shape. The boundary function is used to toggle whether we're
-- inside the bounds or not.
--------------------------------------------------
local function floodfill(width, height, x, y, boundary, callback, include_bounds, visited)
    if visited(x, y) then
        return
    end

    -- if this is a boundary tile, don't continue flooding.
    if boundary(x, y) == true then
        if include_bounds == true then
            callback(x, y)
        end

        return
    end

    callback(x, y)
    floodfill(width, height, x + 1, y, boundary, callback, include_bounds, visited)
    floodfill(width, height, x - 1, y, boundary, callback, include_bounds, visited)
    floodfill(width, height, x + 1, y + 1, boundary, callback, include_bounds, visited)
    floodfill(width, height, x - 1, y - 1, boundary, callback, include_bounds, visited)
    floodfill(width, height, x, y + 1, boundary, callback, include_bounds, visited)
    floodfill(width, height, x, y - 1, boundary, callback, include_bounds, visited)
    floodfill(width, height, x + 1, y - 1, boundary, callback, include_bounds, visited)
    floodfill(width, height, x - 1, y + 1, boundary, callback, include_bounds, visited)
end

return floodfill