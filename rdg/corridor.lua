require("grid")
local delaunay = require("tools.delaunay")
local bresenham = require("tools.bresenham")
local deepcopy = require("tools.deepcopy")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Corridor = {}
Corridor.__index = Corridor

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Corridor:Create(grid, edge, data)
    corridor = deepcopy(data)
    corridor.edge = edge
    corridor.grid = grid

    setmetatable(corridor, self)

    return corridor
end

function Corridor:Fill(biome1, biome2)
    local radius = self.edge.p1.width or self.edge.p2.width or self.radius
    local transition = self.edge:length() * math.random(4, 6) / 100
    local biome = biome1
    radius = radius + 2

    local start_x
    local start_y
    local end_x
    local end_y
    local start_x2
    local start_y2
    local end_x2
    local end_y2

    local function plot_point(x, y)
        local point = delaunay.Point(x, y)

        if not self.grid:GetTile(point).floor and
            ((x == start_x and y == start_y) or
            (x == start_x2 and y == start_y2) or
            (x == start_x and y == start_y2) or
            (x == start_x2 and y == start_y) or
            (x == end_x and y == end_y) or
            (x == end_x2 and y == end_y2) or
            (x == end_x and y == end_y2) or
            (x == end_x2 and y == end_y)) then
                self.grid:GetTile(point).wall = true
        -- else
        --     self.grid:GetTile(point).wall = false
        end
        self.grid:GetTile(point).floor = true
        self.grid:GetTile(point):SetBiome(biome1)

        return true
    end

    local function plot_point_with_width(x, y)
        local point = delaunay.Point(x, y)

        -- Calculate the angle between starting point and the intersection, which allows us to
        -- compensate the angle of the perpendicular lines
        local theta = math.atan2(self.edge.p1.y - y, self.edge.p1.x - x)
        local length = radius / 2

        -- Calculate endpoints based on lines perpendicular to the corridor
        start_x = x + length * math.cos(theta + math.pi / 2)
        start_y = y + length * math.sin(theta + math.pi / 2)
        end_x = x + length * math.cos(theta + 3 * math.pi / 2)
        end_y = y + length * math.sin(theta + 3 * math.pi / 2)

        -- Round down since we don't deal in fractional coordinates
        start_x2 = math.floor(start_x)
        start_y2 = math.floor(start_y)
        end_x2 = math.floor(end_x)
        end_y2 = math.floor(end_y)

        -- Unfortunately we must also round up, otherwise there will be gaps between lines
        start_x = math.ceil(start_x)
        start_y = math.ceil(start_y)
        end_x = math.ceil(end_x)
        end_y = math.ceil(end_y)

        -- Render lines using all combinations of rounding up and down to ensure full coverage
        bresenham.line(start_x, start_y, end_x, end_y, plot_point)
        bresenham.line(start_x, start_y2, end_x, end_y2, plot_point)
        bresenham.line(start_x2, start_y, end_x2, end_y, plot_point)
        bresenham.line(start_x2, start_y2, end_x2, end_y2, plot_point)

        return true
    end

    bresenham.line(self.edge.p1.x, self.edge.p1.y, self.edge.p2.x, self.edge.p2.y, plot_point_with_width)
end