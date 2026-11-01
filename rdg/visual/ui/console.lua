local imgui = require "cimgui"
local ffi = require("ffi")

Console = {}
Console.__index = Console

setmetatable(Console, 
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function Console.new(title, x, y, width, height)
    local self = setmetatable({}, Console)
    self.__index = self
    self.open = ffi.new("bool[1]", true)
    self.title = title or "New Console"
    self.width = width or love.graphics.getWidth()
    self.height = height or love.graphics.getHeight()
    self.x = x or 0
    self.y = y or 0
    self.text = {}
    self.update_scroll = false

    return self
end

function Console:Message(text)
    table.insert(self.text, tostring(text))
    self.update_scroll = true
end

function Console:Draw()
    local xpos = self.x
    local ypos = self.y

    if xpos < 0 then
        xpos = love.graphics.getWidth() + xpos - self.width
    end
        
    if ypos < 0 then
        ypos = love.graphics.getHeight() + ypos - self.height
    end

    imgui.SetNextWindowPos({xpos, ypos}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({self.width, self.height}, imgui.ImGuiCond_FirstUseEver)
    imgui.Begin(self.title)
    imgui.PushTextWrapPos(0)

    for i = 1, #self.text do
        imgui.TextUnformatted(self.text[i])
    end

    if self.update_scroll then
        imgui.SetScrollHereY(1)
        self.update_scroll = false
    end

    imgui.End()
end