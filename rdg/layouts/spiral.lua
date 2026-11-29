local LineLayout = require("layouts.line")

local Layout = {}

setmetatable(Layout,
{
    __call = function(l, ...)
        return l:new(...)
    end,
})

function Layout:new(path_groups, data, path, areas)
    local layout = {}
    setmetatable(layout, self)
    self.__index = self

    layout.template = path_groups
    layout.path = path or "main_path"
    layout.areas = areas or {}
    layout.inner = LineLayout(path_groups, data, path, areas)
    layout.data = layout.inner.data

    return layout
end

function Layout:CopyData()
    local data = {}

    for key, value in pairs(self) do
        if type(value) ~= "function" then
            data[key] = value
        end
    end

    return data
end

function Layout:CalcBranches()
    return self.inner:CalcBranches()
end

function Layout:Branch(path)
    return Layout(self.template, self.data, path, self.areas)
end

function Layout:Inherit()
    local inherited = Layout(self.template, self.data, self.path, self.areas)
    inherited.data = self.data
    inherited.inner.data = self.data
    return inherited
end

function Layout:NextRoom(grid, rooms, parent, biome, prefabs)
    local room = self.inner:NextRoom(grid, rooms, parent, biome, prefabs)
    self.data = self.inner.data

    if room then
        self.data.travel_direction = self.data.travel_direction + math.pi / 4
        self.inner.data = self.data
        room.layout = self:Inherit()
    end

    return room
end

function Layout:Update()
end

return Layout
