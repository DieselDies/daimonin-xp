local imgui = require("cimgui")
local ffi = require("ffi")
require("tools.template")

Quickbar = {}
Quickbar.__index = Quickbar

setmetatable(Quickbar, 
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function Quickbar.new(width, height)
    local self = setmetatable({}, Quickbar)
    self.__index = self

    self.width = width or love.graphics.getWidth()
    self.height = height or love.graphics.getHeight()
    self.buttons = {}
    self.coroutines = {}
    self.drawmodes =
    {
        grid = ffi.new("bool[1]"),
        rooms = ffi.new("bool[1]"),
        triangles = ffi.new("bool[1]"),
        mst = ffi.new("bool[1]"),
        mstgraph = ffi.new("bool[1]"),
        finalgraph = ffi.new("bool[1]"),
        corridors = ffi.new("bool[1]"),
    }
    self.template = OpenProject.generation

    return self
end

function Quickbar:AddButton(title, callback, offload)
    if offload then
        self.buttons[title] = function()
            if AsyncTasks["Quickbar_" .. title] == nil or 
                coroutine.status(AsyncTasks["Quickbar_" .. title]) == "dead" then

                    AsyncTasks["Quickbar_" .. title] = coroutine.create(
                        function()
                            callback()
                        end
                    )
            end
        end
    else
        self.buttons[title] = callback
    end
end

function Quickbar:GetMapModes()
    local modes = {}
    local order = 
        {"grid", "rooms", "triangles", "mst",
        "mstgraph", "finalgraph", "corridors"}

    for _, mode in pairs(order) do
        if self.drawmodes[mode] and self.drawmodes[mode][0] then
            table.insert(modes, mode)
        end
    end
    
    return modes
end

function Quickbar:Draw()
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({self.width, self.height}, imgui.ImGuiCond_FirstUseEver)
    imgui.Begin("Quickbar")
    imgui.PushTextWrapPos(0)

    for title, callback in pairs(self.buttons) do
        if imgui.Button(title) then
            callback()
        end
    end

    if imgui.TreeNodeEx_Str("Generation settings", nil) then
        self.template:Draw()
        imgui.TreePop()
    end

    if imgui.TreeNodeEx_Str("Visuals", nil) then
        imgui.Checkbox("Tiles", self.drawmodes.grid)
        imgui.Checkbox("Rooms", self.drawmodes.rooms)
        imgui.Checkbox("Triangles", self.drawmodes.triangles)
        imgui.Checkbox("MST", self.drawmodes.mst)
        imgui.Checkbox("MST graph", self.drawmodes.mstgraph)
        imgui.Checkbox("Final graph", self.drawmodes.finalgraph)
        imgui.Checkbox("Corridors", self.drawmodes.corridors)
        imgui.TreePop()
    end

    imgui.End()
end