require("tile")
require("grid")
local delaunay = require("tools.delaunay")
local bresenham = require("tools.bresenham")
local deepcopy = require("tools.deepcopy")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Room = {}
Room.__index = Room

--------------------------------------------------
-- Internal functions
--------------------------------------------------

local function get_prefab_connection_points(prefab, connector)
    if not connector then
        print("Prefab room without connector.")
        return nil
    end

    -- check each possible connection point, and return one if its angle is close
    -- enough to the required angle
    for cid, node in pairs(connector.nodes) do
        local angle = node:angleTo(prefab:GetCenter())

        -- TODO: It seems low angles in prefab definitions(<45 deg ish) are
        -- less likely to pass this check. I suspect the issue is possibly in
        -- how Point:angleTo() works.
        if angle > node.angle - 0.2 * math.pi and angle < node.angle + 0.2 * math.pi then
            return connector.walls[cid][1],
                connector.walls[cid][2]
        end
    end

    print("Prefab room connection without suitable angle to neighbor.")
    return nil
end

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Room:Create(grid, width, height)
    local room = {}
    room.width = width
    room.height = height
    room.grid = grid
    room.edge = {}
    room.start_node = false
    room.end_node = false
    room.connector = nil
    room.corridors = {}
    room.connections = {}
    room.biome = 1

    local x = math.floor(grid.width / 2 + math.random(-5, 5))
    local y = math.floor(grid.height / 2 + math.random(-5, 5))
    room.pos = delaunay.Point(x, y)

    setmetatable(room, self)
    return room
end

function Room:CreatePrefab(filename)
    local room = {}
    room.pos = delaunay.Point(x, y)
    room.edge = {}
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

function Room:Generate(template)
    if self.prefab then
        return
    end

    for k, v in pairs(template) do
        self[k] = v
    end

    local tmp_template = deepcopy(template)
    tmp_template.width = self.width
    tmp_template.height = self.height

    require("roomshapes." .. template.shape)(self.edge, tmp_template)

    local edge_end = self.edge[#self.edge]
    local edge_xoff = edge_end.x - self.edge[1].x
    local edge_yoff = edge_end.y - self.edge[1].y

    if edge_xoff ~= 0 and edge_yoff ~= 0 then
        table.insert(self.edge, delaunay.Point(edge_end.x - edge_xoff, edge_end.y))
        table.insert(self.edge, delaunay.Point(edge_end.x, edge_end.y - edge_yoff))
    end

    for _, point in ipairs(self.edge) do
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

-- Find the midpoints between each room edge and draw a thick line
-- between the two, knocking down walls at room edges and adding walls
-- around the thick line.
function Room:ConnectTo(other, width, monoaxial)
    if self.connections[other.roomid] ~= nil then
        return
    end

    local p1, p2, p3, p4
    local e1, e2

    if monoaxial then
        p1, p2, p3, p4 = self:GetConnectionPointsSingleAxis(other, width)
    else
        p1, p2 = self:GetConnectionPoints(other, width)
        p3, p4 = other:GetConnectionPoints(self, width)
    end

    if not p1 or not p2 or not p3 or not p4 then
        print("Failed to find connection points.")
        return false
    end

    e1 = delaunay.Edge(p1, p3)
    e2 = delaunay.Edge(p2, p4)

    if e1:intersects(e2) then
        e1 = delaunay.Edge(p1, p4)
        e2 = delaunay.Edge(p2, p3)
    end

    local e3 = delaunay.Edge(p1, p2)
    local e4 = delaunay.Edge(p3, p4)
    local radius = math.ceil(e3:length() / 2)
    local mid1 = e3:getMidPoint():round()
    local mid2 = e4:getMidPoint():round()
    local traversed = {}

    local function traverse_connection(x, y)
        for x1 = x - radius, x + radius do
            for y1 = y - radius, y + radius do
                local pt = delaunay.Point(x1, y1)
                if pt:dist(delaunay.Point(x, y)) <= radius then
                    traversed[pt.x] = traversed[pt.x] or {}
                    traversed[pt.x][pt.y] = true
                    self.grid:GetTile(x1, y1).wall = false
                end
            end
        end

        return true
    end

    bresenham.line(mid1.x, mid1.y, mid2.x, mid2.y, traverse_connection)

    local biome_transition = nil

    if self.biome ~= other.biome then
        biome_transition = delaunay.Edge(self:GetCenter(), other:GetCenter()):getMidPoint()
    end

    for trav_x, trav in pairs(traversed) do
        for trav_y in pairs(trav) do
            local pt = delaunay.Point(trav_x, trav_y)
            local wall = false

            if biome_transition then
                if pt:dist(self:GetCenter()) < biome_transition:dist(self:GetCenter()) then
                    self.grid:GetTile(pt.x, pt.y).biome = self.biome
                else
                    self.grid:GetTile(pt.x, pt.y).biome = other.biome
                end
            else
                self.grid:GetTile(pt.x, pt.y).biome = self.biome
            end

            for x1 = pt.x - 1, pt.x + 1 do
                for y1 = pt.y - 1, pt.y + 1 do
                    local tile = self.grid:GetTile(x1, y1)

                    if not tile.wall and not tile.floor and not tile.prefab
                        and not (traversed[x1] and traversed[x1][y1]) then

                        wall = true
                    end
                end
            end

            self.grid:GetTile(pt.x, pt.y).floor = true

            if wall then
                self.grid:GetTile(pt.x, pt.y).wall = true
            end
        end
    end

    -- TODO: Consider removing these, and reworking GetConnectionPoints
    -- to only return the centerlines of each connection.
    self.connections[other.roomid] = {e1.p1, e2.p1}
    other.connections[self.roomid] = {e1.p2, e2.p2}

    return true
end

function Room:GetConnectionPointsSingleAxis(other, width)
    local accessible = {}
    local start_pt = nil
    local source = self
    local dest = other

    local function check_tile(x, y)
        if source.grid:GetTile(x, y).floor then
            if not dest:ContainsPoint(x, y) then
                return false
            end
        end

        if source.grid:GetTile(x, y).wall then
            if dest:ContainsPoint(x, y) then
                if dest.prefab then
                    local conn1, conn2 = dest:GetConnectionPoints(self, width)

                    if conn1 == nil or conn2 == nil then
                        return false
                    end

                    if conn1.x == x and conn1.y == y then
                        table.insert(accessible, {start_pt, delaunay.Point(x, y)})
                    end

                    return false
                end

                table.insert(accessible, {start_pt, delaunay.Point(x, y)})
                return false
            end
        end

        return true
    end

    if self.prefab then
        if other.prefab then
            return self:GetConnectionPoints(other, width), other:GetConnectionPoints(self, width)
        end

        local conn1, conn2 = self:GetConnectionPoints(other, width)

        if not conn1 or not conn2 then
            return nil
        end

        local tile = self.grid:GetTile(conn1.x, conn1.y)

        start_pt = delaunay.Point(tile.x, tile.y)
        bresenham.line(tile.x - 1, tile.y, 1, tile.y, check_tile)
        bresenham.line(tile.x, tile.y - 1, tile.x, 1, check_tile)
        bresenham.line(tile.x, tile.y + 1, tile.x, self.grid.height, check_tile)
        bresenham.line(tile.x + 1, tile.y, self.grid.width, tile.y, check_tile)

        tile = self.grid:GetTile(conn2.x, conn2.y)

        start_pt = delaunay.Point(tile.x, tile.y)
        bresenham.line(tile.x - 1, tile.y, 1, tile.y, check_tile)
        bresenham.line(tile.x, tile.y - 1, tile.x, 1, check_tile)
        bresenham.line(tile.x, tile.y + 1, tile.x, self.grid.height, check_tile)
        bresenham.line(tile.x + 1, tile.y, self.grid.width, tile.y, check_tile)
    elseif other.prefab then
        local conn1, conn2 = other:GetConnectionPoints(self, width)
        -- flip the direction of raycast since prefab connections have priority
        source = other
        dest = self

        if not conn1 or not conn2 then
            print("Prefab room without valid connection points.")
            return nil
        end

        local tile = self.grid:GetTile(conn1.x, conn1.y)

        start_pt = delaunay.Point(tile.x, tile.y)
        bresenham.line(tile.x - 1, tile.y, 1, tile.y, check_tile)
        bresenham.line(tile.x, tile.y - 1, tile.x, 1, check_tile)
        bresenham.line(tile.x, tile.y + 1, tile.x, self.grid.height, check_tile)
        bresenham.line(tile.x + 1, tile.y, self.grid.width, tile.y, check_tile)

        tile = self.grid:GetTile(conn2.x, conn2.y)

        start_pt = delaunay.Point(tile.x, tile.y)
        bresenham.line(tile.x - 1, tile.y, 1, tile.y, check_tile)
        bresenham.line(tile.x, tile.y - 1, tile.x, 1, check_tile)
        bresenham.line(tile.x, tile.y + 1, tile.x, self.grid.height, check_tile)
        bresenham.line(tile.x + 1, tile.y, self.grid.width, tile.y, check_tile)
    else
        for _, pt in pairs(self.edge) do
            local tile = self.grid:GetTile(pt.x + self.pos.x, pt.y + self.pos.y)

            start_pt = delaunay.Point(tile.x, tile.y)
            bresenham.line(tile.x - 1, tile.y, 1, tile.y, check_tile)
            bresenham.line(tile.x, tile.y - 1, tile.x, 1, check_tile)
            bresenham.line(tile.x, tile.y + 1, tile.x, self.grid.height, check_tile)
            bresenham.line(tile.x + 1, tile.y, self.grid.width, tile.y, check_tile)
        end
    end

    if self.prefab or other.prefab then
        if #accessible ~= 2 then
            print("Insufficient prefab connection points found.")
            return nil
        end

        return accessible[1][1], accessible[2][1], accessible[1][2], accessible[2][2]
    end

    local prev_pair = nil
    local adjacencies = {}

    for _, coord_pair in ipairs(accessible) do
        if prev_pair then
            -- check for non-contiguous entries
            if (math.abs(coord_pair[1].x - prev_pair[1].x) > 1 or
                math.abs(coord_pair[1].y - prev_pair[1].y) > 1) and
                (math.abs(coord_pair[2].x - prev_pair[2].x) > 1 or
                 math.abs(coord_pair[2].y - prev_pair[2].y)) then

                prev_pair = nil
                table.insert(adjacencies, {coord_pair})
            else
                table.insert(adjacencies[#adjacencies], coord_pair)
                prev_pair = coord_pair
            end
        else
            table.insert(adjacencies, {coord_pair})
            prev_pair = coord_pair
        end
    end

    if not adjacencies[1] then
        print("No single-axis connection points found.")
        return nil
    end

    -- TODO: Test that this sorts the correct direction when rooms with
    -- multiple potential adjacencies are implemented.
    table.sort(adjacencies, function(a, b)
        return #a > #b
    end)

    if #adjacencies[1] < width then
        print(#adjacencies[1], width)
        print("Insufficient contiguous single-axis connection points.")
        return nil
    end

    if other.prefab then
        return adjacencies[1][1][1], adjacencies[1][#adjacencies[1]][1], other:GetConnectionPoints(self, width)
    else
        return adjacencies[1][1][1], adjacencies[1][width][1], adjacencies[1][1][2], adjacencies[1][width][2]
    end
end

function Room:GetConnectionPoints(other, width)
    if self.prefab then
        return get_prefab_connection_points(other, self.connector)
    end

    local e1, e2, e3

    if other.prefab then
        local conn1, conn2 = other:GetConnectionPoints(self, width)

        if conn1 == nil or conn2 == nil then
            return nil
        end

        e1 = delaunay.Edge(conn1, conn2)

        local centerline = delaunay.Edge(
            self:GetCenter(), e1:getMidPoint())

        e2 = e1:translate(self:GetCenter().x - centerline.p2.x,
            self:GetCenter().y - centerline.p2.y):round()

        return e2.p1, e2.p2
    end

    e1 = delaunay.Edge(self:GetCenter(), other:GetCenter())
    e2 = e1:parallelTranslate(width / 2):round()
    e3 = e1:parallelTranslate(-width / 2):round()

    local results = {}

    if self:ContainsPoint(e2.p1) then
        table.insert(results, e2.p1)
    end

    if self:ContainsPoint(e2.p2) then
        table.insert(results, e2.p2)
    end

    if self:ContainsPoint(e3.p1) then
        table.insert(results, e3.p1)
    end

    if self:ContainsPoint(e3.p2) then
        table.insert(results, e3.p2)
    end

    return table.unpack(results)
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
