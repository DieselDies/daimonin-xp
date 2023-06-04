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

    self.template = Template("defs.monster")

    return self
end

function MobCreator:Draw()
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({self.width, self.height}, imgui.ImGuiCond_FirstUseEver)
    imgui.Begin("Monsters")
    imgui.PushTextWrapPos(0)

    if imgui.Button("Update") then

    end
    self.template:Draw()

    imgui.End()
end

-- Return a list of created monsters, with a unique string as the keys,
-- and the values being key-value pairs of attributes and values separated
-- by line feeds.
function MobCreator:ListMonsters()
    local monsters = {}

    if self.template.monsters == nil or self.template.monsters == {} then
        return {}
    end
    for k, v in pairs(self.template.monsters) do
        if type(v) == "table" then
            local monster = {}

            for k2, v2 in pairs(v) do
                if type(v2) == "table" then
                    local attributes = {}

                    for k3, v3 in pairs(v2) do
                        table.insert(attributes, k3 .. " " .. tostring(v3[0]))
                    end

                    monster[k2] = table.concat(attributes, "\n")
                else
                    monster[k2] = v2
                end
            end

            monsters[k] = monster
        end
    end

    return monsters
end