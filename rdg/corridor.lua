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
function Corridor:Create(grid, connections)
    local corridor = {}
    corridor.grid = grid
    corridor.connections = connections
    corridor.filled = false

    setmetatable(corridor, self)

    return corridor
end

function Corridor:AddWalls(grid, biome)
    local function add_wall(x, y)

        if not grid:GetTile(x, y).prefab then
            grid:GetTile(x, y).wall = true
            grid:GetTile(x, y):SetBiome(biome)
        end
        return true
    end

    local line1 = self.connections[1]
    local line2 = self.connections[2]

    bresenham.line(line1.p1.x, line1.p1.y, line1.p2.x, line1.p2.y, add_wall)
    bresenham.line(line2.p1.x, line2.p1.y, line2.p2.x, line2.p2.y, add_wall)
end

function Corridor:Fill()
    local radius = self.edge.p1.width or self.edge.p2.width or self.radius

    local line1_full = self.edge:parallelTranslate(radius / 2):round()
    local line2_full = self.edge:parallelTranslate(-radius / 2):round()

    return Corridor.AddWalls(self.grid, line1_full, line2_full)
end