require("tile")
require("grid")
local delaunay = require("tools.delaunay")
local deepcopy = require("tools.deepcopy")
local bresenham = require("tools.bresenham")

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
    room.connector = nil
    room.corridors = {}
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
    room.file = filename
    room.prefab = true

    room.grid, room.connector, room.width, room.height =
        Room.LoadRoomData(filename)

    setmetatable(room, self)
    return room
end

function Room:AddCorridor(corr)
    table.insert(self.corridors, corr)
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
    
    for _, point in ipairs(self.edge) do
        tile = self.grid:GetTile(point.x + self.pos.x, point.y + self.pos.y)
        tile.wall = true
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
            local dist = self:GetCenter():dist(room:GetCenter())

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

function Room:OpenCorridors()
    if self.prefab then
        return
    end

    for _, corr in pairs(self.corridors) do
        local conn1 = nil
        local conn2 = nil

        if self:ContainsPoint(corr.connections[1].p1) then
            conn1 = corr.connections[1].p1
        else
            conn1 = corr.connections[1].p2
        end

        if self:ContainsPoint(corr.connections[2].p1) then
            conn2 = corr.connections[2].p1
        else
            conn2 = corr.connections[2].p2
        end

        local index1 = nil
        local index2 = nil

        for index, pt in pairs(self.edge) do
            local pt_tmp = delaunay.Point(pt.x + self.pos.x, pt.y + self.pos.y)

            if conn1 == delaunay.Point(pt.x + self.pos.x, pt.y + self.pos.y) then
                index1 = index
            end

            if conn2 == delaunay.Point(pt.x + self.pos.x, pt.y + self.pos.y) then
                index2 = index
            end

            -- break early from this long loop
            if index1 ~= nil and index2 ~= nil then
                break
            end
        end

        local i = index1
        local incr = 1
        local dist = 0
        local start_clearing = false
        while true do
            i = i + incr
            dist = dist + 1

            if start_clearing then
                if i == index1 then
                    break
                end
                self.grid:GetTile(self.edge[i].x + self.pos.x, self.edge[i].y + self.pos.y).wall = false
            end

            if i == index2 then
                start_clearing = true
                if dist < 0.5 * #self.edge then
                    incr = -1
                end
            end

            if i + incr > #self.edge then
                i = 0
            end

            if i + incr < 1 then
                i = #self.edge + 1
            end
        end
    end
end

function Room:GetConnectionPoints(other, width)
    local other_pt = {}

    if self.prefab then
        if not self.connector then
            print("Prefab room without connector.")
            return nil
        end

        -- check each possible connection point, and return one if its angle is close
        -- enough to the required angle
        for cid, node in pairs(self.connector.nodes) do
            local angle = node:angleTo(other:GetCenter())

            -- TODO: It seems low angles in prefab definitions(<45 deg ish) are
            -- less likely to pass this check. I suspect the issue is possibly in
            -- how Point:angleTo() works.
            if angle > node.angle - 0.2 * math.pi and angle < node.angle + 0.2 * math.pi then
                return self.connector.walls[cid], node
            end
        end

        print("Prefab room connection without suitable angle to neighbor.")
        return nil
    end

    local node
    local final_width = width
    if other.prefab then
        _, node = other:GetConnectionPoints(self)

        if node == nil then
            print("Prefab room connection without suitable angle to neighbor.")
            return nil
        end

        final_width = node.width
    else
        node = other:GetCenter()
    end

    local edge = delaunay.Edge(self:GetCenter(), node)
    local trans1 = edge:parallelTranslate(final_width / 2):round()
    local trans2 = edge:parallelTranslate(-final_width / 2):round()

    local collision = nil
    local points = {}
    local function check_wall(x, y)
        if self.grid:GetTile(x, y).wall then
            collision = delaunay.Point(x, y)
            return false
        end

        return true
    end

    bresenham.line(trans1.p1.x, trans1.p1.y, trans1.p2.x, trans1.p2.y, check_wall)

    -- There must be a collision on each line, otherwise we're missing walls
    if not collision then
        print("No wall collision found while creating corridor.")
        return nil
    end

    table.insert(points, collision)
    collision = nil
    bresenham.line(trans2.p1.x, trans2.p1.y, trans2.p2.x, trans2.p2.y, check_wall)

    if not collision then
        print("No wall collision found while creating corridor.")
        return nil
    end

    table.insert(points, collision)
    
    return points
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

    for cid, node in pairs(self.connector.nodes) do
        for adj_id, adj in pairs(adj_list:enumerate()) do
            local other = nil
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
    for x = 0, self.width do
        for y = 0, self.height do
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
