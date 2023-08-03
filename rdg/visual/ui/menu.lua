local imgui = require("cimgui")
local ffi = require("ffi")
require("visual.ui.save")
require("serializer.project")

MainMenu = {}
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
                    OpenProject:Load("saves/" .. filename)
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
            if not OpenProject.dungeon or not dungeon.completed then
                print("Cannot export a dungeon until a successful generation has been made!")
            else
                OpenProject.dungeon:Export("generated", 1)
                print("Exported dungeon to: generated/")
            end
        end

        imgui.EndMenu()
    end
    imgui.EndMainMenuBar()
end
