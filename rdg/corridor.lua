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
-- Internal functions
--------------------------------------------------
local function find_corridor_verts(grid, edge)
    local walls = {}

    local function mark_wall(x, y)
        if grid:GetTile(x, y).wall or grid:GetTile(x, y).prefab then
            table.insert(walls, delaunay.Point(x, y))
            return false
        end

        return true
    end

    bresenham.line(edge.p1.x, edge.p1.y, edge.p2.x, edge.p2.y, mark_wall)
    bresenham.line(edge.p2.x, edge.p2.y, edge.p1.x, edge.p1.y, mark_wall)

    return delaunay.Edge(walls[1], walls[2])
end

local function angle_from_points(p1, p2, x, y)
    local theta1 = math.atan2(p1.y - y, p1.x - x)
    local theta2 = math.atan2(p2.y - y, p2.x - x)
    local dtheta = theta2 - theta1

    while dtheta > math.pi do
        dtheta = dtheta - 2 * math.pi
    end

    while dtheta < -math.pi do
        dtheta = dtheta + 2 * math.pi
    end

    return dtheta;
end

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

-- TODO: Since we already have a rectangle representing the corridor,
-- just return it from this func and Corr:Fill() and call a different 
-- function to deal with biome transition
function Corridor.AddWalls(grid, line1_full, line2_full)
    local function add_wall(x, y)

        if not grid:GetTile(x, y).prefab then
            grid:GetTile(x, y).wall = true
        end
        return true
    end

    local line1 = find_corridor_verts(grid, line1_full)
    local line2 = find_corridor_verts(grid, line2_full)

    local min_x = math.min(line1_full.p1.x, line1_full.p2.x, line2_full.p1.x, line2_full.p2.x)
    local min_y = math.min(line1_full.p1.y, line1_full.p2.y, line2_full.p1.y, line2_full.p2.y)
    local max_x = math.max(line1_full.p1.x, line1_full.p2.x, line2_full.p1.x, line2_full.p2.x)
    local max_y = math.max(line1_full.p1.y, line1_full.p2.y, line2_full.p1.y, line2_full.p2.y)

    for x = min_x, max_x do
        for y = min_y, max_y do
            local sum = angle_from_points(line1_full.p1, line1_full.p2, x, y)
            sum = sum + angle_from_points(line1_full.p2, line2_full.p2, x, y)
            sum = sum + angle_from_points(line2_full.p2, line2_full.p1, x, y)
            sum = sum + angle_from_points(line2_full.p1, line1_full.p1, x, y)

            if math.abs(sum) >= math.pi then
                if not grid:GetTile(x, y).prefab then
                    grid:GetTile(x, y):Clear()
                end
            end
        end
    end

    bresenham.line(line1.p1.x, line1.p1.y, line1.p2.x, line1.p2.y, add_wall)
    bresenham.line(line2.p1.x, line2.p1.y, line2.p2.x, line2.p2.y, add_wall)

    return line1, line2
end

function Corridor:Fill()
    local radius = self.edge.p1.width or self.edge.p2.width or self.radius

    local line1_full = self.edge:parallelTranslate(radius / 2)
    local line2_full = self.edge:parallelTranslate(-radius / 2)
    line1_full:round()
    line2_full:round()

    return Corridor.AddWalls(self.grid, line1_full, line2_full)
end