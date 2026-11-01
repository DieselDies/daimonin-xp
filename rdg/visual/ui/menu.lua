local imgui = require("cimgui")
local ffi = require("ffi")
local tooltip = require("visual.ui.tooltip")
require("visual.ui.save")
require("serializer.project")

MainMenu = 
{
    Settings =
    {
        SingleThreaded = 
        {
            text = "Single-threaded",
            tooltip = "If enabled, generation will occur on the same coroutine as the UI. This will freeze the GUI but is faster and provides additional diagnostic information.",
            type = "bool",
            data = ffi.new("bool[1]", false),
        },
        RenderFailures =
        {
            text = "Draw failed generations",
            tooltip = "If enabled, the renderer draw failed generations in addition to successful generations.",
            type = "bool",
            data = ffi.new("bool[1]", true),
        },
        GenerationAttempts =
        {
            text = "Generation attempts",
            tooltip = "How many attempts will be made to generate the dungeon before giving up.",
            type = "int",
            data = ffi.new("int[1]", 10),
        }
    }
}

MainMenu.__index = MainMenu

setmetatable(MainMenu,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function MainMenu.new()
    local self = setmetatable({}, MainMenu)
    self.__index = self
    self.filepicker = nil
    self.open = ffi.new("bool[1]", true)

    return self
end

function MainMenu:Draw()
    imgui.BeginMainMenuBar()
    if imgui.BeginMenu("File") then
        if imgui.MenuItem_Bool("New") then
            OpenProject:New()
        end

        if imgui.BeginMenu("Open") then
            for _, filename in pairs(love.filesystem.getDirectoryItems("saves")) do
                if filename ~= "_list.lua" and imgui.MenuItem_Bool(filename) then
                    DebugView("saves/" .. filename, nil, nil, "defs/dungeon")
                    --table.insert(Widgets, DebugView("saves/" .. filename, nil, nil, "defs/dungeon"))
                    --OpenProject:Load("saves/" .. filename)
                end
            end
            imgui.EndMenu()
        end

        if imgui.MenuItem_Bool("Save") then
            if not OpenProject.filename then
                Widgets["save"]:Show()
            else
                OpenProject:Save()
            end
        end

        if imgui.MenuItem_Bool("Export") then
            if not OpenProject.dungeon or not OpenProject.dungeon.completed then
                print("Cannot export a dungeon until a successful generation has been made!")
            else
                OpenProject.dungeon:Export("generated", 1)
                print("Exported dungeon to: generated/")
            end
        end

        imgui.EndMenu()
    end

    if imgui.BeginMenu("Settings") then
        for k, v in pairs(MainMenu.Settings) do
            tooltip(v, true)
            imgui.SameLine()

            if v.type == "bool" then
                if imgui.MenuItem_Bool(v.text, "", v.data[0], true) then
                    v.data[0] = not v.data[0]
                end
            elseif v.type == "int" then
                local value = ffi.new("char[16]", tostring(v.data[0]))
                imgui.InputText(v.text, value, 16)

                if tonumber(ffi.string(value)) then
                    v.data[0] = tonumber(ffi.string(value))
                end
            end
        end

        imgui.EndMenu()
    end

    if imgui.BeginMenu("Tests") then
        for _, filename in pairs(love.filesystem.getDirectoryItems("tests")) do
            if imgui.MenuItem_Bool(filename) then
                DebugView(nil, nil, "tests/" .. filename)
            end
        end
        imgui.EndMenu()
    end

    imgui.EndMainMenuBar()
end
