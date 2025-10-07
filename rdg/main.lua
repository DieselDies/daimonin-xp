--------------------------------------------------
-- This program can be run in three modes:
-- * Via the Love2D game engine, which facilitates visual editing of dungeon parameters
-- * Via a terminal to generate a single dungeon
-- * Via a terminal with the --daemon switch, which will read/write a DataStore which 
--      continually generates dungeons as needed based on how many the DataStore says
--      are still unused.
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
    print("Initializing GUI...")

    require("tools.table_ext")
    require("54compat")
    require("dungeon")
    require("visual.dungeon")
    require("loveengine")
    require("visual.ui.console")
    require("visual.ui.quickbar")
    require("visual.ui.menu")
    require("visual.ui.save")
    require("visual.ui.debugview")
    require("visual.ui.mapview")
    require("serializer.project")
    require("exports." .. format .. ".renderer")

    AsyncTasks = {}
    OpenProject = Project()
    OpenProject:Load("saves/2biome.lua")

    local console = Console("Console", 0, -1, nil, 200)
    Widgets["main console"] = console
    Widgets["quickbar"] = Quickbar(600, 20)
    Widgets["main menu"] = MainMenu()
    Widgets["save"] = SaveDialog()
    Widgets["debug view"] = DebugView()
    Widgets["map view"] = MapView(MapRenderer())
end

require("arch_parser")
require("tools.table_ext")
require("54compat")
require("dungeon")

print("Loading archetypes...")
Archetypes = parse_archetypes(archpath)
print("Loading AutoJoin definitions...")
LoadAutojoin(autojoinpath)

print("Loading image data...")
if love then
    Images = LoadImageData()
end

function YieldIfVisual()
    if love ~= nil then
        coroutine.yield()
    end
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
                    dungeon = Dungeon.Create(test_seed, def, difficulty)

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