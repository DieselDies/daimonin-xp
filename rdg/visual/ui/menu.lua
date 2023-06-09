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
            for _, v in pairs(love.filesystem.getDirectoryItems("saves")) do
                if imgui.MenuItem_Bool(v) then
                    OpenProject:Load("saves/" .. v)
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

        imgui.EndMenu()
    end
    imgui.EndMainMenuBar()
end