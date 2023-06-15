local imgui = require("cimgui")
local ffi = require("ffi")
require("tools.template")

MobCreator = {}
MobCreator.__index = MobCreator

setmetatable(MobCreator, 
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function MobCreator.new(width, height)
    local self = setmetatable({}, MobCreator)
    self.__index = self

    self.width = width or love.graphics.getWidth()
    self.height = height or love.graphics.getHeight()

    self.template = OpenProject.monsters

    return self
end

function MobCreator:Draw()
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({self.width, self.height}, imgui.ImGuiCond_FirstUseEver)
    imgui.Begin("Monsters")
    imgui.PushTextWrapPos(0)

    self.template:Draw()

    imgui.End()
end