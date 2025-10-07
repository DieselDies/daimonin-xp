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

-- Calculates a line segment starting at the center of the source room and running at a 90° angle to the line
-- segment between the source room's center and the destination room's center. Then use the biasing function
-- to pick a point on that line, and calculate the corresponding point for the other room.
-- TODO: This does not support connections which cross over the centerline of the two rooms. That should
-- be simple enough to implement - just repeat the src calcs on the dest room rather than reusing the results
-- of the src calcs. But that should be configurable with generation parameters.
-- TODO: This also does not add in a buffer for corridor width, meaning a corridor generated at the edge of
-- a room may extend past the room boundaries. This might be fine? I haven't decided.
local function get_connection_points(src, dest, style)
    local src_center = src:GetCenter()
    local dest_center = dest:GetCenter()
    local dir = math.random() < 0.5 and 1 or -1
    local room_angle = src_center:angleTo(dest_center) + dir * math.pi / 2
    local max_dist = math.floor(math.sqrt(src.width ^ 2 + src.height ^ 2) / 2)
    local max = src_center:pointAtAngle(room_angle, max_dist)
    local dist, angle

    while not src:ContainsPoint(max) do
        if max_dist <= 1 then
            print("Room too small to find suitable corridor.")
            return nil
        end

        max_dist = max_dist - 1
        max = src_center:pointAtAngle(room_angle, max_dist)
    end

    angle = src_center:angleTo(max)
    dist = src_center:dist(max)
    dist = dist * get_connection_bias(style.max_offset, style.offset_bias)

    return {src_center:pointAtAngle(angle, dist), dest_center:pointAtAngle(angle, dist)}
end

local function get_axis_overlap(src, dest, axis, width)
    local src_start = src.pos[axis]
    local src_end = src.pos[axis] + (axis == "x" and src.width or src.height)
    local dest_start = dest.pos[axis]
    local dest_end = dest.pos[axis] + (axis == "x" and dest.width or dest.height)
    local min_overlap = math.max(src_start, dest_start)
    local max_overlap = math.min(src_end, dest_end)

    if min_overlap + math.ceil(width / 2) > max_overlap then
        return nil, nil
    end

    return min_overlap, max_overlap
end

local function get_connection_points_monoaxial(src, dest, style, width)
    local axis = "x"
    local overlap_min, overlap_max = get_axis_overlap(src, dest, axis, width)
    local room_angle = src.pos[axis] > dest.pos[axis] and 0 or math.pi
    local dir = math.random() < 0.5 and math.pi / 2 or -math.pi / 2
    local dist
    local overlap_center
    local conn_pts = {}

    if not overlap_min then
        axis = "y"
        overlap_min, overlap_max = get_axis_overlap(src, dest, axis, width)
        room_angle = src.pos[axis] > dest.pos[axis] and 0 or math.pi
    end

    -- Insufficient overlap on both axes to connect rooms
    if not overlap_min then
        return nil
    end

    dist = (overlap_max - overlap_min) / 2
    overlap_center = overlap_min + dist

    if axis == "x" then
        room_angle = room_angle + math.pi / 2
        overlap_center = delaunay.Point(overlap_min + dist, src:GetCenter().y)
    else
        overlap_center = delaunay.Point(src:GetCenter().x, overlap_min + dist)
    end

    dist = dist * get_connection_bias(style.max_offset, style.offset_bias)
    table.insert(conn_pts, overlap_center:pointAtAngle(room_angle + dir, dist):round())

    if axis == "x" then
        table.insert(conn_pts, delaunay.Point(conn_pts[1].x, dest:GetCenter().y))
    else
        table.insert(conn_pts, delaunay.Point(dest:GetCenter().x, conn_pts[1].y))
    end

    return conn_pts
end

local function get_region(room1, room2, f1, f2, buffer)
    local ret = {}
    local fx = math.max
    local fy = math.min
    local angle = room1:GetCenter():angleTo(room2:GetCenter())

    if angle >= math.pi / 2 and angle < 3 * math.pi / 2 then
        fx = math.min
    end

    if angle >= math.pi then
        fy = math.max
    end

    ret.top = fy(room1.pos.y + buffer, room2.pos.y + buffer)
    ret.bottom = fy(room1.pos.y + buffer + room1.height, room2.pos.y + room2.height - buffer)
    ret.height = ret.bottom - ret.top
    ret.left = fx(room1.pos.x + buffer, room2.pos.x + buffer)
    ret.right = fx(room1.pos.x + buffer + room1.width, room2.pos.x + room2.width - buffer)
    ret.width = ret.right - ret.left

    return ret
end

local function get_connection_points_monoaxial_angled(src, dest, style, width)
    local buffer = math.ceil(width / 2)
    local regions = {get_region(src, dest, math.max, math.min, buffer), get_region(src, dest, math.min, math.max, buffer)}
    local region = regions[math.random(1, 2)]
    local conn = {x = region.left + region.width / 2, y = region.top + region.height / 2}
    local v_bias = get_connection_bias(style.max_offset, style.offset_bias)
    local h_bias = get_connection_bias(style.max_offset, style.offset_bias)
    local dir = math.random() < 0.5 and 1 or -1
    local pt = delaunay.Point(conn.x + h_bias * dir * region.height / 2, conn.y + v_bias * dir * region.width / 2):round()
    local conn_pts = {}

    table.insert(conn_pts, delaunay.Point(pt.x, src:GetCenter().y))
    table.insert(conn_pts, pt)
    table.insert(conn_pts, delaunay.Point(dest:GetCenter().x, pt.y))

    return conn_pts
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
    room.file = filename
    room.prefab = true
    room.grid, room.boundaries = Room.LoadRoomData(filename)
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

        if not tile.prefab then
            tile.wall = true
        end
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

    local sum = {x = axis_sum(walls_removed, "x"), y = axis_sum(walls_removed, "y")}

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
    local fail = false
    local conn_pts = nil
    local walls_removed = {self = {}, other = {}}

    if self.biome.corridor_style.corridor_style == "monoaxial" then
        conn_pts = get_connection_points_monoaxial(self, other, self.biome.corridor_style, width)

        if not conn_pts then
            conn_pts = get_connection_points_monoaxial_angled(self, other, self.biome.corridor_style, width)
        end
    else
        conn_pts = get_connection_points(self, other, self.biome.corridor_style)
    end

    if not conn_pts or #conn_pts < 2 then
        return 0
    end

    local function fill_tile(src, dest, x, y, clear_wall)
        if x < 1 or y < 1 or x >= self.grid.width or y >= self.grid.height then
            fail = true
            return 0
        end

        if fail then
            return 0
        end

        local tile = self.grid:GetTile(x, y)

        if tile.prefab then
            if tile.connector == "noconnect" then
                print("Attempted to connect to prefab room at incompatible location.")
                fail = true
                return 0
            else
                if tiles[x] == nil then
                    tiles[x] = {}
                    tiles[x][y] = true
                else
                    tiles[x][y] = true
                end

                if tile.connector == "connectable_wall" then
                    tile.prefab = nil
                end

                if other:ContainsPoint(tile) then
                    return 1
                end
            end
        end

        if tile.floor then
            if tile.corridor then
                if not tile.corridor[self.roomid] and not self.biome.allow_corridor_intersection then
                    print("Attempted to generate corridor which intersected another corridor, which isn't allowed in this biome.")
                    fail = true
                    return 0
                end
            elseif not self:ContainsPoint(tile) and not other:ContainsPoint(tile) then
                print("Attempted to generate corridor which intersected a room.")
                fail = true
                return 0
            end
        end

        tile.floor = true
        tile.corridor = {[self.roomid] = true, [other.roomid] = true}

        if clear_wall and tile.wall then
            tile.wall = false

            if self:ContainsPoint(tile) then
                table.insert(walls_removed.self, tile)
            elseif other:ContainsPoint(tile) then
                table.insert(walls_removed.other, tile)
            end
        end

        -- TODO: Come up with a better way of transitioning biomes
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

        return 0
    end

    local function fill_corridor(x, y, _, src, dest, dir)
        local radius = math.floor((width - 0.5) / 2)
        local clear_wall = true
        local prefab_hits = 0
        local x2, y2
        local double = false

        if even then
            if math.abs(src.x - dest.x) > math.abs(src.y - dest.y) then
                x2 = x
                y2 = y + dir
                double = true
            elseif math.abs(src.x - dest.x) < math.abs(src.y - dest.y) then
                x2 = x + dir
                y2 = y
                double = true
            end
        end

        prefab_hits = prefab_hits + fill_tile(src, dest, x, y, clear_wall)

        if double then
            prefab_hits = prefab_hits + fill_tile(src, dest, x2, y2, clear_wall)
        end

        for i = 1, radius do
            if i == radius then
                clear_wall = false
            end

            prefab_hits = prefab_hits + fill_tile(src, dest, x + i, y, clear_wall)
            prefab_hits = prefab_hits + fill_tile(src, dest, x, y + i, clear_wall)
            prefab_hits = prefab_hits + fill_tile(src, dest, x - i, y, clear_wall)
            prefab_hits = prefab_hits + fill_tile(src, dest, x, y - i, clear_wall)
            prefab_hits = prefab_hits + fill_tile(src, dest, x + i, y - i, clear_wall)
            prefab_hits = prefab_hits + fill_tile(src, dest, x - i, y + i, clear_wall)
            prefab_hits = prefab_hits + fill_tile(src, dest, x - i, y - i, clear_wall)
            prefab_hits = prefab_hits + fill_tile(src, dest, x + i, y + i, clear_wall)

            if double then
                prefab_hits = prefab_hits + fill_tile(src, dest, x2 + i, y2, clear_wall)
                prefab_hits = prefab_hits + fill_tile(src, dest, x2, y2 + i, clear_wall)
                prefab_hits = prefab_hits + fill_tile(src, dest, x2 - i, y2, clear_wall)
                prefab_hits = prefab_hits + fill_tile(src, dest, x2, y2 - i, clear_wall)
                prefab_hits = prefab_hits + fill_tile(src, dest, x2 + i, y2 - i, clear_wall)
                prefab_hits = prefab_hits + fill_tile(src, dest, x2 - i, y2 + i, clear_wall)
                prefab_hits = prefab_hits + fill_tile(src, dest, x2 - i, y2 - i, clear_wall)
                prefab_hits = prefab_hits + fill_tile(src, dest, x2 + i, y2 + i, clear_wall)
            end
        end

        -- EVERY tile we've tried placing has been on top of a prefab tile. At this point we can be
        -- confident that the corridor is fully connected to the prefab room.
        -- This might give issues when connecting really wide corridors if the edge of the circle
        -- extends so far into the prefab room that it passes the filled-in area of the prefab.
        if double then
            if prefab_hits == 2 + 16 * radius then
                return false
            end
        else
            if prefab_hits == 1 + 8 * radius then
                return false
            end
        end

        return true
    end

    for i = 1, #conn_pts - 1 do
        local src = conn_pts[i]
        local dest = conn_pts[i + 1]
        local dir = (math.random() < 0.5) and -1 or 1

        table.insert(self.corridors, delaunay.Edge(src, dest))
        bresenham.line(src.x, src.y, dest.x, dest.y, fill_corridor, src, dest, dir)

        -- if even then
            

        --     if math.abs(src.x - dest.x) > math.abs(src.y - dest.y) then
        --         bresenham.line(src.x, src.y + dir, dest.x, dest.y + dir, fill_corridor, src, dest, dir)
        --     elseif math.abs(src.x - dest.x) < math.abs(src.y - dest.y) then
        --         bresenham.line(src.x + dir, src.y, dest.x + dir, dest.y, fill_corridor, src, dest, )
        --     end
        -- end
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
        print(self.width, other.width, self.height, other.height)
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
            self.grid:GetTile(x + self.pos.x, y + self.pos.y):SetBiome(self.biome)
        end
    end
end

function Room:GetCenter()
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