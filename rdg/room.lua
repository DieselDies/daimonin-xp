require("tile")
require("grid")
local delaunay = require("tools.delaunay")
local deepcopy = require("tools.deepcopy")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Room = {}
Room.__index = Room

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Room:Create(grid, width, height)
    room = {}
    room.width = width
    room.height = height
    room.grid = grid
    room.edge = {}
    room.start_node = false
    room.end_node = false
    room.biome = 1

    local x = math.floor(grid.width / 2 + math.random(-5, 5))
    local y = math.floor(grid.height / 2 + math.random(-5, 5))
    room.pos = delaunay.Point(x, y)

    setmetatable(room, self)
    return room
end

function Room:CreatePrefab(filename)
    room = {}
    room.pos = delaunay.Point(x, y)
    room.edge = {}
    room.prefab = {}
    room.prefab.file = filename

    room.prefab.grid, room.prefab.connections, room.width, room.height =
        Room.LoadRoomData(filename)

    setmetatable(room, self)
    return room
end

function Room:Generate(template)

    if self.prefab then
        return
    end

    local tile
    local edge_data = deepcopy(template.edge_data)
    edge_data.width = self.width
    edge_data.height = self.height

    local edgefunc = require("roomshapes." .. template.shape)

    edgefunc(self.edge, edge_data)

    local edge_end = self.edge[#self.edge]
    local edge_xoff = edge_end.x - self.edge[1].x
    local edge_yoff = edge_end.y - self.edge[1].y

    if edge_xoff ~= 0 and edge_yoff ~= 0 then
        table.insert(self.edge, delaunay.Point(edge_end.x - edge_xoff, edge_end.y))
        table.insert(self.edge, delaunay.Point(edge_end.x, edge_end.y - edge_yoff))
    end

    local function boundary(x, y)
        for _, v in ipairs(self.edge) do
            if v.x == x and v.y == y then
                return true
            end
        end

        return false
    end

    local function callback(x, y)
        local tile = self.grid:GetTile(x + self.pos.x, y + self.pos.y)
        tile.floor = true
    end

    local function node_visited(x, y)
        return self.grid:GetTile(x + self.pos.x, y + self.pos.y).floor
    end

    -- require("tools.floodfill")(self.width, self.height, math.floor(self.width / 2),
    --                         math.floor(self.height / 2), boundary, callback, true, node_visited)

    for _, point in ipairs(self.edge) do
        tile = self.grid:GetTile(point.x + self.pos.x, point.y + self.pos.y)
        tile.wall = true
    end
end

function Room:ContainsPoint(x, y)
    if x >= self.pos.x and x < self.pos.x + self.width and 
        y >= self.pos.y and y < self.pos.y + self.height then
            return true
    end

    return false
end

function Room:Intersects(room, x_buffer, y_buffer)
    x_buffer = x_buffer or 0
    y_buffer = y_buffer or 0

    if self.pos.x <= room.pos.x + room.width + x_buffer and
        self.pos.x + self.width >= room.pos.x - x_buffer and
        self.pos.y <= room.pos.y + room.height + y_buffer and
        self.pos.y + self.height >= room.pos.y - y_buffer then
            return true
    end

    return false
end

function Room:Separate(others, x_magnitude, y_magnitude)
    local count = 0
    local x_force = 0
    local y_force = 0

    for _, room in ipairs(others) do
        if room ~= this then
            local dist = Room.GetCenter(self):dist(Room.GetCenter(room))

            -- concentric rooms will give infinity otherwise
            if dist == 0 then
                dist = 1
            end

            if self ~= room and room:Intersects(self, x_magnitude, y_magnitude) then
                local x_diff = (room.pos.x - self.pos.x) / dist
                local y_diff = (room.pos.y - self.pos.y) / dist

                x_force = x_force + x_diff
                y_force = y_force + y_diff

                count = count + 1
            end
        end
    end

    if self.pos.x <= 0 then
        x_force = x_force - math.abs(self.pos.x)
        count = count + 1
    end
    if self.pos.y <= 0 then
        y_force = y_force - math.abs(self.pos.y)
        count = count + 1
    end
    if self.pos.x + self.width >= self.grid.width then
        x_force = x_force + self.pos.x + self.width - self.grid.width + 1
        count = count + 1
    end
    if self.pos.y + self.height >= self.grid.height then
        y_force = y_force + self.pos.y + self.height - self.grid.height + 1
        count = count + 1
    end

    if count > 0 and (x_force ~= 0 or y_force ~= 0) then
        x_force = x_force / count
        y_force = y_force / count

        local vector = math.sqrt(x_force ^ 2 + y_force ^ 2)

        x_force = x_force / vector * x_magnitude
        y_force = y_force / vector * y_magnitude

        self.pos.x = math.floor(self.pos.x - x_force)
        self.pos.y = math.floor(self.pos.y - y_force)
    end
end

function Room:GetConnectionPoint(x1, y1, x2, y2)
    local edge_intersect = nil

    x1 = math.floor(x1 - self.pos.x)
    x2 = math.floor(x2 - self.pos.x)
    y1 = math.floor(y1 - self.pos.y)
    y2 = math.floor(y2 - self.pos.y)

    local function check_intersect(x, y)
        for _, point in ipairs(self.edge) do
            if point.x == x and point.y == y then
                edge_intersect = {x = x, y = y}
                return false
            end
        end

        return true
    end

    require("tools.bresenham").line(x1, y1, x2, y2, check_intersect)

    return delaunay.Point(self.pos.x + edge_intersect.x, self.pos.y + edge_intersect.y)
end

function Room:Compact()
    local min_x = self.width
    local max_x = 0
    local min_y = self.height
    local max_y = 0

    for _, point in ipairs(self.edge) do
        if point.x > max_x then
            max_x = point.x
        end
        if point.x < min_x then
            min_x = point.x
        end
        if point.y > max_y then
            max_y = point.y
        end
        if point.y < min_y then
            min_y = point.y
        end
    end

    for _, point in ipairs(self.edge) do
        point.x = point.x - min_x
        point.y = point.y - min_y
    end

    self.pos.x = self.pos.x + min_x - 1
    self.pos.y = self.pos.y + min_y - 1
    self.width = max_x - min_x + 1
    self.height = max_y - min_y + 1

end

function Room:Clear()
    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x + self.pos.x, y + self.pos.y):Clear()
        end
    end
end

function Room:ReplaceWith(other)
    self:Clear()
    other.prefab.grid:CopyTo(self.grid, self.pos.x, self.pos.y)
    self.prefab = other.prefab
end

function Room:SetBiome(biome)
    self.biome = biome

    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x + self.pos.x, y + self.pos.y):SetBiome(biome)
        end
    end
end

function Room.GetCenter(self)
    return delaunay.Point(math.floor(self.pos.x + self.width / 2), math.floor(self.pos.y + self.height / 2))
end
