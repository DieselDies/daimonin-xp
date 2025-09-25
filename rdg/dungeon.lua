require("room")
require("grid")
require("conf")
require("feature")
require("54compat")
local delaunay = require("tools.delaunay")
local astar = require("tools.astar")
local vary = require("tools.vary")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Dungeon = {}
Dungeon.__index = Dungeon
setmetatable(Dungeon, 
{
    __call = function(d, ...)
        return d.new(...)
    end,
})

--------------------------------------------------
-- Internal functions
--------------------------------------------------

local function angle_from_points(p1, p2, x, y)
    local theta1 = math.atan2(p1.y - y, p1.x - x)
    local theta2 = math.atan2(p2.y - y, p2.x - x)
    local dtheta = theta2 - theta1

    while dtheta > math.pi do
        dtheta = dtheta - 2 * math.pi
    end

    while dtheta < -math.pi do
        dtheta = dtheta + 2 * math.pi
    end

    return dtheta;
end

local function place_feature_in_biome(features, rooms, exclude)
    local room = nil
    local feature = features

    while not room do
        room = rooms[math.random(1, #rooms)]

        if room == exclude then
            if #rooms == 1 then
                return false
            end

            room = nil
        end
    end

    if not room.prefab then
        for _ = 1, 50 do
            local x = math.random(room.width - feature.grid.width)
            local y = math.random(room.height - feature.grid.height)
            local success = feature:CheckPlacement(room, room.pos.x, room.pos.y, x, y)

            if success and feature.child and next(feature.child) ~= nil then
                success = place_feature_in_biome(feature.child, rooms, room)
            end

            if success then
                feature:ExecutePlacement(room, room.pos.x, room.pos.y, x, y)
                return true
            end
        end
    end

    return false
end

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Dungeon.Create(input_seed, template, template_name)
    local generated_seed = math.random(1, 1000000000)
    local seed = input_seed and input_seed or generated_seed
    local dungeon = Dungeon(template, seed, difficulty)
    dungeon.template_name = template_name
    dungeon:LoadFeatures()


    if not dungeon:GenerateRooms() then
        print("Dungeon generation failed: Could not generate rooms.")
        return dungeon
    end

    if not dungeon:AlignToOrigin() then
        print("Dungeon generation failed: Attempted to generate a dungeon larger than maximum dimensions.")
        return dungeon
    end

    dungeon:SelectEndpoints()
    dungeon:OutlineRooms()

    local rooms = dungeon:SelectPrefabRooms(format)

    if rooms == nil then
        print("Dungeon generation failed: Required prefab room missing.")
        return dungeon
    end

    -- if not dungeon:SubstitutePrefabRooms(rooms) then
    --     print("Dungeon generation failed: Incompatible prefab room size")
    --     return dungeon
    -- end

    dungeon:FillBiomes()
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

-- Initializes a dungeon and configures the metatable as a class
function Dungeon.new(template, seed)
    assert(seed, "Seed must be specified to generate dungeon.")
    assert(template, "Dungeon template has not been configured.")

    local self = setmetatable(template, Dungeon)
    self.rooms = {}
    self.corridors = {}
    self.grid = Grid:Create(self.width, self.height)
    self.seed = seed
    self.fakerooms = {}
    self.prefab_rooms = {}
    self.triangles = {}
    self.mst = {}
    self.bfs_graph = nil
    self.nodes = {}
    self.start_room = nil
    self.end_room = nil
    self.features = {}
    self.path = {}
    self.completed = false

    print("SEED DUNGEON: " .. self.seed)
    math.randomseed(self.seed)

    self.__index = self
    return self
end

function Dungeon:LoadFeatures()
    for bnum, biome in pairs(self.biomes) do
        if biome.features then
            for definition, odds in pairs(biome.features) do
                local feature = Feature(definition, odds)

                if feature and feature.child and next(feature.child) ~= nil then
                    feature.child = Feature(table.getweighted(feature.child))

                    if feature.child == nil then
                        feature = nil
                    end
                end

                if feature then
                    if not self.features[bnum] then
                        self.features[bnum] = {}
                    end

                    table.insert(self.features[bnum], feature)
                end
            end
        end

        -- Enforce a deterministic order for feature placement. This is required
        -- because they do not have a defined order in the template.
        if self.features[bnum] then
            table.sort(self.features[bnum], function(a, b)
                return a.file_path < b.file_path end)
        end
    end
end

local function monoaxial(parent, dist)
    local center = parent:GetCenter()
    local dir = math.random(1, 4)
    
    if dir == 1 then
        if math.random() < 0.5 then
            dir = math.random(7 * math.pi / 4, 2 * math.pi)
        else
            dir = math.random(0, math.pi / 4)
        end
    elseif dir == 2 then
        dir = math.random(math.pi / 4, 3 * math.pi / 4)
    elseif dir == 3 then
        dir = math.random(3 * math.pi / 4, 5 * math.pi / 4)
    else
        dir = math.random(5 * math.pi / 4, 7 * math.pi / 4)
    end

    dist = table.getrange(dist)

    return math.floor(parent.pos.x + dist * math.cos(dir)), math.floor(parent.pos.y + dist * math.sin(dir))
end

function Dungeon:GenerateRooms()
    local length = table.getrange(self.length)
    local bid = 1
    local biome = self.biomes[bid]
    local biome_length = length / #self.biomes
    local biome_boundaries = {}

    for i = 1, #self.biomes - 1 do
        -- TODO: add more variance here
        table.insert(biome_boundaries, math.floor(i * biome_length + math.random(0.5, 1)))
    end

    local current_node = 0
    self.mst_graph = require("luagraphs.data.graph").create(1)
    local travel_direction = math.random() * 2 * math.pi

    while true do
        current_node = current_node + 1

        if bid <= #biome_boundaries and current_node == biome_boundaries[bid] + 1 then
            bid = bid + 1
            biome = self.biomes[bid]
        end

        local layout = require("layouts." .. biome.layout.layout)({travel_direction = travel_direction})
        local room = nil
        local attempts = 0

        while not room and attempts < 50 do
            room = layout:NextRoom(self.grid, self.rooms, current_node - 1, biome)
            travel_direction = layout.travel_direction
            attempts = attempts + 1
        end

        if not room then
            return false
        end

        table.insert(self.rooms, room)

        if room.roomid > 1 then
            self.mst_graph:addEdge(current_node - 1, room.roomid)
        end

        if current_node == length then
            break
        end
    end

    return true
end

function Dungeon:AlignToOrigin()
    local lowest_x = 1
    local lowest_y = 1

    for _, room in ipairs(self.rooms) do
        if room.pos.x < lowest_x then
            lowest_x = room.pos.x
        end
        if room.pos.y < lowest_y then
            lowest_y = room.pos.y
        end
    end

    for _, room in ipairs(self.rooms) do
        room:Shift(-lowest_x + 1, -lowest_y + 1)
    end

    for _, room in ipairs(self.rooms) do
        if room.pos.x + room.width >= self.width then
            return false
        elseif room.pos.y + room.height >= self.height then
            return false
        end
    end

    return true
end

-- Generates walls for each room.
function Dungeon:OutlineRooms()
    for _, room in ipairs(self.rooms) do
        room:Outline()
    end
end

-- Sets the biome of each tile within each room to the room's biome.
function Dungeon:FillBiomes()
    for _, room in ipairs(self.rooms) do
        room:FillBiome()
    end
end

-- Performs a breadth-first search twice:
-- The first time is from an arbitrary node to find the furthest node from it.
-- The second finds the furthest node from the return of the first search.
-- This calculates the 2 nodes furthest from each other (connection-wise, not tile-wise).
-- These 2 nodes are the start and end nodes for this dungeon.
function Dungeon:SelectEndpoints()
    local edges = self.mst_graph:edges()
    self.bfs_graph = require("luagraphs.data.graph").create(#self.rooms)
    for i = 0, edges:size() - 1 do
        self.bfs_graph:addEdge(edges:get(i):from(), edges:get(i):to())
    end

    local bfs = require("luagraphs.search.BreadthFirstSearch").create()
    bfs:run(self.bfs_graph, 1)

    local longest_size = 0
    local furthest_node = nil

    for i = 1, #self.rooms do
        local path = bfs:getPathTo(i)

        if path:size() > longest_size then
            longest_path = path
            longest_size = path:size()
            furthest_node = i
        end
    end

    bfs:run(self.bfs_graph, furthest_node)
    self.rooms[furthest_node].start_node = true
    self.start_room = self.rooms[furthest_node]

    longest_size = 0
    for i = 1, #self.rooms do
        local path = bfs:getPathTo(i)

        if path:size() > longest_size then
            longest_path = path
            longest_size = path:size()
            furthest_node = i
        end
    end

    self.rooms[furthest_node].end_node = true
    self.end_room = self.rooms[furthest_node]
end

-- Returns the prefab room data for prefabs to be added to this dungeon
function Dungeon:SelectPrefabRooms(import)
    local rooms = {}

    for id, biome in pairs(self.biomes) do
        if biome.prefabs and #biome.prefabs > 0 then
            if type(biome.prefabs) ~= "table" then
                print("Invalid prefab list for biome: " .. id)
            else
                local selected = table.getset(biome.prefabs)
                for _, room in pairs(selected) do
                    table.insert(rooms, {room, id})
                end
            end
        end
    end

    require("imports." .. import .. ".room")

    local loaded = {}
    loaded.nrof = 0
    for i = 1, #rooms do
        if loaded[rooms[i][2]] == nil then
            loaded[rooms[i][2]] = {}
        end

        table.insert(loaded[rooms[i][2]], Room:CreatePrefab("prefab/" .. rooms[i][1]))
        loaded.nrof = loaded.nrof + 1
    end

    if self.end_room.biome.boss_room_templates == nil then
        print("Dungeon without boss room.")
        return nil
    end

    local bossroom = table.getweighted(self.end_room.biome.boss_room_templates)

    if bossroom ~= nil then
        loaded["boss"] = Room:CreatePrefab("prefab/" .. bossroom)
    else
        print("Dungeon without boss room.")
        return nil
    end

    return loaded
end

function Dungeon:SubstitutePrefabRooms(rooms)
    self.final_graph = require("luagraphs.data.graph").create(0)

    for biome, candidates in pairs(rooms) do
        if biome == "boss" then
            local success = self.rooms[self.end_room.roomid]:ReplaceWith(candidates)

            if not success then
                print("Attempted to replace room with too-large prefab.")
                return false
            end
        else
            for i = 1, #self.rooms do
                -- if i ~= self.end_room.roomid and self.rooms[i].biome == biome then
                --     for _, prefab in pairs(candidates) do
                --         local compatible = prefab:CheckCompatibleNeighbors(i,
                --             self.mst_graph:adj(i), self.rooms[i].pos, self.rooms)

                --         if compatible and not prefab.substituted then
                --             prefab.substituted = true
                --             if not self.rooms[i]:ReplaceWith(prefab) then
                --                 print("Attempted to replace room with too-large prefab.")
                --                 return false
                --             end
                --         end
                --     end
                -- end
            end
        end
    end

    return true
end

function Dungeon:TransitionBiomes()
    for _, corr in pairs(self.corridors) do
        local room1 = corr.room1
        local room2 = corr.room2
        local line1 = corr.connections[1]
        local line2 = corr.connections[2]

        local min_x = math.min(line1.p1.x, line1.p2.x, line2.p1.x, line2.p2.x)
        local min_y = math.min(line1.p1.y, line1.p2.y, line2.p1.y, line2.p2.y)
        local max_x = math.max(line1.p1.x, line1.p2.x, line2.p1.x, line2.p2.x)
        local max_y = math.max(line1.p1.y, line1.p2.y, line2.p1.y, line2.p2.y)

        for x = min_x, max_x do
            for y = min_y, max_y do
                local sum = angle_from_points(line1.p1, line1.p2, x, y)
                sum = sum + angle_from_points(line1.p2, line2.p2, x, y)
                sum = sum + angle_from_points(line2.p2, line2.p1, x, y)
                sum = sum + angle_from_points(line2.p1, line1.p1, x, y)

                if math.abs(sum) >= math.pi then
                    local tile = self.grid:GetTile(x, y)
                    local pt = delaunay.Point(x, y)
                    local dist1 = delaunay.Edge(line1.p1, pt)
                    local dist2 = delaunay.Edge(line2.p1, pt)
                    local dist_avg = (dist1:length() + dist2:length()) / 2
                    local corr_len = (line1:length() + line2:length()) / 2

                    if dist_avg >= 0.5 * corr_len then
                        tile:SetBiome(room2.biome)
                    else
                        tile:SetBiome(room1.biome)
                    end
                end
            end
        end
    end
end

function Dungeon:ConnectRooms()
    for _, branch in pairs(self.mst_graph:edges():enumerate()) do
        local room1 = self.rooms[branch:from()]
        local room2 = self.rooms[branch:to()]
        local walls_removed = room1:ConnectTo(room2)

        if not walls_removed or #walls_removed < 1 then
            return false
        end

        room1:AddDoors(walls_removed.self, room2)
        room2:AddDoors(walls_removed.other, room1)
    end

    return true
end

-- Checks each tile in the dungeon, and if it is an empty floor,
-- or places a decorative item on it.
function Dungeon:Decorate()
    for x = 1, self.grid.width do
        for y = 1, self.grid.height do
            local tile = self.grid:GetTile(x, y)

            if tile.floor == true and not tile.wall then
                if math.random() <= self.decor_density then
                    tile.decor = true
                end
            end
        end
    end
end

function Dungeon:PopulateMobs()
    for x = 1, self.grid.width do
        for y = 1, self.grid.height do
            local tile = self.grid:GetTile(x, y)

            if tile.floor == true and not tile.wall and not tile.decor then
                if math.random() <= self.mob_density then
                    if not self.start_room:ContainsPoint(x, y) and
                        not self.end_room:ContainsPoint(x, y) then
                            tile.mob = true
                    end
                end
            end
        end
    end
end

-- Perform A* pathfinding to verify there is an unobstructed path from entrance to exit.
-- Walls and tiles without floors (not supposed to happen) are effectively impassable.
-- Decoration objects are considered impassable, but if walking around obstacles would
-- be a significant hindrance, decorations in the way will be removed.
-- This is done because this program does not recognize whether a decoration is passable or not.
function Dungeon:VerifyPaths()
    local function as_expand(n)
        local adj = {}

        if n.x >= 2 then
            table.insert(adj, self.grid:GetTile(n.x - 1, n.y))

            if n.y >= 2 then
                table.insert(adj, self.grid:GetTile(n.x - 1, n.y - 1))
            end
            if n.y < self.grid.height then
                table.insert(adj, self.grid:GetTile(n.x - 1, n.y + 1))
            end
        end

        if n.x < self.grid.width then
            table.insert(adj, self.grid:GetTile(n.x + 1, n.y))

            if n.y >= 2 then
                table.insert(adj, self.grid:GetTile(n.x + 1, n.y - 1))
            end
            if n.y < self.grid.height then
                table.insert(adj, self.grid:GetTile(n.x + 1, n.y + 1))
            end
        end

        if n.y >= 2 then
            table.insert(adj, self.grid:GetTile(n.x, n.y - 1))
        end

        if n.y < self.grid.height then
            table.insert(adj, self.grid:GetTile(n.x, n.y + 1))
        end

        return adj
    end

    local function as_cost()
        return function(to)
            -- blocked comes before prefab so non-blocking prefabs are assumed passable
            if to.blocked then
                return 999999
            elseif to.prefab then
                return 1
            elseif to.wall or not to.floor then
                return 888888
            elseif to.decor then
                return 777777
            else
                return 1
            end
        end
    end

    local src_node = self.grid:GetTile(self.start_room:GetCenter())
    local dest_node = self.grid:GetTile(self.end_room:GetCenter())

    local as_heuristic = function(n)
        return math.abs(dest_node.x - n.x) + math.abs(dest_node.y - n.y)
    end

    local as_goal = function(n)
        return n == dest_node
    end

    local path = astar(as_expand)(as_cost)(as_heuristic)(as_goal)(src_node)

    if path == nil then
        return false
    end

    for _, node in pairs(path) do
        if as_cost(node)(node) >= 777777 then
            return false
        end

        table.insert(self.path, delaunay.Point(node.x, node.y))

        if node.decor then
            node.decor = nil
        elseif not node.prefab and (node.wall or not node.floor) then
            return false
        end
    end

    return true
end

function Dungeon:FillFloors()
    local function boundary(x, y)
        if self.grid:GetTile(x, y).wall or self.grid:GetTile(x, y).prefab then
            return true
        end

        return false
    end

    local function callback(x, y)
        local tile = self.grid:GetTile(x, y)
        tile.floor = true
    end

    local function node_visited(x, y)
        return self.grid:GetTile(x, y).floor
    end

    for _, room in pairs(self.rooms) do
        if not room.prefab then
            local center = room:GetCenter()
            require("tools.floodfill")(self.width, self.height, center.x, center.y,
            boundary, callback, true, true, node_visited)
        end
    end
end

function Dungeon:AddFeatures()
    for biome in pairs(self.features) do
        local rooms = {}

        for _, room in pairs(self.rooms) do
            if room.biome.id == biome and self.start_room ~= room.roomid and
                self.end_room ~= room.roomid then

                table.insert(rooms, room)
            end
        end

        for _, feature in pairs(self.features[biome]) do
            if math.random() <= feature.odds then
                local placed = false
                local attempts = 0

                print("Attempting to place feature: " .. feature.file_path)

                while not placed do
                    placed = place_feature_in_biome(feature, rooms)

                    attempts = attempts + 1
                    if not placed and attempts >= 20 then
                        if feature.odds < 1 then
                            break
                        else
                            print("Failed to place required feature: " ..
                                feature.file_path)
                            return false
                        end
                    end
                end
            end
        end
    end

    return true
end