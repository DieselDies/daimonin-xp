-- Make sure the shared library can be found through package.cpath before loading the module.
-- For example, if you put it in the LÖVE save directory, you could do something like this:
local lib_path = "./packages"
local extension = jit.os == "Windows" and "dll" or jit.os == "Linux" and "so" or jit.os == "OSX" and "dylib"
package.cpath = string.format("%s;%s/?.%s", package.cpath, lib_path, extension)

-- TODO: A different version of the cimgui libs are used for my
-- Asahi Linux arm64 setup, so eventually the cimgui lib should be selected
-- based on architecture and OS.
local imgui = require "cimgui" -- cimgui is the folder containing the Lua module (the "src" folder in the github repository)

Widgets = {}

function table.pack(...)
    return { n = select("#", ...), ... }
end

local print_old = print

-- Redirect print() to the imgui console
function print(...)
    local text = ""
    local arg = table.pack(...)
    if arg.n >= 1 then
        text = tostring(arg[1])
        for i=2,arg.n do
            text = text .. "\t" .. tostring(arg[i])
        end
    end
    Widgets["main console"]:Message(text)
    print_old(text)
end

local assert_old = assert

function assert(condition, message)
    if not condition then
        print(message)
    end

    return assert_old(condition, message)
end

local coroutine_resume_old = coroutine.resume

function coroutine.resume(...)
    local state, result = coroutine_resume_old(...)

    if not state then
        print("ERROR: " .. tostring(result))
    end

    return state, result
end

function love.load()
    imgui.love.Init()
    love.window.setMode(1920, 1080)
    love.window.setTitle("Dungeon Generator")
    love.graphics.setDefaultFilter("nearest", "nearest", 1)
end

function love.draw()
    love.graphics.setCanvas()
    love.graphics.setColor(255, 255, 255)

    for _, widget in pairs(Widgets) do
        if widget.open then
            widget:Draw()
        end
    end

    local demo_menu_open = Widgets["main menu"].demo_menu_open
    if demo_menu_open[0] then
        imgui.ShowDemoWindow(demo_menu_open)
    end

    imgui.Render()
    imgui.love.RenderDrawLists()
end

function love.update(dt)
    for _, task in pairs(AsyncTasks) do
        if coroutine.status(task) ~= "dead" then
            coroutine.resume(task)
        end
    end

    imgui.love.Update(dt)
    imgui.NewFrame()
end

function love.capture(name)
    love.graphics.captureScreenshot(name .. ".png")
end

function love.setProject(project)
    love.project = project
end

function love.setTemplate(template)
    love.template = template
end

function love.setSeed(seed)
    love.seed = seed
end

--------------------------------------------------
-- Love boilerplate overrides
--------------------------------------------------

love.mousemoved = function(x, y, ...)
    imgui.love.MouseMoved(x, y)
    if not imgui.love.GetWantCaptureMouse() then
        if love.mouse_start then
            love.mouse_start = {x = x, y = y}
        end
    end
end

love.mousepressed = function(x, y, button, ...)
    imgui.love.MousePressed(button)
    if not imgui.love.GetWantCaptureMouse() then
        love.mouse_start = {x = x, y = y}
    end
end

love.mousereleased = function(x, y, button, ...)
    imgui.love.MouseReleased(button)
    if not imgui.love.GetWantCaptureMouse() then
        love.mouse_start = nil
    end
end

love.wheelmoved = function(x, y)
    imgui.love.WheelMoved(x, y)
    if not imgui.love.GetWantCaptureMouse() then
        
    end
end

love.keypressed = function(key, ...)
    imgui.love.KeyPressed(key)
    if not imgui.love.GetWantCaptureKeyboard() then
        -- your code here 
    end
end

love.keyreleased = function(key, ...)
    imgui.love.KeyReleased(key)
    if not imgui.love.GetWantCaptureKeyboard() then
        -- your code here 
    end
end

love.textinput = function(t)
    imgui.love.TextInput(t)
    if not imgui.love.GetWantCaptureKeyboard() then
        -- your code here 
    end
end

love.quit = function()
    return imgui.love.Shutdown()
end

-- for gamepad support also add the following:

love.joystickadded = function(joystick)
    imgui.love.JoystickAdded(joystick)
    -- your code here 
end

love.joystickremoved = function(joystick)
    imgui.love.JoystickRemoved()
    -- your code here 
end

love.gamepadpressed = function(joystick, button)
    imgui.love.GamepadPressed(button)
    -- your code here 
end

love.gamepadreleased = function(joystick, button)
    imgui.love.GamepadReleased(button)
    -- your code here 
end

-- choose threshold for considering analog controllers active, defaults to 0 if unspecified
local threshold = 0.2 

love.gamepadaxis = function(joystick, axis, value)
    imgui.love.GamepadAxis(axis, value, threshold)
    -- your code here 
end