require("tile")
require("grid")
require("tools.delaunay")
local bresenham = require("tools.bresenham")
require("tools.table_ext")
local ffi = require("ffi")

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

local function get_connection_length(path)
    local length = 0

    for i = 1, #path - 1 do
        length = length + math.abs(path[i + 1].x - path[i].x) +
            math.abs(path[i + 1].y - path[i].y)
    end

    return length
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

    local style = self.biome.corridor_style.corridor_style
    if type(style) == "cdata" then
        style = ffi.string(style)
    end

    local connection_type = require("connections." .. style)
    conn_pts = connection_type:GetConnectionPoints(self, other, self.biome.corridor_style, width)

    if not conn_pts or #conn_pts < 1 then
        print("Insufficient connection points between rooms:", self.roomid, other.roomid)
        return nil
    end

    local function fill_tile(src, dest, x, y, clear_wall)
        if x < 1 or y < 1 or x >= self.grid.width or y >= self.grid.height then
            fail = true
            return 0
        end

        local tile = self.grid:GetTile(x, y)

        if tiles[x] == nil then
            tiles[x] = {}
        end

        if tiles[x][y] == nil then
            tiles[x][y] = {wall = tile.wall, floor = tile.floor, corridor = tile.corridor, prefab = tile.prefab}
        end

        if tile.prefab then
            -- TODO: Currently noconnect tiles cannot fill the role of wall tiles, so a room
            -- with a blocked wall cannot have a corridor running against that wall
            if tile.connector == "noconnect" then
                print("Attempted to connect to prefab room at incompatible location.")
                fail = true
                return 0
            else
                -- this wall will be re-added if necessary
                if clear_wall and tile.connector == "connectable_wall" then
                    tile.prefab = nil
                end

                -- if other:ContainsPoint(tile) then
                --     return 1
                -- end
            end
        end

        if tile.floor then
            if tile.corridor then
                if not tile.corridor[self.roomid] and not self.biome.allow_corridor_intersection then
                    print("Attempted to generate corridor between rooms " .. tostring(self.roomid) .. " and " ..
                            tostring(other.roomid) .. " which intersected another corridor, which isn't allowed in this biome.")
                    fail = true
                    return 0
                end
            elseif not (tile.wall and not clear_wall and tiles[tile.x][tile.y].wall) then
                local collisions = tile:CheckRooms({self.roomid, other.roomid})

                if #collisions > 0 then
                    print("Attempted to generate corridor between rooms " .. tostring(self.roomid) .. " and " ..
                        tostring(other.roomid) .. " which intersected another room: " .. table.unpack(collisions))

                    fail = true
                    return 0
                end
            end
        end

        tile.floor = true
        tile.corridor = {[self.roomid] = true, [other.roomid] = true}

        if tile.wall and clear_wall then
            tile.wall = false

            if self:ContainsPoint(tile) then
                table.insert(walls_removed.self, tile)
            elseif other:ContainsPoint(tile) then
                table.insert(walls_removed.other, tile)
            end
        end

        -- TODO: Come up with a better way of transitioning biomes
        if not tile.biome then
            if tile:dist2(src) < tile:dist2(dest) then
                tile.biome = self.biome
            else
                tile.biome = other.biome
            end
        end

        return 0
    end

    local function undo_changes()
        for x, tx in pairs(tiles) do
            for y, o_tile in pairs(tx) do
                local tile = self.grid:GetTile(x, y)

                tile.wall = o_tile.wall
                tile.floor = o_tile.floor
                tile.corridor = o_tile.corridor
                tile.prefab = o_tile.prefab
            end
        end

        walls_removed = {self = {}, other = {}}
        tiles = {}
        fail = false
    end

    local function fill_corridor(x, y, _, src, dest, double_dir)
        local radius = math.floor((width - 0.5) / 2)
        local clear_wall = true
        local prefab_hits = 0
        local x2, y2
        local double = false

        if even then
            if math.abs(src.x - dest.x) > math.abs(src.y - dest.y) then
                y2 = y + double_dir
                x2 = x

                double = true
            elseif math.abs(src.x - dest.x) < math.abs(src.y - dest.y) then
                x2 = x + double_dir
                y2 = y

                double = true
            end
        end

        prefab_hits = prefab_hits + fill_tile(src, dest, x, y, clear_wall)

        if fail then
            return false
        end

        if double then
            prefab_hits = prefab_hits + fill_tile(src, dest, x2, y2, clear_wall)

            if fail then
                return false
            end
        end

        for i = 1, radius do
            if i == radius then
                clear_wall = false
            end

            for ix = -1, 1 do
                for iy = -1, 1 do
                    if ix ~= 0 or iy ~= 0 then
                        prefab_hits = prefab_hits + fill_tile(src, dest, x + i * ix, y + i * iy, clear_wall)

                        if double then
                            prefab_hits = prefab_hits + fill_tile(src, dest, x2 + i * ix, y2 + i * iy, clear_wall)
                        end

                        if fail then
                            return false
                        end
                    end
                end
            end
        end

        return true
    end

    local successes = 0
    local success = false
    local src, dest

    if self.biome.corridor_style.minimize_corridor_length then
        table.sort(conn_pts, function(a, b)
            if #a ~= #b then
                return #a < #b
            end

            return get_connection_length(a) < get_connection_length(b)
        end)
    else
        table.sort(conn_pts, function(a, b) return #a < #b end)
    end

    -- Multiple connection points can come from functions like right-angle corridors or
    -- prefab room variants. Iterate through them all until success
    for i = 1, #conn_pts do
        for j = 1, #conn_pts[i] - 1 do
            local dir = (math.random() < 0.5) and -1 or 1
            src = conn_pts[i][j]
            dest = conn_pts[i][j + 1]

            -- If a doubled corridor is generated at the edge of a room, ensure the double
            -- is generated on the inside edge of the original to ensure it doesn't spill
            -- past the room boundaries
            if j == #conn_pts[i] - 1 then
                dir = -1
            elseif j == 1 then
                dir = 1
                local delta_x = math.abs(src.x - dest.x)
                local delta_y = math.abs(src.y - dest.y)

                if (delta_x > delta_y and dest.x < src.x) or
                    delta_y > delta_x then
                    dir = -1
                end
            end

            -- TODO: Consider only adding this on success
            table.insert(self.corridors, Edge(src, dest))

            if bresenham.line(src.x, src.y, dest.x, dest.y, fill_corridor, src, dest, dir) then
                successes = successes + 1
            end
        end

        if successes == #conn_pts[i] - 1 then
            success = true
            break
        else
            undo_changes()
            successes = 0
        end
    end

    if fail or not success then
        print("Unable to connect rooms " .. self.roomid .. " and " .. other.roomid ..".")
        return nil
    end

    for x, v in pairs(tiles) do
        for y in pairs(v) do
            local neighbors = self.grid:CheckNeighbors(x, y, {"floor", "prefab"})

            -- Note that we use 8 here rather than the 2nd return of CheckNeighbors because
            -- there should always be a wall at the edge of the grid if tiles are present.
            if #neighbors < 8 then
                self.grid:GetTile(x, y).wall = true
            end
        end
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
