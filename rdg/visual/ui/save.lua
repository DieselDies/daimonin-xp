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

function SaveDialog.new()
    local self = setmetatable({}, SaveDialog)
    self.__index = self
    self.hidden = true
    self.path = ffi.new("char[?]", 256)

    return self
end

function SaveDialog:Draw()
    if not self.hidden then
        imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
        imgui.SetNextWindowSize({100, 100}, imgui.ImGuiCond_FirstUseEver)
        imgui.Begin("Save")
        imgui.Text("Save as: saves/")
        imgui.SameLine()
        imgui.InputText("##saveas", self.path, 256)
        imgui.SameLine()
        if imgui.Button("Save") then
            OpenProject:Save("saves/" .. ffi.string(self.path) .. ".lua")
            self:Hide()
        end
        imgui.End()
    end
end

function SaveDialog:Show()
    self.hidden = false
    self.path[0] = 0
end

function SaveDialog:Hide()
    self.hidden = true
end