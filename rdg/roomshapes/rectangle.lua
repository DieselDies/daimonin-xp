local bresenham = require("tools.bresenham")
local delaunay = require("tools.delaunay")

local function bresenham_plot(x, y, _, tbl)
    local pt = delaunay.Point(x, y)

    -- covers 1 of the corner cases. The other is covered by removing the last index in the whole array
    if tbl[#tbl] ~= pt then
        table.insert(tbl, delaunay.Point(x, y))
    end
    return true
end

function GenerateEdges(out, data, width, height)
    out = out or {}
    local width = math.floor(width)
    local height = math.floor(height)

    local verts =
    {
        {x = 1, y = 1},
        {x = 1, y = height},
        {x = width, y = height},
        {x = width, y = 1},
        {x = 1, y = 1},
    }

    -- plot a line connecting each sample point 
    for i = 1, #verts - 1 do
        local x1 = verts[i].x
        local y1 = verts[i].y
        local x2 = verts[i + 1].x
        local y2 = verts[i + 1].y
        
        bresenham.line(x1, y1, x2, y2, bresenham_plot, out)
    end

    -- Don't duplicate the first corner
    table.remove(out, #out)
end

return GenerateEdges