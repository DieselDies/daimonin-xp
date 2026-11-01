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

local function attempt_generation(seed)
    local max_attempts = MainMenu.Settings.GenerationAttempts.data[0]
    local attempts = 0
    local dungeon = nil
    local success = false

    if tonumber(seed) then
        seed = tonumber(seed)
        max_attempts = 1
    else
        seed = nil
    end

    for i = 1, max_attempts do
        attempts = attempts + 1
        dungeon = Dungeon.Create(seed, OpenProject:Convert())

        if dungeon and dungeon.completed then
            OpenProject.dungeon = dungeon
            Widgets["debug view"]:Update(OpenProject.dungeon)
            success = true
            break
        else
            if MainMenu.Settings.RenderFailures.data[0] then
                OpenProject.dungeon = dungeon
                Widgets["debug view"]:Update(OpenProject.dungeon)

                if OpenProject.dungeon.completed then
                    break
                end
            end
        end

        YieldIfVisual()
    end

    if success then
        print("Successfully generated dungeon in " .. tostring(attempts) .. " attempts.")
    else
        print(tostring(attempts) .. " attempts failed to generate a dungeon.")
    end

    return OpenProject.dungeon
end

function Quickbar.new(width, height, seed)
    local self = setmetatable({}, Quickbar)
    self.__index = self
    self.width = width or love.graphics.getWidth()
    self.height = height or love.graphics.getHeight()
    self.coroutines = {}
    self.template = OpenProject.generation
    self.seed = ffi.new("char[16]", tostring(seed or ""))

    return self
end

function Quickbar:Draw()
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({self.width, self.height}, imgui.ImGuiCond_FirstUseEver)
    imgui.Begin("Quickbar")
    imgui.PushItemWidth(200)
    imgui.PushTextWrapPos(0)

    if imgui.Button("Generate") then
        math.randomseed() -- Prevent the previous seed value from influencing future seeds

        if MainMenu.Settings.SingleThreaded.data[0] then
            attempt_generation(tonumber(ffi.string(self.seed)))
        else
            if AsyncTasks["Quickbar_Generate"] == nil or
                coroutine.status(AsyncTasks["Quickbar_Generate"]) == "dead" then

                AsyncTasks["Quickbar_Generate"] = coroutine.create(
                    function() attempt_generation(tonumber(ffi.string(self.seed))) end
                )
            end
        end
    end

    imgui.SameLine()
    imgui.InputText("Seed value", self.seed, 16)

    if imgui.Button("Map View") then
        if OpenProject.dungeon then
            Widgets["map view"]:Update(OpenProject.dungeon)
        end
    end

    self.template:Draw()

    imgui.PopItemWidth()
    imgui.End()
end