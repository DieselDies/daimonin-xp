--------------------------------------------------
-- This program can either be run via the Love game engine, which provides
-- graphics libraries which can be used to generate a visual representation
-- of dungeons for debugging purposes.
-- If 'love' is not defined, define a stub so that the love.* functions
-- can be defined without Love being present.
--------------------------------------------------

print(_VERSION)

local test_seed
local test_seed_mod
local dungeon_template
local project
local nrof_dungeons
local difficulty
local mappath
local dspath
local daemon

for n = 1, #arg do
    if not test_seed then
        _, _, test_seed, test_seed_mod = string.find(arg[n], "--seed=(%d+),?(%d*)")
        if test_seed_mod == "" then
            test_seed_mod = nil
        end
    end
    if not dungeon_template then
        _, _, dungeon_template = string.find(arg[n], "--template=(%g+)")
    end
    if not project then
        _, _, project = string.find(arg[n], "--project=(%w+)")
    end
    if not nrof_dungeons then
        _, _, nrof_dungeons = string.find(arg[n], "--nrof=(%d+)")
        if nrof_dungeons ~= nil then
            nrof_dungeons = tonumber(nrof_dungeons)
        end
    end
    if not difficulty then
        _, _, difficulty = string.find(arg[n], "--difficulty=(%d+)")
        if difficulty ~= nil then
            difficulty = tonumber(difficulty)
        end
    end
    if not mappath then
        _, _, mappath = string.find(arg[n], "--mappath=(%S+)")
    end
    if not dspath then
        _, _, dspath = string.find(arg[n], "--dspath=(%S+)")
    end
    if not daemon then
        daemon = string.find(arg[n], "--daemon")
        if daemon ~= nil then
            daemon = true
        end
    end
end

difficulty = difficulty or 1
nrof_dungeons = nrof_dungeons or 1
mappath = mappath or "output"
dspath = dspath or "."
require("tools.mkdir")(dspath)

if not daemon then
    assert(dungeon_template, "Dungeon template must be defined!")
end

assert(project, "Project folder must be defined!")

require("tools.table_getrandom")
require("54compat")
require("dungeon")

function CreateDungeon(seed, template, difficulty)
    local dungeon
    local complete = false
    local seedmod = test_seed_mod or 0

    if seed == nil then
        seed = os.time()
    end

    while complete == false do
        dungeon = Dungeon:Create(template, seed, os.clock() * 1000000, difficulty)
        dungeon.template_name = template
        dungeon:GenerateRooms()
        dungeon:SeparateRooms()
        dungeon:FillAndCompact()
        dungeon:GenerateExtraNodes()
        dungeon:GeneratePaths()
        dungeon:SelectEndpoints()
        
        local rooms = dungeon:SelectPrefabRooms(project)
        complete = dungeon:SubstitutePrefabRooms(rooms)

        if test_seed ~= nil and not complete then
            print("Dungeon generation failed: Incompatible prefab rooms")
            return nil
        end

        if not complete then
            if seedmod == 50 then
                print("Dungeon generation failed: Too many attempts for this seed")
                return nil
            end

            seedmod = seedmod + 1
        else
            dungeon:ProcessCorridors()
            dungeon:GenerateCorridors()
            dungeon:Decorate()
            dungeon:PopulateMobs()
            complete = dungeon:PostProcess()

            if complete then
                dungeon:AddBoss()
                return dungeon
            else
                if test_seed ~= nil then
                    print("Dungeon generation failed: Disconnected nodes")
                    return nil
                end

                seedmod = seedmod + 1
            end
        end
    end
    return dungeon
end

if daemon then
    require("daemon")
    DaemonLoop(dspath, mappath, project)
else
    local dungeon
    require("exports." .. project .. ".dungeon")

    if love == nil then
        for i = 1, nrof_dungeons do
            dungeon = CreateDungeon(test_seed, dungeon_template, difficulty)
            dungeon:Export(mappath)
            dungeon:UpdateDungeonList(dspath)
        end
    else
        dungeon = CreateDungeon(test_seed, dungeon_template, difficulty)
    end

    if dungeon == nil then
        return
    end

    if love ~= nil then
        require("visual.dungeon")
        require("loveengine")
        love.setDungeon(dungeon)
        love.setTemplate(dungeon_template)
        love.setProject(project)
        love.setSeed(test_seed)
        love.capture(dungeon.seed1 .. "_" .. dungeon.seed2 .. ".png")
    end
end