local bresenham = require("tools.bresenham")

local function bresenham_plot(x, y, _, tbl)
    table.insert(tbl, {["x"] = x, ["y"] = y})
    return true
end

function GenerateEdges(out, data)
    out = out or {}
    local width = math.floor(data.width)
    local height = math.floor(data.height)

    local verts =
    {
        {x = math.floor(0.15 * data.width), y = math.floor(0.85 * data.height)},
        {x = math.floor(0.85 * data.width), y = math.floor(0.85 * data.height)},
        {x = math.floor(0.85 * data.width), y = math.floor(0.15 * data.height)},
        {x = math.floor(0.15 * data.width), y = math.floor(0.15 * data.height)},
        {x = math.floor(0.15 * data.width), y = math.floor(0.85 * data.height)},
    }

    -- plot a line connecting each sample point 
    for i = 1, #verts - 1 do
        local x1 = verts[i].x
        local y1 = verts[i].y
        local x2 = verts[i + 1].x
        local y2 = verts[i + 1].y
        
        bresenham.line(x1, y1, x2, y2, bresenham_plot, out)
    end
end

return GenerateEdges