local imgui = require("cimgui")
local ffi = require("ffi")
require("tools.template")

SaveDialog = {}
SaveDialog.__index = SaveDialog

setmetatable(SaveDialog,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function SaveDialog.new(project)
    assert(project and type(project) == "table", "SaveDialog.new(): project must be a table!")

    local self = setmetatable({}, SaveDialog)
    self.__index = self
    self.project = project
    self.path = ffi.new("char[?]", 256)
    self.open = ffi.new("bool[1]", true)

    table.insert(Widgets, self)
    self.window_id = #Widgets

    return self
end

function SaveDialog:Draw()
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({100, 100}, imgui.ImGuiCond_FirstUseEver)
    imgui.Begin("Save", self.open)

    if not self.open[0] then
        self:Close()
        return
    end

    imgui.Text("Save as: saves/")
    imgui.SameLine()
    imgui.InputText("##saveas", self.path, 256)
    imgui.SameLine()

    if imgui.Button("Save") then
        -- TODO: handle failure
        self.project:Save("saves/" .. ffi.string(self.path) .. ".lua")
        self:Close()
        return
    end

    if imgui.Button("Cancel") then
        self:Close()
        return
    end

    imgui.End()
end

function SaveDialog:Close()
    table.remove(Widgets, self.window_id)
    self = nil
    imgui.End()
end