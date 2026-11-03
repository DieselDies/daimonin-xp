
require("dungeon")
require("room")
require("tools.delaunay")
local ffi = require("ffi")

local biome =
{
    shape = {shape = "rectangle"},
    corridor_width = {4, 4},
    corridor_style =
    {
        corridor_style = "monoaxial",
    },
    layout =
    {
        ["path_groups"] =
        {
            ["main_path"] =
            {
                ["separation_magnitude_x"] = {-1, -1},
                ["separation_magnitude_y"] = {-1, -1},
                ["monoaxial_separation"] = true,
                ["prefabs"] =
                {
                    [1] =
                    {
                        ["filename"] = "tests/conn_block_east",
                        ["generation_chance"] = 1,
                    },
                },
            },
        },
    },
}

local function execute_test(template, seed)
    local self = setmetatable({}, Dungeon)
    self.rooms = {}
    self.width = 400
    self.height = 400
    self.grid = Grid:Create(self.width, self.height)
    self.seed = tonumber(seed) or math.random(1, 1000000000)
    self.graph = require("luagraphs.data.graph").create(1)
    self.debug_points = {}
    self.debug_lines = {}

    print("Test seed: " .. tostring(self.seed))
    math.randomseed(self.seed)
    biome.corridor_style.minimize_corridor_length = template.minimize_corridor_length[0]

    local offset = {}

    for k, v in pairs(template.offset) do
        offset[k] = v[0]
    end

    local start_room = Room:Create(50, 50, biome, biome.layout)
    start_room.roomid = 1
    start_room.pos = Point(200, 200)
    start_room:Outline()
    start_room.biome.corridor_style.placement_offset = offset
    table.insert(self.rooms, start_room)

    local roomid = 2
    local room_offset = template.packed[0] and 34 or 50

    if template.shared_wall[0] then
        room_offset = room_offset - 1
    end

    for x = -1, 1 do
        for y = -1, 1 do
            if x ~= 0 or y ~= 0 then
                if (template.cardinal[0] and math.abs(x) ~= math.abs(y)) or
                    (not template.cardinal[0] and math.abs(x) == math.abs(y)) then

                    local room = Room:Create(20, 20, biome, biome.layout)
                    room:Outline()
                    --local room = Room:CreatePrefab("prefab/tests/conn_block_east", biome)
                    room.roomid = roomid
                    roomid = roomid + 1
                    room.pos = Point(215 + x * room_offset + x, 215 + y * room_offset + y)
                    room.biome.corridor_style.placement_offset = offset
                    table.insert(self.rooms, room)
                    self.graph:addEdge(start_room.roomid, room.roomid)
                end
            end
        end
    end

    self:PlaceRooms()
    self:FillFloors()

    for i = 2, #self.rooms do
        start_room:ConnectTo(self.rooms[i])
    end

    self.__index = self
    return self
end

return
{
    template =
    {
        order =
        {
            "name",
            "cardinal",
            "packed",
            "shared_wall",
            "minimize_corridor_length",
            "offset",
            "test",
        },
        name =
        {
            type = "string",
            tooltip = "The name of the test.",
        },
        cardinal =
        {
            type = "bool",
            tooltip = "If checked, rooms will be generated at cardinal angles rather than cardinal.",
        },
        packed =
        {
            type = "bool",
            tooltip = "If checked, rooms will be generated with no space between them.",
        },
        shared_wall =
        {
            type = "bool",
            tooltip = "Packs rooms closer together by 1px. This is only useful if 'packed' is also true, as rooms will share walls if both are true.",
        },
        minimize_corridor_length =
        {
            type = "bool",
            tooltip = "Minimize the length of corridors connecting two rooms. This only affects angled corridors, as direct-connected corridors are already at their shortest.",
        },
        offset =
        {
            type = "gaussian",
        },
        test =
        {
            type = "function",
            func = execute_test,
        },
    },
    definition =
    {
        name = "Monoaxial connection test",
        cardinal = true,
        packed = true,
        shared_wall = true,
        minimize_corridor_length = false,
        offset =
        {
            skew = 1,
            weight = 1,
            min = 1.0,
            max = 1.0,
        },
        test = {},
    },
}