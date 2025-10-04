require("tile")
require("grid")
local delaunay = require("tools.delaunay")
local bresenham = require("tools.bresenham")
local raycast = require("tools.raycast")
require("tools.table_ext")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Room = {}
Room.__index = Room

--------------------------------------------------
-- Internal functions
--------------------------------------------------

-- sum of unique x or y values in input points
local function axis_sum(points, axis)
    assert(axis == "x" or axis == "y", "Axis must be specified as a string value.")
    local values = {}

    for _, v in pairs(points) do
        local unique = true

        for i = 1, #values do
            if values[i] == v[axis] then
                unique = false
            end
        end

        if unique then
            table.insert(values, v[axis])
        end
    end

    return #values
end

local function place_doors_on_axis(axis, perp_axis, sum, walls_removed, grid, center)
    local dir, opp

    if axis == "x" then
        dir = 7
        opp = 3
    else
        dir = 5
        opp = 1
    end

    if sum[axis] == 1 then
        -- only 1 or 2 tiles were removed, so all removed tiles can support a door
        if sum[perp_axis] == 1 or sum[perp_axis] == 2 then
            grid:GetTile(walls_removed[1].x, walls_removed[1].y).door = opp
        end
        if sum[perp_axis] == 2 then
            grid:GetTile(walls_removed[2].x, walls_removed[2].y).door = dir
        end
    elseif sum[axis] == 2 then
        if sum[perp_axis] == 1 then
            -- corridor has a width of 1, so place the door on the tile closer to the room performing
            -- the connection.
            if walls_removed[1]:dist(center) < walls_removed[2]:dist(center) then
                grid:GetTile(walls_removed[1].x, walls_removed[1].y).door = opp
            else
                grid:GetTile(walls_removed[2].x, walls_removed[2].y).door = opp
            end
        elseif sum[perp_axis] == 2 then
            -- 2x2 corridor, so pick the 2 tiles closest to the room performing the connection.
            local closest_pt, closest_pt2
            local closest_dist
            local working_dist

            for _, v in pairs(walls_removed) do
                if not closest_pt then
                    closest_pt = v
                    closest_dist = math.abs(center[axis] - v[axis])
                else
                    working_dist = math.abs(center[axis] - v[axis])

                    if working_dist < closest_dist then
                        closest_pt = v
                        closest_dist = working_dist
                        closest_pt2 = nil
                    elseif working_dist == closest_dist then
                        closest_pt2 = v
                    end
                end
            end

            if closest_pt ~= nil and closest_pt2 ~= nil then
                if closest_pt[perp_axis] > closest_pt2[perp_axis] then
                    grid:GetTile(closest_pt.x, closest_pt.y).door = dir
                    grid:GetTile(closest_pt2.x, closest_pt2.y).door = opp
                else
                    grid:GetTile(closest_pt.x, closest_pt.y).door = opp
                    grid:GetTile(closest_pt2.x, closest_pt2.y).door = dir
                end
            end
        end
    end
end

local function get_connection_bias(max, bias)
    local mix = math.random()

    bias = bias * max
    return math.min(math.random() * max * (1 - mix) + bias * mix, 1)
end

local function get_connection_points(src, dest)
    local src_center = src:GetCenter()
    local dest_center = dest:GetCenter()
    local dir = math.random() < 0.5 and 1 or -1
    local room_angle = src_center:angleTo(dest_center) + dir * math.pi / 2
    local max_dist = math.floor(math.sqrt(src.width ^ 2 + src.height ^ 2) / 2)
    local max = src_center:pointAtAngle(room_angle, max_dist)
    local src_new, dest_new
    local dist, angle

    while not src:ContainsPoint(max) do
        if max_dist <= 1 then
            print("Room too small to find suitable corridor.")
            return nil, nil
        end

        max_dist = max_dist - 1
        max = src_center:pointAtAngle(room_angle, max_dist)
    end

    angle = src_center:angleTo(max)
    dist = src_center:dist(max)
    dist = dist * get_connection_bias(src.biome.corridor_style.max_offset, src.biome.corridor_style.offset_bias)
    src_new = src_center:pointAtAngle(angle, dist)
    dest_new = dest_center:pointAtAngle(angle, dist)

    return src_new, dest_new
end

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Room:Create(grid, x, y, width, height)
    local room = {}
    room.width = width
    room.height = height
    room.grid = grid
    room.border = {}
    room.start_node = false
    room.end_node = false
    room.connector = nil
    room.connections = {}
    room.corridors = {}
    room.biome = nil
    room.pos = delaunay.Point(x, y)

    setmetatable(room, self)
    return room
end

function Room:CreatePrefab(filename)
    local room = {}
    room.pos = delaunay.Point(x, y)
    room.border = {}
    room.file = filename
    room.prefab = true
    room.grid, room.connector = Room.LoadRoomData(filename)
    room.width = room.grid.width
    room.height = room.grid.height

    setmetatable(room, self)
    return room
end

function Room:Outline()
    if self.prefab then
        return
    end

    require("roomshapes." .. self.biome.shape.shape)(self.border, self.biome.shape, self.width, self.height)

    local edge_end = self.border[#self.border]
    local edge_xoff = edge_end.x - self.border[1].x
    local edge_yoff = edge_end.y - self.border[1].y

    if edge_xoff ~= 0 and edge_yoff ~= 0 then
        table.insert(self.border, delaunay.Point(edge_end.x - edge_xoff, edge_end.y))
        table.insert(self.border, delaunay.Point(edge_end.x, edge_end.y - edge_yoff))
    end

    for _, point in ipairs(self.border) do
        local tile = self.grid:GetTile(point.x + self.pos.x, point.y + self.pos.y)

        if not tile then
            print(point, self.pos)
            print(self.grid.width, self.grid.height)
        end

        tile.wall = true
    end
end

function Room:ContainsPoint(x, y)
    if type(x) == "table" then
        y = x.y
        x = x.x
    end

    if x > self.pos.x and x <= self.pos.x + self.width and
        y > self.pos.y and y <= self.pos.y + self.height then

        return true
    end

    return false
end

function Room:Intersects(room, x_buffer, y_buffer)
    x_buffer = x_buffer or 0
    y_buffer = y_buffer or 0

    if self.pos.x < room.pos.x + room.width + x_buffer and
        self.pos.x + self.width > room.pos.x - x_buffer and
        self.pos.y < room.pos.y + room.height + y_buffer and
        self.pos.y + self.height > room.pos.y - y_buffer then
            return true
    end

    return false
end

function Room:Separate(other, angle, monoaxial)
    local dir = other:GetCenter():angleTo(self:GetCenter())
    local offset_x = math.cos(angle)
    local offset_y = math.sin(angle)

    if monoaxial then
        if math.abs(offset_x) > math.abs(offset_y) then
            offset_y = 0
        elseif math.abs(offset_y) > math.abs(offset_x) then
            offset_x = 0
        else
            -- If equidistant, move in a random direction. Next pass won't be equidistant.
            if math.random() < 0.5 then
                offset_x = 0
            else
                offset_y = 0
            end
        end
    end

    local rx = math.floor(offset_x + 0.5)
    local ry = math.floor(offset_y + 0.5)

    -- If both would round to zero, set the larger to 1 to force movement
    if rx == 0 and ry == 0 then
        local abs_x = math.abs(offset_x)
        local abs_y = math.abs(offset_y)

        if abs_x > abs_y then
            rx = (offset_x >= 0) and 1 or -1
        elseif abs_y > abs_x then
            ry = (offset_y >= 0) and 1 or -1
        else
            if math.random() < 0.5 then
                rx = (offset_x >= 0) and 1 or -1
            else
                ry = (offset_y >= 0) and 1 or -1
            end
        end
    end

    self:Shift(rx, ry)
end

function Room:AddDoors(walls_removed, other)
    if self.prefab or not walls_removed then
        return
    end

    local sum = {}

    sum.x = axis_sum(walls_removed, "x")
    sum.y = axis_sum(walls_removed, "y")

    if sum.x < 1 or sum.x > 2 or sum.y < 1 or sum.y > 2 then
        return
    end

    local angle1 = self.connections[other.roomid].p1:angleTo(
        other.connections[self.roomid].p1)
    local angle2 = self.connections[other.roomid].p2:angleTo(
        other.connections[self.roomid].p2)
    local angle_avg = (angle1 + angle2) / 2
    local axis, perp_axis

    if angle_avg == math.pi or angle_avg == 0 then
        -- east-west connection (or west-east)
        axis = "x"
        perp_axis = "y"
    elseif angle_avg == math.pi / 2 or angle_avg == 3 * math.pi / 2 then
        -- north-south connection (or south-north)
        axis = "y"
        perp_axis = "x"
    end

    -- only place doors if the corridor is at a perfect 90-degree angle
    if axis and perp_axis then
        place_doors_on_axis(axis, perp_axis, sum, walls_removed, self.grid, self:GetCenter())
    end
end

function Room:ConnectTo(other)
    local width = table.getrange(self.biome.corridor_width)
    local even = (width % 2 == 0) and true or false
    local tiles = {}
    local walls_removed = {}
    local fail = false
    local src, dest = get_connection_points(self, other)

    if not src or not dest then
        return
    end

    table.insert(self.corridors, delaunay.Edge(src, dest))

    local function fill_tile(x, y, clear_wall)
        if x < 1 or y < 1 or x >= self.grid.width or y >= self.grid.height then
            fail = true
            return
        end

        if fail then
            return
        end

        local tile = self.grid:GetTile(x, y)

        if tile.floor then
            if tile.corridor then
                if not tile.corridor[self.roomid] and not self.biome.allow_corridor_intersection then
                    print("Attempted to generate corridor which intersected another corridor, which isn't allowed in this biome.")
                    fail = true
                    return
                end
            elseif not self:ContainsPoint(tile) and not other:ContainsPoint(tile) then
                print("Attempted to generate corridor which intersected a room.")
                fail = true
                return
            end
        end

        tile.floor = true
        tile.corridor = {[self.roomid] = true, [other.roomid] = true}

        if clear_wall and tile.wall then
            tile.wall = false
            table.insert(walls_removed, tile)
        end

        if tile:dist2(src) < tile:dist2(dest) then
            tile.biome = self.biome
        else
            tile.biome = other.biome
        end

        if tiles[x] == nil then
            tiles[x] = {}
            tiles[x][y] = true
        else
            tiles[x][y] = true
        end
    end

    local function fill_corridor(x, y)
        local radius = math.floor((width - 0.5) / 2)
        local clear_wall = true

        fill_tile(x, y, clear_wall)

        for i = 1, radius do
            if i == radius then
                clear_wall = false
            end

            fill_tile(x + i, y, clear_wall)
            fill_tile(x, y + i, clear_wall)
            fill_tile(x - i, y, clear_wall)
            fill_tile(x, y - i, clear_wall)
            fill_tile(x + i, y - i, clear_wall)
            fill_tile(x - i, y + i, clear_wall)
            fill_tile(x - i, y - i, clear_wall)
            fill_tile(x + i, y + i, clear_wall)
        end

        return true
    end

    bresenham.line(src.x, src.y, dest.x, dest.y, fill_corridor)

    if even then
        local dir = (math.random() < 0.5) and -1 or 1

        if math.abs(src.x - dest.x) > math.abs(src.y - dest.y) then
            bresenham.line(src.x, src.y + dir, dest.x, dest.y + dir, fill_corridor)
        elseif math.abs(src.x - dest.x) < math.abs(src.y - dest.y) then
            bresenham.line(src.x + dir, src.y, dest.x + dir, dest.y, fill_corridor)
        end
    end

    for x, v in pairs(tiles) do
        for y in pairs(v) do
            local neighbors = self.grid:CheckNeighbors(x, y, "floor")

            -- Note that we use 8 here rather than the 2nd return of CheckNeighbors because
            -- there should always be a wall at the edge of the grid if tiles are present.
            if #neighbors < 8 then
                self.grid:GetTile(x, y).wall = true
            end
        end
    end

    if fail then
        return nil
    end

    return walls_removed
end

function Room:Compact()
    local min_x = self.width
    local max_x = 0
    local min_y = self.height
    local max_y = 0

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

end

function Room:Clear()
    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x + self.pos.x, y + self.pos.y):Clear()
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

    if self.prefab then
        for cid in pairs(self.connector.nodes) do
            local angle = self.connector.nodes[cid].angle
            local width = self.connector.nodes[cid].width

            self.connector.nodes[cid] = self.connector.nodes[cid]:offset(self.pos.x, self.pos.y)
            self.connector.nodes[cid].angle = angle
            self.connector.nodes[cid].width = width
            self.connector.walls[cid][1] = self.connector.walls[cid][1]:offset(self.pos.x, self.pos.y)
            self.connector.walls[cid][2] = self.connector.walls[cid][2]:offset(self.pos.x, self.pos.y)
        end
    end

    return true
end

function Room:FillBiome()
    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x + self.pos.x, y + self.pos.y):SetBiome(self.biome)
        end
    end
end

function Room:GetCenter()
    --return self.grid:GetTile(self.pos.x + self.width / 2)
    return delaunay.Point(self.pos.x + self.width / 2, self.pos.y + self.height / 2):round()
end

function Room:Shift(x, y)
    local c = {["x"] = x, ["y"] = y}

    if type(x) == "table" then
        c.x = x.x
        c.y = x.y
    end

    self.pos.x = self.pos.x + c.x
    self.pos.y = self.pos.y + c.y
end