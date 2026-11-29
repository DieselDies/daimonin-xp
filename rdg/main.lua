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
local unit_test
local dungeon_template
--local format -- TODO: Make an importer file/class to handle requiring format-specific files
local nrof_dungeons
local difficulty
local mappath
local dspath
local archpath
local imagepath
local imagedatapath
local autojoinpath
local daemon

for n = 1, #arg do
    if not test_seed then
        _, _, test_seed = string.find(arg[n], "--seed=(%d+)")
    end
    if not unit_test then
        _, _, unit_test = string.find(arg[n], "--test=(%g+)")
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
    if not imagepath then
        _, _, imagepath = string.find(arg[n], "--imagepath=(%S+)")
    end
    if not imagedatapath then
        _, _, imagedatapath = string.find(arg[n], "--imagedatapath=(%S+)")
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
imagepath = imagepath or "arch"
imagedatapath = imagedatapath or "../arch/facetree"
autojoinpath = autojoinpath or "../arch/dev/editor/conf/autojoin.txt"
format = format or "daimonin"

require("tools.mkdir")(dspath)
require("tools.prng")

if not love and not daemon and not dungeon_template then
    assert(dungeon_template, "Dungeon template must be defined!")
end

require("gamedata")
require("tools.table_ext")
require("54compat")
require("dungeon")

Game = GameData(archpath, imagepath, imagedatapath, autojoinpath)

if love ~= nil then
    print("Initializing GUI...")

    require("visual.dungeon")
    require("loveengine")
    require("visual.ui.console")
    require("visual.ui.menu")
    require("visual.ui.save")
    require("visual.ui.projectview")
    require("visual.ui.mapview")
    require("serializer.project")
    require("exports." .. format .. ".renderer")

    AsyncTasks = {}
    OpenProject = Project()

    Widgets["main console"] = Console("Console", 0, -1, nil, 200)
    Widgets["main menu"] = MainMenu()

    if dungeon_template then
        table.insert(AsyncTasks, coroutine.create(function()
            ProjectView(Project(dungeon_template), nil, test_seed)
        end))
    end

    if unit_test then
        table.insert(AsyncTasks, coroutine.create(function()
            ProjectView(nil, "tests/" .. unit_test, test_seed)
        end))
    end
end

function YieldIfVisual()
    if love ~= nil then
        coroutine.yield()
    end
end

DebugPoints = {}
DebugLines = {}

function AddDebugPoint(pt)
    if love then
        table.insert(DebugPoints, pt)
    end
end

function AddDebugLine(pt1, pt2)
    if love then
        table.insert(DebugLines, {pt1, pt2})
    end
end

function AddDebugRect(pt1, pt2, pt3, pt4)
    if love then
        if type(pt2) == "number" and type(pt3) == "number" then
            local top_left = Point(pt1.x, pt1.y)
            local top_right = Point(pt1.x + pt2, pt1.y)
            local bottom_right = Point(pt1.x + pt2, pt1.y + pt3)
            local bottom_left = Point(pt1.x, pt1.y + pt3)

            table.insert(DebugLines, {top_left, top_right})
            table.insert(DebugLines, {top_right, bottom_right})
            table.insert(DebugLines, {bottom_right, bottom_left})
            table.insert(DebugLines, {bottom_left, top_left})
        elseif pt2 == nil then
            table.insert(DebugLines, {pt1[1], pt1[2]})
            table.insert(DebugLines, {pt1[2], pt1[3]})
            table.insert(DebugLines, {pt1[3], pt1[4]})
            table.insert(DebugLines, {pt1[4], pt1[1]})
        else
            table.insert(DebugLines, {pt1, pt2})
            table.insert(DebugLines, {pt2, pt3})
            table.insert(DebugLines, {pt3, pt4})
            table.insert(DebugLines, {pt4, pt1})
        end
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