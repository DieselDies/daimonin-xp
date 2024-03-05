local ds = DataStore("random_dungeons")
local msg = ""

local function get_dungeons()
    local dds = DataStore("dungeon_list")
    local list = dds:Get("dungeons")
    DataStore.Close("dungeon_list")

    return list
end

for dungeon in pairs(get_dungeons()) do
    local leaders = ds:Get(dungeon)

    msg = msg .. "Dungeon: " .. dungeon .. "\n================\n"

    if leaders then
        for pos, leader in ipairs(leaders) do
            msg = msg .. pos .. ". " .. leader.name .. " - " .. leader.tier .. "\n"
        end
    end
end

event.me.message = msg