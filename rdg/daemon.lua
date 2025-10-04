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
        if type(v) == "table" then
            local num_available = 0

            for _ in pairs(v) do
                num_available = num_available + 1
            end

            if num_available <= 5 then
                if need[name] == nil then
                    need[name] = {}
                end

                need[name] = 5 - num_available
            end
        end
    end

    return need
end

function DaemonLoop(dspath, mappath, project)
    daemon_setup(dspath)

    while true do
        local needed = check_available_dungeons(dspath)
        local needed_count = 0

        for name, v in pairs(needed) do
            needed_count = needed_count + 1
            local def = require("saves." .. name)
            local dungeon = Dungeon.Create(nil, def, name)

            if dungeon ~= nil and dungeon.completed then
                require("exports." .. project .. ".dungeon")
                dungeon:Export(mappath)
                dungeon:UpdateDungeonList(dspath)
            end
        end

        if needed_count == 0 then
            os.execute(package.config:sub(1,1) == "/" and "sleep 5" or "timeout 5")
        end
    end
end