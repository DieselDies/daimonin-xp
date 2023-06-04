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
        _, _, test_seed = string.find(arg[n], "--seed=(%d+)")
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

require("arch_parser")
require("tools.table_getrandom")
require("54compat")
require("dungeon")

Archetypes = parse_archetypes("../arch/archetypes")

function YieldIfVisual()
    if love ~= nil then
        coroutine.yield()
    end
end

function CreateDungeon(seed, template, difficulty)
    local dungeon
    local complete = false
    local seedmod = test_seed_mod or 0

    if seed == nil then
        seed = os.time()
    end

    while complete == false do
        dungeon = Dungeon:Create(template, seed, difficulty)
        dungeon.template_name = template
        dungeon:GenerateRooms()
        dungeon:SeparateRooms()
        dungeon:PopulateNodes()
        dungeon:GeneratePaths()
        dungeon:SelectEndpoints()
        dungeon:AddBiomes()
        dungeon:OutlineRooms()
        
        local rooms = dungeon:SelectPrefabRooms(project)

        if rooms == nil then
            print("Dungeon generation failed: Required prefab room missing.")
            return nil
        end
        
        complete = dungeon:SubstitutePrefabRooms(rooms)

        if not complete then
            print("Dungeon generation failed: Incompatible prefab room size")
            return nil
        end

        complete = dungeon:ProcessCorridors()

        if not complete then
            print("Dungeon generation failed: Corridor calculations failed.")
            return nil
        end

        dungeon:OpenCorridors()
        dungeon:GenerateCorridors()
        dungeon:FillFloors()
        dungeon:TransitionBiomes()
        dungeon:Decorate()
        dungeon:PopulateMobs()
        complete = dungeon:VerifyPaths()

        if not complete then
            print("Dungeon generation failed: Failed A* validation.")
            return nil
        end
    end

    return dungeon
end

function dump(o)
    local ffi = require("ffi")
    if type(o) == 'table' then
       local s = '{ '
       for k,v in pairs(o) do
          if type(k) ~= 'number' then k = '"'..k..'"' end
          if type(v) == "cdata" then
            if string.find(tostring(v), "<char %[%d*%]>") ~= nil then
                s = s .. '[' .. k .. '] = "' .. ffi.string(v) .. '",'
            else
                s = s .. '[' .. k .. '] = ' .. v[0] .. ','
            end
          else
            s = s .. '['..k..'] = ' .. dump(v) .. ','
          end

       end
       return s .. '} '
    else
       return tostring(o)
    end
 end

local function wait_for_dungeon()
    local d = nil
    local last_attempt = 0
    local now

    print(dump(Widgets["quickbar"].template))

    while not d do
        now = os.time()

        -- Only attempt generation if it has been >1 second since last attempt
        if now - last_attempt >= 1 then
            d = CreateDungeon(os.time(), dungeon_template, 1)
        end

        -- Try again next update
        if not d then
            last_attempt = os.time()
            coroutine.yield()
        end
    end

    Widgets["main console"]:Message("Success.")

    love.setDungeon(d)
end

if love ~= nil then
    require("visual.dungeon")
    require("loveengine")
    require("visual.ui.console")
    require("visual.ui.quickbar")
    require("visual.ui.mob_creator")

    AsyncTasks = {}

    local console = Console("Debugging", 0, -1, nil, 200)
    Widgets["main console"] = console
    Widgets["quickbar"] = Quickbar(1000, 20)
    Widgets["mob creator"] = MobCreator(1000, 20)

    Widgets["quickbar"]:AddButton("Generate", wait_for_dungeon, true)

else
    if daemon then
        require("daemon")
        DaemonLoop(dspath, mappath, project)
    else
        local dungeon = nil
        require("exports." .. project .. ".dungeon")

        if love == nil then
            for i = 1, nrof_dungeons do
                while dungeon == nil do
                    dungeon = CreateDungeon(test_seed, dungeon_template, difficulty)
                end

                dungeon:Export(mappath)
                dungeon:UpdateDungeonList(dspath)
                dungeon = nil
            end
        end
    end
end