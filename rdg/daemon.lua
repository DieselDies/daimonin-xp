require("tools.data_store")
require("conf")

local function daemon_setup(dspath)
    local templates = require("saves._list")

    local ds = DataStore("dungeon_list", nil, dspath)
    local list = ds:Get("dungeons")

    if list == nil then
        list = {}
    end

    for _, file in ipairs(templates) do
        if list[file] == nil then
            list[file] = {}
        end

        for diff = 1, RDG.BASE_DIFFICULTIES do
            if list[file][diff] == nil then
                list[file][diff] = {}
            end
        end
    end

    ds:Set("dungeons", list)
    DataStore.Save("dungeon_list", true)
end

local function check_available_dungeons(dspath)
    local ds = DataStore("dungeon_list", nil, dspath)

    local list = ds:Get("dungeons")
    DataStore.Close("dungeon_list")
    local need = {}

    for name, v in pairs(list) do
        for difficulty, v2 in pairs(v) do
            if type(v2) == "table" then
                local num_available = 0

                for seed, v3 in pairs(v2) do
                    num_available = num_available + 1
                end

                if num_available < 5 then
                    if need[name] == nil then
                        need[name] = {}
                    end

                    need[name][difficulty] = 5 - num_available
                end
            end
        end
    end

    return need
end

function DaemonLoop(dspath, mappath, project)
    daemon_setup(dspath)

    while true do
        local needed = check_available_dungeons(dspath)

        for name, v in pairs(needed) do
            for diff in pairs(v) do
                local def = require("saves." .. name)
                local dungeon = CreateDungeon(nil, def, name)

                if dungeon ~= nil and dungeon.completed then
                    require("exports." .. project .. ".dungeon")
                    dungeon:Export(mappath, diff)
                    dungeon:UpdateDungeonList(dspath, diff)
                end
            end
        end

        os.execute(package.config:sub(1,1) == "/" and "sleep 5" or "timeout 5")
    end
end