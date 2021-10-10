
local generation_time

function love.load()
    love.window.setMode(RDG.RESOLUTION_W, RDG.RESOLUTION_H)
    generation_time = os.time()
end

function love.update()
    if love.seed == nil and os.difftime(os.time(), generation_time) >= 1 then
        generation_time = os.time()
        love.dungeon = CreateDungeon(love.seed, love.template, 1)
    end
end

function love.draw()
    love.graphics.print(love.mouse.getX() .. ", " .. love.mouse.getY(), 3, 3)
    for nr, room in ipairs(love.dungeon.rooms) do
        if room:ContainsPoint(love.mouse.getX(), love.mouse.getY()) then
            love.graphics.print("ROOM: " .. nr, 3, 16)
        end
    end
    dungeon:Draw({"grid", "finalgraph"})
    love.capture(dungeon.seed1 .. "_" .. dungeon.seed2 .. ".png")
end

function love.capture(name)
    love.graphics.captureScreenshot(name .. ".png")
end

function love.setDungeon(dungeon)
    love.dungeon = dungeon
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