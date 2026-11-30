local vary = require("tools.vary")
require("tools.delaunay")
require("tools.normal")

local Layout = {}

setmetatable(Layout,
{
    __call = function(l, ...)
        return l:new(...)
    end,
})

local function create_room(grid, parent, biome, angle, layout, prefabs)
    local x, y
    local rand = math.random()
    local possible_prefabs = {}

    for prefab, odds in pairs(prefabs) do
        if rand < odds then
            table.insert(possible_prefabs, prefab)
        end
    end

    table.sort(possible_prefabs, function(a, b)
        return a.file < b.file
    end)

    local prefab = table.getrandom(possible_prefabs)
    local room

    if prefab then
        prefab.layout = layout
        room = prefab
    else
        local width = table.getrange(layout.template[layout.path].room_width)
        local height = table.getrange(layout.template[layout.path].room_height)
        room = Room:Create(width, height, biome, layout)
        room:Outline()
        room:Compact()
    end

    if parent then
        local tw = parent.width + room.width
        local th = parent.height + room.height
        local pc = parent:GetCenter()
        local cx, cy

        if angle > math.pi then
            angle = -(2 * math.pi - angle)
        end

        if math.abs(angle) < math.atan2(th, tw) then
            cx = pc.x + tw / 2
            cy = pc.y + tw / 2 * math.tan(angle)
        elseif angle >= math.atan2(th, tw) and angle < math.atan2(th, -tw) then
            cx = pc.x + th / 2 / math.tan(angle)
            cy = pc.y + th / 2
        elseif math.abs(angle) >= math.atan2(th, -tw) then
            cx = pc.x - tw / 2
            cy = pc.y - tw / 2 * math.tan(angle)
        else
            cx = pc.x - th / 2 / math.tan(angle)
            cy = pc.y - th / 2
        end

        x = math.floor(cx - room.width / 2)
        y = math.floor(cy - room.height / 2)
    elseif layout.data.area then
        local area = layout.data.area
        local start = layout.data.start
        x = math.floor(area.pos.x + start.x * (area.width - room.width))
        y = math.floor(area.pos.y + start.y * (area.height - room.height))
    else
        -- The layout chose its start in Initialize as a fraction of the free grid space
        local start = layout.data.start
        local margin = layout.data.start_margin
        x = math.floor(margin + start.x * (grid.width - room.width - 2 * margin))
        y = math.floor(margin + start.y * (grid.height - room.height - 2 * margin))
        if start.x == 0 then x = margin elseif start.x == 1 then x = grid.width - room.width - margin end
        if start.y == 0 then y = margin elseif start.y == 1 then y = grid.height - room.height - margin end
    end

    room.pos.x = x
    room.pos.y = y

    return room
end

local function get_separation(r, axis)
    return r.layout.data["separation_" .. axis] or 0
end

local function separate_room(room, parent, rooms)
    assert(room, "separate_room(): room must not be nil!")
    assert(parent, "separate_room(): parent must not be nil!")
    assert(rooms and type(rooms) == "table" and #rooms > 0,
        "separate_room() cannot be performed without existing rooms!")

    local origin_x = room.pos.x
    local origin_y = room.pos.y
    local best_position
    local best_distance
    local separation_x = math.max(0, get_separation(room, "x"))
    local separation_y = math.max(0, get_separation(room, "y"))
    local area = room.layout.data.area

    local function nearest_available_position(axis, fixed_pos, range_start, range_end, origin)
        local fixed_axis = axis == "x" and "y" or "x"
        local axis_size = axis == "x" and "width" or "height"
        local fixed_size = fixed_axis == "x" and "width" or "height"
        local blocked = {}

        for _, r in ipairs(rooms) do
            if r ~= parent then
                local fixed_separation = math.max(
                    get_separation(room, fixed_axis),
                    get_separation(r, fixed_axis),
                    0)

                if fixed_pos + room[fixed_size] > r.pos[fixed_axis] - fixed_separation and
                    fixed_pos < r.pos[fixed_axis] + r[fixed_size] + fixed_separation then
                    local separation = math.max(
                        get_separation(room, axis),
                        get_separation(r, axis),
                        0)

                    table.insert(blocked, {
                        first = r.pos[axis] - separation - room[axis_size] + 1,
                        last = r.pos[axis] + r[axis_size] + separation - 1,
                    })
                end
            end
        end

        table.sort(blocked, function(a, b)
            return a.first < b.first
        end)

        local nearest
        local nearest_distance
        local next_position = range_start

        local function check_range(first, last)
            if first <= last then
                local position = math.max(first, math.min(origin, last))
                local distance = math.abs(position - origin)

                if not nearest_distance or distance < nearest_distance then
                    nearest = position
                    nearest_distance = distance
                end
            end
        end

        for _, interval in ipairs(blocked) do
            if interval.last >= next_position and interval.first <= range_end then
                check_range(next_position, math.min(range_end, interval.first - 1))
                next_position = math.max(next_position, interval.last + 1)

                if next_position > range_end then
                    break
                end
            end
        end

        check_range(next_position, range_end)
        return nearest
    end

    local function check_edge(axis, fixed_pos, range_start, range_end)
        if area then
            local fixed_axis = axis == "x" and "y" or "x"
            local fixed_size = fixed_axis == "x" and "width" or "height"
            local variable_size = axis == "x" and "width" or "height"
            local fixed_min = area.pos[fixed_axis]
            local fixed_max = fixed_min + area[fixed_size] - room[fixed_size]
            local variable_min = area.pos[axis]
            local variable_max = variable_min + area[variable_size] - room[variable_size]

            if fixed_pos < fixed_min or fixed_pos > fixed_max then
                return
            end

            range_start = math.max(range_start, variable_min)
            range_end = math.min(range_end, variable_max)
            if range_start > range_end then
                return
            end
        end

        local origin = axis == "x" and origin_x or origin_y
        local fixed_axis_separation = axis == "x" and separation_y or separation_x
        local variable_separation = axis == "x" and separation_x or separation_y

        local function consider_range(first, last)
            local position = nearest_available_position(
                axis, fixed_pos, first, last, origin)

            if not position then
                return
            end

            local x = axis == "x" and position or fixed_pos
            local y = axis == "y" and position or fixed_pos
            local distance = math.abs(x - origin_x) + math.abs(y - origin_y)

            if not best_distance or distance < best_distance then
                best_position = {x = x, y = y}
                best_distance = distance
            end
        end

        if fixed_axis_separation > 0 or variable_separation == 0 then
            consider_range(range_start, range_end)
        else
            consider_range(range_start, range_start)
            consider_range(range_end, range_end)
        end
    end

    -- Place the child nearest its original position while honoring parent separation.
    check_edge("y", parent.pos.x - room.width - separation_x,
        parent.pos.y - room.height - separation_y,
        parent.pos.y + parent.height + separation_y)
    check_edge("y", parent.pos.x + parent.width + separation_x,
        parent.pos.y - room.height - separation_y,
        parent.pos.y + parent.height + separation_y)
    check_edge("x", parent.pos.y - room.height - separation_y,
        parent.pos.x - room.width - separation_x,
        parent.pos.x + parent.width + separation_x)
    check_edge("x", parent.pos.y + parent.height + separation_y,
        parent.pos.x - room.width - separation_x,
        parent.pos.x + parent.width + separation_x)

    if not best_position then
        return false
    end

    room.pos.x = best_position.x
    room.pos.y = best_position.y
    return true
end

function Layout:new(p_template, p_data, path, areas)
    local layout = {}

    setmetatable(layout, self)
    self.__index = self
    layout.path = path
    layout.template = p_template
    layout.areas = areas or {}
    layout.data = {}

    if not layout.path then
        layout.path = "main_path"
    end

    if p_data then
        for k, v in pairs(p_data) do
            layout.data[k] = v
        end
    end

    layout:Initialize()

    return layout
end

function Layout:CopyData()
    local data = {}

    for k, v in pairs(self) do
        if type(v) ~= "function" then
            data[k] = v
        end
    end

    return data
end

function Layout:Initialize()
    local area_name = self.template[self.path].area_name
    if area_name == "" then
        area_name = nil
    end
    self.data.area_name = area_name
    self.data.area = area_name and self.areas[area_name] or nil

    if not self.data.travel_direction then
        -- Start near a random edge and travel away from it.
        -- start is the position as a fraction of the grid, resolved by create_room.
        local edge = math.random(4)
        local along = math.random()
        local margin_range = self.template[self.path].start_margin
        self.data.start_margin = margin_range and table.getrange(margin_range) or 2

        if edge == 1 then
            self.data.start = {x = 0, y = along}
        elseif edge == 2 then
            self.data.start = {x = along, y = 0}
        elseif edge == 3 then
            self.data.start = {x = 1, y = along}
        else
            self.data.start = {x = along, y = 1}
        end

        -- Head toward the middle of the grid so the path moves away from every edge, not just the starting one
        local direction = math.atan2(0.5 - self.data.start.y, 0.5 - self.data.start.x)
        if direction < 0 then
            direction = direction + 2 * math.pi
        end
        self.data.travel_direction = direction
    end

    self.data.monoaxial_separation = self.template[self.path].monoaxial_separation
    self.data.separation_x = table.getrange(self.template[self.path].separation_magnitude_x)
    self.data.separation_y = table.getrange(self.template[self.path].separation_magnitude_y)
end

function Layout:CalcBranches()
    return math.floor(self.template[self.path].max_branches * Normal(self.template[self.path].branch_probability) + 0.5)
end

function Layout:Branch(path)
    local child = Layout(self.template, self.data, path, self.areas)
    child:Initialize()

    return child
end

function Layout:Inherit()
    return Layout(self.template, self.data, self.path, self.areas)
end

function Layout:NextRoom(grid, rooms, parent, biome, prefabs)
    if self.data.area_name and not self.data.area then
        print("line layout references unknown area '" .. tostring(self.data.area_name) .. "'.")
        return false
    end

    local angle = vary(self.data.travel_direction, math.pi / 4)
    local new_room = create_room(grid, parent, biome, angle, self:Inherit(), prefabs[self.path])
    if self.data.area and
        (new_room.width > self.data.area.width or new_room.height > self.data.area.height) then
        return nil
    end
    new_room.roomid = #rooms + 1

    if parent then
        if not separate_room(new_room, parent, rooms) then
            return nil
        end
    end

    return new_room
end

function Layout:Update()
end

return Layout