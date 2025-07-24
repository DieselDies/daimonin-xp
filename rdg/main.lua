--------------------------------------------------
-- This program can either be run via the Love game engine, which provides
-- graphics libraries which can be used to generate a visual representation
-- of dungeons for debugging purposes.
--------------------------------------------------

print(_VERSION)

local test_seed
local dungeon_template
local nrof_dungeons
local difficulty
local mappath
local dspath
local archpath
local autojoinpath
local daemon

for n = 1, #arg do
    if not test_seed then
        _, _, test_seed = string.find(arg[n], "--seed=(%d+)")
    end
    if not dungeon_template then
        _, _, dungeon_template = string.find(arg[n], "--template=(%g+)")
    end
    if not format then
        _, _, format = string.find(arg[n], "--format=(%w+)")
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
    if not archpath then
        _, _, archpath = string.find(arg[n], "--archpath=(%S+)")
    end
    if not autojoinpath then
        _, _, autojoinpath = string.find(arg[n], "--autojoinpath=(%S+)")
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
archpath = archpath or "../arch/archetypes"
autojoinpath = autojoinpath or "../arch/dev/editor/conf/autojoin.txt"
format = format or "daimonin"
require("tools.mkdir")(dspath)
require("tools.prng")
math.randomseed(os.time())

if not love and not daemon and not dungeon_template then
    assert(dungeon_template, "Dungeon template must be defined!")
end

if love ~= nil then
    require("tools.table_ext")
    require("54compat")
    require("dungeon")
    require("visual.dungeon")
    require("loveengine")
    require("visual.ui.console")
    require("visual.ui.quickbar")
    require("visual.ui.menu")
    require("visual.ui.save")
    require("serializer.project")
    require("exports." .. format .. ".renderer")

    AsyncTasks = {}
    OpenProject = Project()

    local console = Console("Console", 0, -1, nil, 200)
    Widgets["main console"] = console
    Widgets["quickbar"] = Quickbar(600, 20)
    Widgets["main menu"] = MainMenu()
    Widgets["save"] = SaveDialog()
    GameRenderer = MapRenderer()
end

require("arch_parser")
require("tools.table_ext")
require("54compat")
require("dungeon")

Archetypes = parse_archetypes(archpath)
LoadAutojoin(autojoinpath)

if love then
    Images = LoadImageData()
end

function YieldIfVisual()
    if love ~= nil then
        coroutine.yield()
    end
end

function CreateDungeon(input_seed, template, template_name)
    local generated_seed = math.random(1, 1000000000)
    local seed = input_seed and input_seed or generated_seed
    local dungeon

    dungeon = Dungeon:Create(template, seed, difficulty)
    dungeon.template_name = template_name
    --dungeon:LoadFeatures()
    dungeon:GenerateRooms()

    if not dungeon:SeparateRooms() then
        print("Dungeon generation failed: Room separation failed.")
        return dungeon
    end

    dungeon:PopulateNodes()
    dungeon:GeneratePaths()
    dungeon:SelectEndpoints()
    dungeon:AddBiomes()
    dungeon:OutlineRooms()

    local rooms = dungeon:SelectPrefabRooms(format)

    if rooms == nil then
        print("Dungeon generation failed: Required prefab room missing.")
        return dungeon
    end

    if not dungeon:SubstitutePrefabRooms(rooms) then
        print("Dungeon generation failed: Incompatible prefab room size")
        return dungeon
    end

    dungeon:FillFloors()

    if not dungeon:ConnectRooms() then
        print("Dungeon generation failed: Room connection failed.")
        return dungeon
    end

    dungeon:TransitionBiomes()
    dungeon:Decorate()

    if not dungeon:AddFeatures() then
        print("Dungeon generation failed: Feature addition failed.")
        return dungeon
    end

    dungeon:PopulateMobs()

    if not dungeon:VerifyPaths() then
        print("Dungeon generation failed: Failed A* validation.")
        return dungeon
    end

    dungeon.completed = true
    return dungeon
end

if love == nil then
    if daemon then
        require("daemon")
        DaemonLoop(dspath, mappath, format)
    else
        local dungeon = nil

        if love == nil then
            for i = 1, nrof_dungeons do
                while dungeon == nil or not dungeon.completed do
                    local def = require("saves." .. dungeon_template)
                    require("exports." .. format .. ".dungeon")
                    dungeon = CreateDungeon(test_seed, def, difficulty)

                    if test_seed then
                        break
                    end
                end

                dungeon:Export(mappath, difficulty)
                dungeon:UpdateDungeonList(dspath)
                dungeon = nil
            end
        end
    end
end