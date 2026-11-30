require("tools.delaunay")

local Layout = {}

setmetatable(Layout,
{
    __call = function(l, ...)
        return l:new(...)
    end,
})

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
end

function Layout:CalcBranches()
    return 0
end

function Layout:Branch(path)
    return Layout(self.template, self.data, path, self.areas)
end

function Layout:Inherit()
    return Layout(self.template, self.data, self.path, self.areas)
end

local function get_axis_position(center, area_pos, area_size, room_size, prefer_furthest_walls)
    local max_offset = math.max(0, area_size - room_size)
    local min_offset = 0

    if prefer_furthest_walls then
        local start_offset = center - area_pos
        local end_offset = area_size - start_offset
        local prefer_end = end_offset > start_offset
        if end_offset == start_offset then
            prefer_end = math.random() < 0.5
        end

        if prefer_end then
            min_offset = max_offset * 0.75
        else
            max_offset = max_offset * 0.25
        end
    end

    return area_pos + math.random(math.ceil(min_offset), math.floor(max_offset))
end

function Layout:NextRoom(grid, rooms, parent, biome, prefabs)
    local area = self.data.area
    if not area then
        local name = self.data.area_name
        if name then
            print("random_in_area references unknown area '" .. tostring(name) .. "'.")
        else
            print("random_in_area requires an area name.")
        end
        return false
    end

    local allow_same_biome = self.template[self.path].allow_same_biome_collision
    local prefer_furthest_walls = self.template[self.path].prefer_furthest_walls
    local new_room
    local rand = math.random()
    local possible_prefabs = {}

    for prefab, odds in pairs(prefabs and prefabs[self.path] or {}) do
        if rand < odds then
            table.insert(possible_prefabs, prefab)
        end
    end

    table.sort(possible_prefabs, function(a, b)
        return a.file < b.file
    end)

    new_room = table.getrandom(possible_prefabs)

    if new_room then
        new_room.layout = self:Inherit()
    else
        new_room = Room:Create(
            table.getrange(self.template[self.path].room_width),
            table.getrange(self.template[self.path].room_height),
            biome,
            self:Inherit())
    end

    if new_room.width > area.width or new_room.height > area.height then
        return nil
    end

    new_room.ready_for_fill = false
    new_room.roomid = #rooms + 1
    new_room.pos = Point(
        get_axis_position(
            area.center.x,
            area.pos.x,
            area.width,
            new_room.width,
            prefer_furthest_walls
        ),
        get_axis_position(
            area.center.y,
            area.pos.y,
            area.height,
            new_room.height,
            prefer_furthest_walls
        )
    )

    for _, other in ipairs(rooms) do
        if new_room:Intersects(other) and not (allow_same_biome and other.biome == biome) then
            return nil
        end
    end

    return new_room
end

function Layout:Update()
end

return Layout