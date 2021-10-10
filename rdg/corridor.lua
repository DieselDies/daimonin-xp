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

function Corridor:Fill()

    local radius = self.edge.p1.width or self.edge.p2.width or self.radius

    local function plot_point(x, y)
        for dx = -radius, radius do
            for dy = -radius, radius do
                local point = delaunay.Point(x + dx, y + dy)

                if point.x >= 0 and point.x < self.grid.width and
                    point.y >= 0 and point.y < self.grid.height then
                        self.grid:GetTile(point.x, point.y).wall = false
                        self.grid:GetTile(point.x, point.y).floor = true
                end
            end
        end
        return true
    end

    bresenham.line(self.edge.p1.x, self.edge.p1.y, self.edge.p2.x, self.edge.p2.y, plot_point)

    -- TODO: likely a much better way to do this
    local function add_walls(x, y)
        for dx = -radius, radius do
            for dy = -radius, radius do
                local point = delaunay.Point(x + dx, y + dy)

                if point.x >= self.grid.width then
                    point.x = self.grid.width - 1
                end
                if point.y >= self.grid.height then
                    point.y = self.grid.height - 1
                end
                if point.x < 0 then
                    point.x = 0
                end
                if point.y < 0 then
                    point.y = 0
                end

                if point.x == 1 or point.x == self.grid.width - 1 or
                    point.y == 1 or point.y == self.grid.height - 1 then
                        self.grid:GetTile(point.x, point.y).wall = true

                elseif point.x > 0 and point.x < self.grid.width and
                    point.y > 0 and point.y < self.grid.height then

                    local offsets = {-1, 0, 1}

                    for dx2 = 1, 3 do
                        for dy2 = 1, 3 do
                            if point.x + offsets[dx2] >= 0 and
                                point.x + offsets[dx2] < self.grid.width and
                                point.y + offsets[dy2] >= 0 and
                                point.y + offsets[dy2] < self.grid.height and 
                                self.grid:GetTile(point.x + offsets[dx2],
                                    point.y + offsets[dy2]).floor == false then

                                    self.grid:GetTile(point.x, point.y).wall = true
                            end
                        end
                    end                    
                end
            end
        end
        return true
    end

    bresenham.line(self.edge.p1.x, self.edge.p1.y, self.edge.p2.x, self.edge.p2.y, add_walls)

end