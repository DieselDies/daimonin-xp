require("tile")
require("tools.normal")
local connect = require("connections.connect")
local add_doors = require("connections.doors")

local Monoaxial = {}
Monoaxial.__index = Monoaxial

function Monoaxial:Connect(src, dest)
    local style = src.biome.corridor_style
    local width = table.getrange(src.biome.corridor_width)
    local conn_pts = self:GetConnectionPoints(src, dest, style, width)
    local walls_removed = connect(src, dest, conn_pts, width)

    if walls_removed and style.include_doors then
        add_doors(walls_removed)
    end

    return walls_removed
end

local function get_connection_path(src, dest, pt)
    local src_c = src:GetCenter()
    local dest_c = dest:GetCenter()

    if pt.x >= src.pos.x + src.width then
        if pt.y <= dest.pos.y then
            return {Point(src_c.x, pt.y), pt, Point(pt.x, dest_c.y)}
        elseif pt.y >= dest.pos.y and pt.y <= dest.pos.y + dest.height then
            return {Point(src_c.x, pt.y), Point(dest_c.x, pt.y)}
        else
            return {Point(src_c.x, pt.y), pt, Point(pt.x, dest_c.y)}
        end
    elseif pt.x <= src.pos.x then
        if pt.y <= dest.pos.y then
            return {Point(src_c.x, pt.y), pt, Point(pt.x, dest_c.y)}
        elseif pt.y >= dest.pos.y and pt.y <= dest.pos.y + dest.height then
            return {Point(src_c.x, pt.y), Point(dest_c.x, pt.y)}
        else
            return {Point(src_c.x, pt.y), pt, Point(pt.x, dest_c.y)}
        end
    elseif pt.y <= src.pos.y then
        if pt.x <= dest.pos.x then
            return {Point(pt.x, src_c.y), pt, Point(dest_c.x, pt.y)}
        elseif pt.x >= dest.pos.x and pt.x <= dest.pos.x + dest.width then
            return {Point(pt.x, src_c.y), Point(pt.x, dest_c.y)}
        else
            return {Point(pt.x, src_c.y), pt, Point(dest_c.x, pt.y)}
        end
    elseif pt.y >= src.pos.y + src.height then
        if pt.x <= dest.pos.x then
            return {Point(pt.x, src_c.y), pt, Point(dest_c.x, pt.y)}
        elseif pt.x >= dest.pos.x and pt.x <= dest.pos.x + dest.width then
            return {Point(pt.x, src_c.y), Point(pt.x, dest_c.y)}
        else
            return {Point(pt.x, src_c.y), pt, Point(dest_c.x, pt.y)}
        end
    else
        local vertical_connection = math.abs(src_c.y - dest_c.y) > math.abs(src_c.x - dest_c.x)
        local pt_in_dest_x = pt.x >= dest.pos.x and pt.x <= dest.pos.x + dest.width
        local pt_in_dest_y = pt.y >= dest.pos.y and pt.y <= dest.pos.y + dest.height

        if vertical_connection and pt_in_dest_x then
            return {Point(pt.x, src_c.y), Point(pt.x, dest_c.y)}
        elseif pt_in_dest_y then
            return {Point(src_c.x, pt.y), Point(dest_c.x, pt.y)}
        elseif pt_in_dest_x then
            return {Point(pt.x, src_c.y), Point(pt.x, dest_c.y)}
        end
    end
end

local function get_path_length(path)
    local length = 0

    for i = 1, #path - 1 do
        length = length + math.abs(path[i + 1].x - path[i].x) +
            math.abs(path[i + 1].y - path[i].y)
    end

    return length
end

local function get_minimized_connection_paths(src, dest, region)
    local candidates = {}

    for _, corner in ipairs(region) do
        local path = get_connection_path(src, dest, corner:round())

        if path then
            table.insert(candidates, {
                path = path,
                length = get_path_length(path),
            })
        end
    end

    table.sort(candidates, function(a, b)
        return a.length < b.length
    end)

    local paths = {}
    for _, candidate in ipairs(candidates) do
        table.insert(paths, candidate.path)
    end

    return paths
end

local function get_placement_offset_connection_paths(src, dest, style, region)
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
    local path = get_connection_path(src, dest, pt)

    if path then
        return {path}
    end

    return {}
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

function Monoaxial:GetConnectionPoints(src, dest, style, width)
    require("tile")
    require("tools.normal")

    local regions = get_overlap_regions(src, dest, width / 2)
    local conn_pts = {}

    for _, region in ipairs(regions) do
        local paths

        if style.minimize_corridor_length then
            paths = get_minimized_connection_paths(src, dest, region)
        else
            paths = get_placement_offset_connection_paths(src, dest, style, region)
        end

        for _, path in ipairs(paths) do
            table.insert(conn_pts, path)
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

return Monoaxial
