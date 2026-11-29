require("tile")
require("grid")
require("tools.delaunay")
require("tools.table_ext")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Room = {}
Room.__index = Room

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Room:Create(width, height, biome, layout)
    local room = {}
    room.width = width
    room.height = height
    room.grid = Grid:Create(width, height)
    room.border = {}
    room.start_node = false
    room.end_node = false
    room.connector = nil
    room.connections = {}
    room.corridors = {}
    room.biome = biome
    room.layout = layout
    room.pos = Point(1, 1)
    room.ready_for_fill = true

    setmetatable(room, self)
    return room
end

function Room:CreatePrefab(filename, biome)
    local room = {grid = Room.LoadRoomData(filename, biome)}

    if not room.grid then
        print("Unable to load prefab room from file: " .. filename)
        return nil
    end

    room.file = filename
    room.prefab = true
    room.width = room.grid.width - 1
    room.height = room.grid.height - 1
    room.biome = biome
    room.corridors = {}
    room.pos = Point(1, 1)

    setmetatable(room, self)
    return room
end

function Room:Outline()
    if self.prefab then
        return
    end

    require("roomshapes." .. self.biome.shape.shape)(
        self.border, self.biome.shape, self.width, self.height)

    for _, point in ipairs(self.border) do
        local tile = self.grid:GetTile(point.x, point.y)

        if not tile.prefab then
            tile.wall = true
            tile:AssignRoom(self.roomid)
        end
    end
end

function Room:ContainsPoint(x, y)
    if type(x) == "table" then
        y = x.y
        x = x.x
    end

    if x >= self.pos.x and x <= self.pos.x + self.width and
        y >= self.pos.y and y <= self.pos.y + self.height then

        return true
    end

    return false
end

function Room:Intersects(room, x_buffer, y_buffer)
    x_buffer = x_buffer or 0
    y_buffer = y_buffer or 0

    if self.pos.x + self.width >= room.pos.x - x_buffer and
        self.pos.y + self.height >= room.pos.y - y_buffer and
        self.pos.x <= room.pos.x + room.width + x_buffer and
        self.pos.y <= room.pos.y + room.height + y_buffer then
            return true
    end

    return false
end

function Room:ConnectTo(other, use_other_settings)
    local src, dest = self, other
    if use_other_settings then
        src, dest = other, self
    end

    local connection_type = require("connections." .. src.biome.corridor_style.corridor_style)
    local walls_removed = connection_type:Connect(src, dest)

    if use_other_settings and type(walls_removed) == "table" then
        walls_removed = {self = walls_removed.other, other = walls_removed.self}
    end

    return walls_removed
end

function Room:Compact()
    local min_x = self.width + 1
    local max_x = 0
    local min_y = self.height + 1
    local max_y = 0

    if self.prefab then
        return
    end

    for _, point in ipairs(self.border) do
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

    for _, point in ipairs(self.border) do
        point.x = point.x - min_x
        point.y = point.y - min_y
    end

    self.pos.x = self.pos.x + min_x
    self.pos.y = self.pos.y + min_y
    self.width = max_x - min_x
    self.height = max_y - min_y
    self.grid:Compress(min_x, min_y, max_x, max_y, true)

end

function Room:Clear()
    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x, y):Clear()
        end
    end
end

function Room:ReplaceWith(other)
    if other.width > self.width or other.height > self.height then
        return false
    end

    self:Clear()

    for k, v in pairs(other) do
        if k ~= "grid" and k ~= "pos" then
            self[k] = v
        end
    end

    other.grid:CopyTo(self.grid, self.pos.x, self.pos.y)

    return true
end

function Room:FillBiome()
    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x, y):SetBiome(self.biome)
        end
    end
end

function Room:GetCenter()
    return Point(self.pos.x + self.width / 2, self.pos.y + self.height / 2):round()
end

function Room:Shift(x, y)
    local c = {["x"] = x, ["y"] = y}

    if type(x) == "table" then
        c.x = x.x
        c.y = x.y
    end

    self.pos.x = self.pos.x + c.x
    self.pos.y = self.pos.y + c.y
    self.pos = self.pos:round()
end

function Room:PlaceOnGrid(grid)
    if not self.grid:CopyTo(grid, self.pos.x, self.pos.y) then
        return false
    end

    self.grid = grid

    return true
end
