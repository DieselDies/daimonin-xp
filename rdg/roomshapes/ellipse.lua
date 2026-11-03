local perlin = require("tools.perlin")
local bresenham = require("tools.bresenham")
require("tools.delaunay")

return function(out, data, width, height)
    out = out or {}
    local previous = nil
    local function bresenham_plot(x, y, _, points)
        if previous ~= nil then
            local x_offset = x - previous.x
            local y_offset = y - previous.y
            if x_offset ~= 0 and y_offset ~= 0 then
                table.insert(points, Point(x - x_offset, y))
                table.insert(points, Point(x, y - y_offset))
            end
        end

        table.insert(points, Point(x, y))
        previous = points[#points]
        return true
    end

    local center = {x = width / 2, y = height / 2}
    local focus_a = data.focus_weight * width
    local focus_b = data.focus_weight * height
    local vertices = {}
    local seed = math.random()

    for i = 1, data.samples do
        local theta = (i - 1) * math.pi * 2 / (data.samples - 1)
        local r = focus_a * focus_b / math.sqrt(
            (focus_b * math.cos(theta)) ^ 2 + (focus_a * math.sin(theta)) ^ 2)
        local noise = perlin:noise(r * math.cos(theta), r * math.sin(theta), r * seed)
        r = r + data.noise_weight * noise

        local x = math.floor(center.x + r * math.cos(theta))
        local y = math.floor(center.y + r * math.sin(theta))
        x = math.min(width, math.max(1, x))
        y = math.min(height, math.max(1, y))
        table.insert(vertices, Point(x, y))
    end

    table.insert(vertices, vertices[1])
    for i = 1, #vertices - 1 do
        local first = vertices[i]
        local last = vertices[i + 1]
        bresenham.line(first.x, first.y, last.x, last.y, bresenham_plot, out)
    end
    table.remove(out, #out)
end
