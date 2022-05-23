local imgui = require("cimgui")
local ffi = require("ffi")
local tooltip = require("visual.ui.tooltip")

Quickbar = {}
Quickbar.__index = Quickbar

setmetatable(Quickbar, 
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

-- Forward declaration
local process_object

local function process_int(ref, name, data)
    local min = ffi.new("int[1]")
    local max = ffi.new("int[1]")
    local inc = data.increment
    min[0] = data.min
    max[0] = data.max



    imgui.SliderScalar(name, imgui.ImGuiDataType_S16, ref, min, max, "%u")

    -- Snap to the closest proper increment
    ref[0] = math.floor(ref[0] / inc + 0.5) * inc
end

local function process_int_range(ref_min, ref_max, name, data)
    imgui.DragIntRange2(name, ref_min, ref_max, 0.05, data.min, data.max, "Min: %d", "Max: %d")
end

local function process_float(ref, name, data)
    local min = ffi.new("float[1]")
    local max = ffi.new("float[1]")
    min[0] = data.min
    max[0] = data.max

    imgui.SliderScalar(name, imgui.ImGuiDataType_Float, ref, min, max, "%.3f")
end

local function process_string(ref, name)
    imgui.InputText(name, ref, 128)
end

local function process_set(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        if imgui.Button("Add") then
            table.insert(ref, {})
        end

        for k, v in pairs(ref) do
            process_object(ref[#ref], data)
        end

        imgui.TreePop()
    end
end

process_object = function(base, object)
    for _, k in pairs(object.order) do
        local v = object[k]
        if not v or not v.type then
        elseif v.type == "int" then
            if base[k] == nil then
                base[k] = ffi.new("int[1]")
                base[k][0] = v.default
            end

            process_int(base[k], k, v)
        elseif v.type == "int range" then
            if base[k] == nil then
                base[k] = {}
                base[k][1] = ffi.new("int[1]")
                base[k][2] = ffi.new("int[1]")
                base[k][1][0] = v.default
                base[k][2][0] = v.default
            end

            process_int_range(base[k][1], base[k][2], k, v)
        elseif v.type == "string" then
            if base[k] == nil then
                base[k] = ffi.new("char[128]")
            end

            process_string(base[k], k)
        elseif v.type == "float" then
            if base[k] == nil then
                base[k] = ffi.new("float[1]")
                base[k][0] = v.default
            end

            process_float(base[k], k, v)
        elseif v.type == "set" then
            if base[k] == nil then
                base[k] = {}
            end

            process_set(base[k], k, v)
        end

        if v.tooltip ~= nil then
            tooltip(v.tooltip)
        end
    end
end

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
        --corridors = ffi.new("bool[1]"),
    }
    self.template = {}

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

    for mode, show in pairs(self.drawmodes) do
        if show[0] then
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

    local tree_flags = imgui.ImGuiTreeNodeFlags_OpenOnArrow

    if imgui.TreeNodeEx_Str("Generation settings", flags) then
        local default = require("defs.default")

        process_object(self.template, default)

        imgui.TreePop()
    end

    if imgui.TreeNodeEx_Str("Visuals", flags) then
        imgui.Checkbox("Tiles", self.drawmodes.grid)
        imgui.Checkbox("Rooms", self.drawmodes.rooms)
        imgui.Checkbox("Triangles", self.drawmodes.triangles)
        imgui.Checkbox("MST", self.drawmodes.mst)
        imgui.Checkbox("MST graph", self.drawmodes.mstgraph)
        imgui.Checkbox("Final graph", self.drawmodes.finalgraph)
        imgui.TreePop()
    end

    imgui.End()
end