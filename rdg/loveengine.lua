
require("tools.deepcopy")

local run_time
local framebuffer

function love.load()
    love.window.setMode(RDG.RESOLUTION_W, RDG.RESOLUTION_H)
    run_time = 0
    framebuffer = love.graphics.newCanvas(RDG.RESOLUTION_W, RDG.RESOLUTION_H)
end

function love.update(delta)
    if love.seed == nil then
        run_time = run_time + delta

        if run_time >= 1 then
            run_time = 0
            love.dungeon = CreateDungeon(os.time(), love.template, 1)
        end
    else
        love.dungeon = CreateDungeon(love.seed, love.template, 1)
    end

    if love.dungeon ~= nil then
        love.graphics.setCanvas(framebuffer)
        love.graphics.clear(0, 0, 0)
        love.dungeon:Draw({"grid"})
        love.graphics.setCanvas()
    end
end

function love.draw()
    love.graphics.setColor(255, 255, 255)
    love.graphics.draw(framebuffer, 0, 0)
    love.graphics.print(love.mouse.getX() .. ", " .. love.mouse.getY(), 3, 3)

    if love.dungeon ~= nil then
        love.capture(love.dungeon.seed .. ".png")
    end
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