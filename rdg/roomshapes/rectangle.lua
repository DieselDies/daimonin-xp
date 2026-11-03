local bresenham = require("tools.bresenham")
require("tools.delaunay")

local function bresenham_plot(x, y, _, points)
    local point = Point(x, y)
    if points[#points] ~= point then
        table.insert(points, point)
    end
    return true
end

return function(out, data, width, height)
    out = out or {}
    local vertices = {
        {x = 1, y = 1},
        {x = 1, y = height},
        {x = width, y = height},
        {x = width, y = 1},
        {x = 1, y = 1},
    }

    for i = 1, #vertices - 1 do
        local first = vertices[i]
        local last = vertices[i + 1]
        bresenham.line(first.x, first.y, last.x, last.y, bresenham_plot, out)
    end

    table.remove(out, #out)
end
