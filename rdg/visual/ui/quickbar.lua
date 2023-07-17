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
    self.seed = nil

    return self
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

    if imgui.Button("Generate") then
        if AsyncTasks["Quickbar_Generate"] == nil or 
            coroutine.status(AsyncTasks["Quickbar_Generate"]) == "dead" then

            AsyncTasks["Quickbar_Generate"] = coroutine.create(
                function()
                    local seed
                    local attempts = 20
                    local dungeon = nil

                    if tonumber(self.seed) then
                        seed = tonumber(self.seed)
                        attempts = 1
                    end

                    for i = 1, attempts do
                        dungeon = CreateDungeon(seed, OpenProject:Convert())

                        if dungeon then
                            OpenProject.dungeon = dungeon
                            break
                        end
                    end

                    if dungeon then
                        print("Successfully generated dungeon.")
                    else
                        print(tostring(attempts) .. " attempts failed to generate a dungeon.")
                    end
                end
            )
        end
    end

    local new_seed = ffi.new("char[16]")

    if tonumber(self.seed) then
        ffi.copy(new_seed, self.seed, 16)
    end

    imgui.SameLine()
    imgui.InputText("Seed value", new_seed, 16)
    self.seed = ffi.string(new_seed)

    if imgui.Button("Map View") then
        if OpenProject.dungeon then
            OpenProject.dungeon:RenderGameView(GameRenderer)
        end
    end

    if not tonumber(self.seed) then
        self.seed = last_seed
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