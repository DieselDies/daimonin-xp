local perlin = require("tools.perlin")
local bresenham = require("tools.bresenham")
local delaunay = require("tools.delaunay")

local prev_point = nil
local function bresenham_plot(x, y, _, tbl)

    -- When the "walking" pixel moves diagonally, we must fill in a point
    -- next to or above/below it because players can move diagonally
    if prev_point ~= nil then
        local xoff = x - prev_point.x
        local yoff = y - prev_point.y

        if xoff ~= 0 and yoff ~= 0 then
            table.insert(tbl, delaunay.Point(x - xoff, y))
            table.insert(tbl, delaunay.Point(x, y - yoff))
        end
    end

    table.insert(tbl, delaunay.Point(x, y))
    prev_point = tbl[#tbl]
    return true
end

-- TODO: it is likely that the possible outputs are very finite and also
-- very similar. perlin noise should be randomly seeded to ensure diversity
function GenerateEdges(out, data)
    out = out or {}
    prev_point = nil -- reset diagonal-fill tracking

    local radius = data.width / 2 * data.radius_factor
    local center = {x = data.width / 2, y = data.height / 2}
    local verts = {}
    
    -- sample a number of points on a circle
    for i = 1, data.samples do
        local theta = (i - 1) * math.pi * 2 / (data.samples - 1)
        local r = radius
        local seed = math.random()
        
        -- apply gradiented noise to each point
        local noise = perlin:noise(r * math.cos(theta), r * math.sin(theta), r * seed)
        r = r + data.noise_weight * noise

        -- convert back to cartesian
        local x = math.floor(center.x + r * math.cos(theta))
        local y = math.floor(center.y + r * math.sin(theta))

        -- ensure all points are within the bounds of the room
        x = math.min(data.width, math.max(1, x))
        y = math.min(data.height, math.max(1, y))

        table.insert(verts, delaunay.Point(x, y))
    end

    -- plot a line connecting each sample point 
    for i = 1, #verts - 1 do
        local x1 = verts[i].x
        local y1 = verts[i].y
        local x2 = verts[i + 1].x
        local y2 = verts[i + 1].y
        local prev = (i > 1) and verts[i - 1] or nil

        bresenham.line(x1, y1, x2, y2, bresenham_plot, out)
    end
end

return GenerateEdges