require("tile")
require("grid")
require("tools.delaunay")
local bresenham = require("tools.bresenham")
require("tools.normal")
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

-- Calculates a line segment starting at the center of the source room and running at a 90° angle to the line
-- segment between the source room's center and the destination room's center. Then use the biasing function
-- to pick a point on that line, and calculate the corresponding point for the other room.
-- TODO: This does not support connections which cross over the centerline of the two rooms. That should
-- be simple enough to implement - just repeat the src calcs on the dest room rather than reusing the results
-- of the src calcs. But that should be configurable with generation parameters.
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
    dist = dist * Normal(style.placement_offset)

    return {{src_center:pointAtAngle(angle, dist), dest_center:pointAtAngle(angle, dist)}}
end

-- Create 9 rectangles which could contain a valid connection point based on the boundaries of two rooms
local function get_boundary_intersections(room1, room2, buffer)

    local function get_axis_ranges(start1, end1, start2, end2)
        local inside1 = {start1 + buffer, end1 - buffer}
        local inside2 = {start2 + buffer, end2 - buffer}

        if end1 <= start2 then
            return {
                inside1,
                {math.min(end1 + buffer, start2 - buffer), math.max(end1 + buffer, start2 - buffer)},
                inside2,
            }
        elseif end2 <= start1 then
            return {
                inside2,
                {math.min(end2 + buffer, start1 - buffer), math.max(end2 + buffer, start1 - buffer)},
                inside1,
            }
        end

        local early_start, early_end, late_start, late_end
        local early_inside

        if start1 <= start2 then
            early_start, early_end = start1, end1
            late_start, late_end = start2, end2
            early_inside = inside1
        else
            early_start, early_end = start2, end2
            late_start, late_end = start1, end1
            early_inside = inside2
        end

        local function make_range(first, last)
            if first > last then
                return {last, last}
            end

            return {first, last}
        end

        local shared = make_range(
            math.max(inside1[1], inside2[1]),
            math.min(inside1[2], inside2[2]))
        local trailing_start, trailing_end, leading_end

        if early_end > late_end then
            trailing_start, trailing_end = early_start, early_end
            leading_end = late_end
        else
            trailing_start, trailing_end = late_start, late_end
            leading_end = early_end
        end

        return {
            make_range(early_inside[1],
                math.min(early_inside[2], late_start - buffer)),
            shared,
            make_range(
                math.max(trailing_start + buffer, leading_end),
                trailing_end - buffer),
        }
    end

    local x_ranges = get_axis_ranges(
        room1.pos.x, room1.pos.x + room1.width,
        room2.pos.x, room2.pos.x + room2.width)
    local y_ranges = get_axis_ranges(
        room1.pos.y, room1.pos.y + room1.height,
        room2.pos.y, room2.pos.y + room2.height)

    local rects = {}

    for x = 1, #x_ranges do
        for y = 1, #y_ranges do
            local x1, x2 = x_ranges[x][1], x_ranges[x][2]
            local y1, y2 = y_ranges[y][1], y_ranges[y][2]

            table.insert(rects,
            {
                Point(x1, y1),
                Point(x2, y1),
                Point(x2, y2),
                Point(x1, y2),
            })
        end
    end

    return rects
end

-- Remove regions which do not have axis overlap with both rooms
local function filter_valid_regions(regions, room1, room2)
    local valid_regions = {}

    for _, reg in ipairs(regions) do
        local valid_pts = 0

        for _, pt in ipairs(reg) do
            if ((pt.x >= room1.pos.x and pt.x <= room1.pos.x + room1.width) or
                (pt.y >= room1.pos.y and pt.y <= room1.pos.y + room1.height)) and
                ((pt.x >= room2.pos.x and pt.x <= room2.pos.x + room2.width) or
                (pt.y >= room2.pos.y and pt.y <= room2.pos.y + room2.height)) then

                    valid_pts = valid_pts + 1
            end
        end

        if valid_pts == 4 then
            table.insert(valid_regions, reg)
        end
    end

    return valid_regions
end

-- Remove room overlaps except for the cardinal region connecting both rooms.
local function filter_room_collisions(regions, room1, room2, allow_connection_region)
    local valid_regions = {}

    for _, reg in ipairs(regions) do
        local reg_left = math.min(reg[1].x, reg[3].x)
        local reg_right = math.max(reg[1].x, reg[3].x)
        local reg_top = math.min(reg[1].y, reg[3].y)
        local reg_bottom = math.max(reg[1].y, reg[3].y)

        local overlaps_room1 = reg_left < room1.pos.x + room1.width and
            reg_right > room1.pos.x and reg_top < room1.pos.y + room1.height and
            reg_bottom > room1.pos.y
        local overlaps_room2 = reg_left < room2.pos.x + room2.width and
            reg_right > room2.pos.x and reg_top < room2.pos.y + room2.height and
            reg_bottom > room2.pos.y

        if (not overlaps_room1 and not overlaps_room2) or
            (allow_connection_region and overlaps_room1 and overlaps_room2) then
            table.insert(valid_regions, reg)
        end
    end

    return valid_regions
end

-- Return a list of rectangles which share points on at least 1 axis with each room, including
-- buffer space to prevent corridors extending past room boundaries
local function get_overlap_regions(room1, room2, buffer)
    local rects = get_boundary_intersections(room1, room2, buffer)
    local regions = filter_valid_regions(rects, room1, room2)
    local center_delta_x = math.abs(room1:GetCenter().x - room2:GetCenter().x)
    local center_delta_y = math.abs(room1:GetCenter().y - room2:GetCenter().y)
    local overlap_x = math.min(room1.pos.x + room1.width, room2.pos.x + room2.width) -
        math.max(room1.pos.x, room2.pos.x)
    local overlap_y = math.min(room1.pos.y + room1.height, room2.pos.y + room2.height) -
        math.max(room1.pos.y, room2.pos.y)
    local axis

    if overlap_x >= 2 * buffer and overlap_y <= buffer then
        axis = "x"
    elseif overlap_y >= 2 * buffer and overlap_x <= buffer then
        axis = "y"
    elseif center_delta_x > buffer and center_delta_y <= buffer then
        axis = "y"
    elseif center_delta_y > buffer and center_delta_x <= buffer then
        axis = "x"
    end

    if axis then
        local room2_start = room2.pos[axis]
        local room2_end = room2_start + room2[axis == "x" and "width" or "height"]

        for _, region in ipairs(regions) do
            local min_value = math.min(region[1][axis], region[3][axis])
            local max_value = math.max(region[1][axis], region[3][axis])

            if min_value < room2_start and max_value > room2_start then
                max_value = room2_start - buffer
            end

            if min_value < room2_end and max_value > room2_end then
                min_value = room2_end + buffer
            end

            local x1, x2 = math.min(region[1].x, region[3].x), math.max(region[1].x, region[3].x)
            local y1, y2 = math.min(region[1].y, region[3].y), math.max(region[1].y, region[3].y)

            if axis == "x" then
                x1, x2 = min_value, max_value
            else
                y1, y2 = min_value, max_value
            end

            region =
            {
                Point(x1, y1),
                Point(x2, y1),
                Point(x2, y2),
                Point(x1, y2)
            }
        end
    end

    return filter_room_collisions(regions, room1, room2, axis ~= nil)
end

local function get_connection_points_monoaxial(src, dest, style, width)
    local regions = get_overlap_regions(src, dest, width / 2)
    local conn_pts = {}

    for _, region in ipairs(regions) do
        local reg_width = region[2].x - region[1].x
        local reg_height = region[3].y - region[2].y
        local h_mid = Edge(region[1], region[2]):getMidPoint().x
        local v_mid = Edge(region[2], region[3]):getMidPoint().y
        local h_bias = reg_width / 2 * Normal(style.placement_offset)
        local v_bias = reg_height / 2 * Normal(style.placement_offset)

        -- TODO: Consider adding all 4 outcomes of these rolls as connection points
        if math.random() >= 0.5 then
            h_bias = h_bias * -1
        end

        if math.random() >= 0.5 then
            v_bias = v_bias * -1
        end

        local pt = Point(h_mid + h_bias, v_mid + v_bias):round()
        local src_c = src:GetCenter()
        local dest_c = dest:GetCenter()

        -- pt is to the right of src
        if pt.x >= src.pos.x + src.width then
            -- pt is above dest
            if pt.y <= dest.pos.y then
                table.insert(conn_pts,
                {
                    Point(src_c.x, pt.y),
                    pt,
                    Point(pt.x, dest_c.y)
                })
            -- pt is in between src and dest
            elseif pt.y >= dest.pos.y and pt.y <= dest.pos.y + dest.height then
                table.insert(conn_pts,
                {
                    Point(src_c.x, pt.y),
                    Point(dest_c.x, pt.y)
                })
            -- pt is below dest
            else
                table.insert(conn_pts,
                {
                    Point(src_c.x, pt.y),
                    pt,
                    Point(pt.x, dest_c.y)
                })
            end
        -- pt is to the left of src
        elseif pt.x <= src.pos.x then
            -- pt is above dest
            if pt.y <= dest.pos.y then
                table.insert(conn_pts,
                {
                    Point(src_c.x, pt.y),
                    pt,
                    Point(pt.x, dest_c.y)
                })
            -- pt is in between src and dest
            elseif pt.y >= dest.pos.y and pt.y <= dest.pos.y + dest.height then
                table.insert(conn_pts,
                {
                    Point(src_c.x, pt.y),
                    Point(dest_c.x, pt.y)
                })
            -- pt is below dest
            else
                table.insert(conn_pts,
                {
                    Point(src_c.x, pt.y),
                    pt,
                    Point(pt.x, dest_c.y)
                })
            end
        -- pt is above src
        elseif pt.y <= src.pos.y then
            -- pt is to the left of dest
            if pt.x <= dest.pos.x then
                table.insert(conn_pts,
                {
                    Point(pt.x, src_c.y),
                    pt,
                    Point(dest_c.x, pt.y)
                })
            -- pt is in between src and dest horizontally
            elseif pt.x >= dest.pos.x and pt.x <= dest.pos.x + dest.width then
                table.insert(conn_pts,
                {
                    Point(pt.x, src_c.y),
                    Point(pt.x, dest_c.y)
                })
            -- pt is to the right of dest
            else
                table.insert(conn_pts,
                {
                    Point(pt.x, src_c.y),
                    pt,
                    Point(dest_c.x, pt.y)
                })
            end
        -- pt is below src
        elseif pt.y >= src.pos.y + src.height then
            -- pt is to the left of dest
            if pt.x <= dest.pos.x then
                table.insert(conn_pts,
                {
                    Point(pt.x, src_c.y),
                    pt,
                    Point(dest_c.x, pt.y)
                })
            -- pt is in between src and dest horizontally
            elseif pt.x >= dest.pos.x and pt.x <= dest.pos.x + dest.width then
                table.insert(conn_pts,
                {
                    Point(pt.x, src_c.y),
                    Point(pt.x, dest_c.y)
                })
            -- pt is to the right of dest
            else
                table.insert(conn_pts,
                {
                    Point(pt.x, src_c.y),
                    pt,
                    Point(dest_c.x, pt.y)
                })
            end
        else
            local vertical_connection = math.abs(src_c.y - dest_c.y) > math.abs(src_c.x - dest_c.x)
            local pt_in_dest_x = pt.x >= dest.pos.x and pt.x <= dest.pos.x + dest.width
            local pt_in_dest_y = pt.y >= dest.pos.y and pt.y <= dest.pos.y + dest.height

            if vertical_connection and pt_in_dest_x then
                table.insert(conn_pts, {
                    Point(pt.x, src_c.y),
                    Point(pt.x, dest_c.y)
                })
            elseif pt_in_dest_y then
                table.insert(conn_pts, {
                    Point(src_c.x, pt.y),
                    Point(dest_c.x, pt.y)
                })
            elseif pt_in_dest_x then
                table.insert(conn_pts, {
                    Point(pt.x, src_c.y),
                    Point(pt.x, dest_c.y)
                })
            end
        end
    end

    local inset = width / 2

    local function fits_room(room, point)
        return point.x >= room.pos.x + inset and
            point.x <= room.pos.x + room.width - inset and
            point.y >= room.pos.y + inset and
            point.y <= room.pos.y + room.height - inset
    end

    for i = #conn_pts, 1, -1 do
        local path = conn_pts[i]

        if not fits_room(src, path[1]) or not fits_room(dest, path[#path]) then
            table.remove(conn_pts, i)
        end
    end

    return conn_pts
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

    require("roomshapes." .. self.biome.shape.shape)(self.border, self.biome.shape, self.width, self.height)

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

    -- TODO: Break these out into modules
    if self.biome.corridor_style.corridor_style == "monoaxial" then
        conn_pts = get_connection_points_monoaxial(self, other, self.biome.corridor_style, width)
    else
        conn_pts = get_connection_points(self, other, self.biome.corridor_style)
    end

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

    table.sort(conn_pts, function(a, b) return #a < #b end)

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
