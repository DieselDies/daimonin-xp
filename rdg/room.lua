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

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Room:Create(grid, width, height)
    local room = {}
    room.width = width
    room.height = height
    room.grid = grid
    room.border = {}
    room.start_node = false
    room.end_node = false
    room.connector = nil
    room.corridors = {}
    room.connections = {}
    room.biome = nil

    local x = math.floor(grid.width / 2 + math.random(-5, 5))
    local y = math.floor(grid.height / 2 + math.random(-5, 5))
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

function Room:AddCorridor(corr)
    table.insert(self.corridors, corr)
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

function Room:Separate(others, x_magnitude, y_magnitude)
    local count = 0
    local x_force = 0
    local y_force = 0

    for _, room in ipairs(others) do
        if room ~= self then
            local dist = self:GetCenter():dist(room:GetCenter())

            -- concentric rooms will give infinity otherwise
            if dist == 0 then
                dist = 1
            end

            -- TODO: re-add buffer space to room:Intersects to allow greater
            -- flexibility in room placement
            if self ~= room and room:Intersects(self) then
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
        x_force = x_force + self.pos.x + self.width - self.grid.width
        count = count + 1
    end
    if self.pos.y + self.height >= self.grid.height then
        y_force = y_force + self.pos.y + self.height - self.grid.height
        count = count + 1
    end

    if count > 0 and (x_force ~= 0 or y_force ~= 0) then
        x_force = x_force / count
        y_force = y_force / count

        local vector = math.sqrt(x_force ^ 2 + y_force ^ 2)

        x_force = x_force / vector * math.max(x_magnitude, 1)
        y_force = y_force / vector * math.max(y_magnitude, 1)

        self.pos.x = math.floor(self.pos.x - x_force)
        self.pos.y = math.floor(self.pos.y - y_force)
    end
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

-- Find the midpoints between each room edge and draw a thick line
-- between the two, knocking down walls at room edges and adding walls
-- around the thick line.
-- Returns a list of points at which walls were removed to create this
-- connection, or nil if no connection was made.
function Room:ConnectTo(other)
    if self.connections[other.roomid] ~= nil then
        -- already connected, nothing to be done
        return nil
    end

    local traversed = {}
    local walls_removed = {["self"] = {}, ["other"] = {}}
    local conn_pts = self:GetConnectionPoints(other)

    if #conn_pts.self < 3 or #conn_pts.other < 3 then
        print("Unable to get connections between rooms " .. tostring(self.roomid) .. " and " .. tostring(other.roomid))
        return nil
    end

    local e1 = delaunay.Edge(conn_pts.self[1], conn_pts.other[1])
    local e2 = delaunay.Edge(conn_pts.self[#conn_pts.self], conn_pts.other[#conn_pts.other])

    local function traverse_corr(x, y, _, walls)
        local tile = self.grid:GetTile(x, y)

        if not tile.prefab then
            tile.floor = true

            if walls == true then
                tile.wall = true
            end
        end

        table.insert(traversed, delaunay.Point(x, y))
        return true
    end

    -- TODO: Instead of doing more Bresenham lines to generate floors, just floodfill from the intersection
    -- between opposite points in the corridor. Should be faster.
    if e1:intersects(e2) then
        table.reverse(conn_pts.other)
    end

    for i = 1, #conn_pts.self do
        if i > 1 and i < #conn_pts.self then
            self.grid:GetTile(conn_pts.self[i].x, conn_pts.self[i].y).wall = false
            table.insert(walls_removed.self, conn_pts.self[i])
        end

        for j = 1, #conn_pts.other do
            bresenham.line(conn_pts.self[i].x, conn_pts.self[i].y,
                            conn_pts.other[j].x, conn_pts.other[j].y, traverse_corr, false)
        end
    end

    for i = 1, #conn_pts.other do
        if i > 1 and i < #conn_pts.other then
            self.grid:GetTile(conn_pts.other[i].x, conn_pts.other[i].y).wall = false
            table.insert(walls_removed.other, conn_pts.other[i])
        end
    end

    bresenham.line(conn_pts.self[1].x, conn_pts.self[1].y,
                    conn_pts.other[1].x, conn_pts.other[1].y, traverse_corr, true)
    bresenham.line(conn_pts.self[#conn_pts.self].x, conn_pts.self[#conn_pts.self].y,
                    conn_pts.other[#conn_pts.other].x, conn_pts.other[#conn_pts.other].y, traverse_corr, true)

    local biome_transition = nil

    if self.biome ~= other.biome then
        biome_transition = delaunay.Edge(self:GetCenter(), other:GetCenter()):getMidPoint()
    end

    for _, trav in pairs(traversed) do
        if biome_transition then
            if trav:dist(self:GetCenter()) < biome_transition:dist(self:GetCenter()) then
                self.grid:GetTile(trav.x, trav.y).biome = self.biome
            else
                self.grid:GetTile(trav.x, trav.y).biome = other.biome
            end
        else
            self.grid:GetTile(trav.x, trav.y).biome = self.biome
        end
    end

    self.connections[other.roomid] = delaunay.Edge(e1.p1, e2.p1)
    other.connections[self.roomid] = delaunay.Edge(e1.p2, e2.p2)

    return walls_removed
end

-- Finds the room this connector is meant to be connected to, and checks that
-- there's a valid angle for that room to be connected at. If so, returns
-- a table of tiles in a bresenham line between the 2 nodes in this connector.
-- Returns an empty table if the line could not be formed.
function Room:GetPrefabConnectionPoints(other)
    local conn_pts = {}

    if not self.connector then
        print("Attempted to connect prefab room without connector.")
        return conn_pts
    end

    for nid in pairs(self.connector.nodes) do
        local midpoint = delaunay.Edge(self.connector.walls[nid][1], self.connector.walls[nid][2]):
                            getMidPoint():round()
        local o_midpoint = other:GetCenter()

        if other.prefab then
            o_midpoint = delaunay.Edge(other.connector.walls[nid][1], other.connector.walls[nid][2]):
                            getMidPoint():round()
        end

        if not raycast.getStatusBetweenPoints(midpoint, o_midpoint, self.grid, "prefab", true) then
            conn_pts = raycast.getPointsBetweenPoints(self.connector.walls[nid][1], self.connector.walls[nid][2])
            break
        end
    end

    return conn_pts
end

function Room:GetConnectionPoints(other, dbg)
    local conn_pts = {["self"] = {}, ["other"] = {}}

    if self.prefab then
        conn_pts.self = self:GetPrefabConnectionPoints(other)
    end

    local width = math.floor(math.random(self.biome.corridor_size[1], self.biome.corridor_size[2]))

    return require("connections." .. self.biome.corridor_style.corridor_style)(self, other,
        width, conn_pts, self.biome.corridor_style, dbg)
end

function Room:CheckCompatibleNeighbors(roomid, adj_list, offset, roomlist)
    if not self.prefab then
        print("CheckCompatibleNeighbors should not be called on non-prefab rooms.")
        return true
    elseif not self.connector then
        print("Prefab room without connector. Refusing insertion.")
        return false
    end

    local matches = 0

    for _, node in pairs(self.connector.nodes) do
        for _, adj in pairs(adj_list:enumerate()) do
            local other

            if adj:from() == roomid then
                other = adj:to()
            else
                other = adj:from()
            end

            local angle = node:offset(offset.x, offset.y):
                angleTo(roomlist[other]:GetCenter())

            -- TODO: It seems low angles in prefab definitions(<45 deg ish) are
            -- less likely to pass this check. I suspect the issue is possibly in
            -- how Point:angleTo() works.
            if angle > node.angle - 0.2 * math.pi and angle < node.angle + 0.2 * math.pi then
                matches = matches + 1
                break
            end
        end
    end

    if matches == adj_list:size() and matches == self.connector.num_connections then
        print("Succesfully added room with " .. adj_list:size() .. " connections")
        return true
    end

    return false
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

function Room:SetBiome(biome)
    self.biome = biome

    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x + self.pos.x, y + self.pos.y):SetBiome(biome)
        end
    end
end

function Room:GetCenter()
    return delaunay.Point(self.pos.x + self.width / 2, self.pos.y + self.height / 2):round()
end
