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
    end

    for i = 1, max_attempts do
        attempts = attempts + 1
        dungeon = CreateDungeon(seed, OpenProject:Convert())

        if dungeon and dungeon.completed then
            OpenProject.dungeon = dungeon
            success = true
            break
        else
            if MainMenu.Settings.RenderFailures.data[0] then
                OpenProject.dungeon = dungeon

                if OpenProject.dungeon.completed then
                    break
                end
            end
        end   
    end

    if success then
        print("Successfully generated dungeon in " .. tostring(attempts) .. " attempts.")
    else
        print(tostring(attempts) .. " attempts failed to generate a dungeon.")
    end

    return OpenProject.dungeon
end

function Quickbar.new(width, height)
    local self = setmetatable({}, Quickbar)
    self.__index = self

    self.width = width or love.graphics.getWidth()
    self.height = height or love.graphics.getHeight()
    self.coroutines = {}
    self.drawmodes =
    {
        grid = ffi.new("bool[1]"),
        rooms = ffi.new("bool[1]"),
        triangles = ffi.new("bool[1]"),
        mst = ffi.new("bool[1]"),
        mstgraph = ffi.new("bool[1]"),
        corridors = ffi.new("bool[1]"),
        path = ffi.new("bool[1]"),
    }
    self.template = OpenProject.generation
    self.seed = nil

    return self
end

function Quickbar:GetMapModes()
    local modes = {}
    local order = 
        {"grid", "rooms", "triangles", "mst",
        "mstgraph", "corridors", "path"}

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
    imgui.PushItemWidth(200)
    imgui.PushTextWrapPos(0)

    if imgui.Button("Generate") then
        if MainMenu.Settings.SingleThreaded.data[0] then
            attempt_generation(self.seed)
        else
            if AsyncTasks["Quickbar_Generate"] == nil or 
                coroutine.status(AsyncTasks["Quickbar_Generate"]) == "dead" then

                AsyncTasks["Quickbar_Generate"] = coroutine.create(
                    function() attempt_generation(self.seed) end
                )
            end
        end
    end

    local new_seed = ffi.new("char[16]")

    if tonumber(self.seed) then
        ffi.copy(new_seed, self.seed, 16)
    end

    imgui.SameLine()
    imgui.InputText("Seed value", new_seed, 16)
    self.seed = ffi.string(new_seed)

    if not tonumber(self.seed) then
        self.seed = last_seed
    end

    if imgui.Button("Map View") then
        if OpenProject.dungeon then
            OpenProject.dungeon:RenderGameView(GameRenderer)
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
        imgui.Checkbox("Corridors", self.drawmodes.corridors)
        imgui.Checkbox("Path", self.drawmodes.path)
        imgui.TreePop()
    end

    imgui.PopItemWidth()
    imgui.End()
end