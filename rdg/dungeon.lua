require("room")
require("grid")
require("conf")
require("corridor")
require("feature")
require("54compat")
local bresenham = require("tools.bresenham")
local mst = require("tools.mst")
local delaunay = require("tools.delaunay")
local deepcopy = require("tools.deepcopy")
local astar = require("tools.astar")
local vary = require("tools.vary")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Dungeon =
{
}
Dungeon.__index = Dungeon

--------------------------------------------------
-- Internal functions
--------------------------------------------------

-- With an input table in the form:
-- {[key] = (number < 1), [key2] = (number < 1), ...}
-- where the sum of all values <= 1, 
-- will return a random key based on the weights as well as the sum of the weights.
-- if the sum is < 1, this may return nil.
function get_weighted_entry(tab)
    local sum = 0
    local rand = math.random()

    for name, odds in pairs(tab) do
        sum = sum + odds

        if rand <= sum then
            return name
        end
    end

    return nil
end

function list_prefab_rooms(tab)
    local list = {}

    for k, v in pairs(tab) do
        for k2, v2 in pairs(v) do
            table.insert(list, k2)
        end
    end

    return list
end

--------------------------------------------------
-- Public functions
--------------------------------------------------

-- Initializes a dungeon and configures the metatable as a class
function Dungeon:Create(template, seed, difficulty)
    assert(seed, "Seed must be specified to generate dungeon.")

    dungeon = template
    dungeon.rooms = {}
    dungeon.corridors = {}
    dungeon.grid = Grid:Create(dungeon.width, dungeon.height)
    dungeon.seed = seed
    dungeon.fakerooms = {}
    dungeon.prefab_rooms = {}
    dungeon.triangles = {}
    dungeon.mst = {}
    dungeon.bfs_graph = nil
    dungeon.nodes = {}
    dungeon.difficulty = difficulty
    dungeon.start_room = nil
    dungeon.end_room = nil
    dungeon.features = {}

    print("SEED DUNGEON: " .. dungeon.seed)
    math.randomseed(dungeon.seed)

    Dungeon.__index = Dungeon
    setmetatable(dungeon, self)
    return dungeon
end

function Dungeon:LoadFeatures()
    for bnum, biome in pairs(self.tilesets) do
        if biome.features then
            for definition, odds in pairs(biome.features) do
                local feature = Feature(definition, odds)

                if not self.features[bnum] then
                    self.features[bnum] = {}
                end

                table.insert(self.features[bnum], feature)
            end
        end
    end
end

-- Initializes rooms based on provided templates
function Dungeon:GenerateRooms()
    for i = 1, self.nrof_rooms do
        local room = Room:Create(self.grid, vary(self.room_width, self.room_width_variance),
                                vary(self.room_height, self.room_height_variance))
        room.roomid = i
        table.insert(self.rooms, room)
    end
end

-- Iterates through all rooms, separating them from each other
function Dungeon:SeparateRooms()
    for n = 1, 100 do
        for _, room in ipairs(self.rooms) do
            room:Separate(self.rooms,
                self.separation_magnitude_x, self.separation_magnitude_y,
                self.single_axis_separation)

            if room.pos.x <= 0 then
                room.pos.x = 1
            end
            if room.pos.x + room.width >= self.grid.width then
                room.pos.x = self.grid.width - room.width - 1
            end

            if room.pos.y <= 0 then
                room.pos.y = 1
            end
            if room.pos.y + room.height >= self.grid.height then
                room.pos.y = self.grid.height - room.height - 1
            end
        end

        YieldIfVisual()
    end
end

function Dungeon:PopulateNodes()
    for n, room in ipairs(self.rooms) do
        table.insert(self.nodes, room:GetCenter())
        self.nodes[#self.nodes].roomid = n
    end
end

-- Generates walls for each room.
function Dungeon:OutlineRooms()
    for _, room in ipairs(self.rooms) do
        room:Generate(self.tilesets[room.biome].shape)
    end
end

-- Currently unused, and may be replaced by a drunken walk algorithm.
-- Essentially adds "fake rooms" which cause corridors to be generated
-- in a non-linear fashion.
function Dungeon:GenerateExtraNodes()
    local addfake
    for i = 1, self.extra_nodes do
        addfake = true
        local x = math.floor(math.random(self.width))
        local y = math.floor(math.random(self.height))

        for _, room in ipairs(self.rooms) do
            if room:ContainsPoint(x, y) then
                addfake = false
                break
            end
        end

        if addfake then
            table.insert(self.fakerooms, delaunay.Point(x, y))
        end
    end
end

-- Performs Delaunay triangulation to generate connections between nearby rooms.
-- Then, generates a Minimum Spanning Tree to connect all rooms using the most efficient path.
-- This means that "loops" are impossible at this point.
function Dungeon:GeneratePaths()
    local longest

    self.triangles, longest = delaunay:run(table.unpack(self.nodes))
    self.tri_graph = require("luagraphs.data.graph").create(#self.nodes)

    local function add_weighted_edge(a, b)
        local weight = a:dist(b) / longest

        if a.roomid ~= b.roomid then
            self.tri_graph:addEdge(a.id, b.id, weight)
        end
    end

    for _, tri in pairs(self.triangles) do
        add_weighted_edge(tri.p1, tri.p2)
        add_weighted_edge(tri.p2, tri.p3)
        add_weighted_edge(tri.p3, tri.p1)
    end

    self.mst = require("luagraphs.mst.KruskalMST").create()
    self.mst:run(self.tri_graph)
    self.mst_graph = require("luagraphs.data.graph").create(#self.nodes)

    for i = 0, self.mst.path:size() - 1 do
        self.mst_graph:addEdge(self.mst.path:get(i):from(), self.mst.path:get(i):to())
    end

end

-- Performs a breadth-first search twice:
-- The first time is from an arbitrary node to find the furthest node from it.
-- The second finds the furthest node from the return of the first search.
-- This calculates the 2 nodes furthest from each other (connection-wise, not tile-wise).
-- These 2 nodes are the start and end nodes for this dungeon.
function Dungeon:SelectEndpoints()
    self.bfs_graph = require("luagraphs.data.graph").create(#self.nodes)
    for i = 0, self.mst.path:size() - 1 do
        self.bfs_graph:addEdge(self.mst.path:get(i):from(), self.mst.path:get(i):to())
    end

    local bfs = require("luagraphs.search.BreadthFirstSearch").create()
    bfs:run(self.bfs_graph, 1)

    local longest_size = 0
    local furthest_node = nil

    for i = 1, #self.nodes do
        local path = bfs:getPathTo(i)

        if path:size() > longest_size then
            longest_path = path
            longest_size = path:size()
            furthest_node = i
        end
    end

    bfs:run(self.bfs_graph, furthest_node)

    self.rooms[self.nodes[furthest_node].roomid].start_node = true
    self.start_room = self.rooms[self.nodes[furthest_node].roomid]

    longest_size = 0
    for i = 1, #self.nodes do
        local path = bfs:getPathTo(i)

        if path:size() > longest_size then
            longest_path = path
            longest_size = path:size()
            furthest_node = i
        end
    end

    self.rooms[self.nodes[furthest_node].roomid].end_node = true
    self.end_room = self.rooms[self.nodes[furthest_node].roomid]
end

-- Sets the tileset on large areas to a different value.
function Dungeon:AddBiomes()
    local branchList = require("luagraphs.search.BranchList")
    local bfs = require("luagraphs.search.BreadthFirstSearch").create()
    bfs:run(self.bfs_graph, self.start_room.roomid)

    local main_path = bfs:getPathTo(self.end_room.roomid)
    local transition_nodes = {}
    local num_transitions = #self.tilesets - 1

    for i = 1, num_transitions do
        local path_size = main_path:size()
        -- TODO: Consider making this range configurable
        local variance = i / (num_transitions + 1) + math.random() * 0.2 - 0.1
        transition_nodes[math.ceil(main_path:size() * variance)] = i
    end

    local current_biome = 1
    local nodes_traversed = 0
    local node = main_path:pop()
    local prev_node = nil
    while node ~= nil do
        if transition_nodes[nodes_traversed] ~= nil then
            current_biome = current_biome + 1
        end

        nodes_traversed = nodes_traversed + 1
        self.rooms[node]:SetBiome(current_biome)

        local branches = branchList(self.bfs_graph, node)

        for start, branch in pairs(branches) do
            if not main_path:toList():contains(start) and 
                start ~= prev_node then

                for _, child_node in pairs(branch) do
                    if child_node ~= node then
                        self.rooms[child_node]:SetBiome(current_biome)
                    end
                end
            end
        end

        prev_node = node
        node = main_path:pop()
    end
end

-- Returns the prefab room data for prefabs to be added to this dungeon
function Dungeon:SelectPrefabRooms(import)
    local rooms = {}

    for id, biome in pairs(self.tilesets) do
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

    local bosses = self.tilesets[self.end_room.biome].boss_room_templates

    if bosses == nil then
        print("Dungeon without boss room.")
        return nil
    end

    local bossroom = table.getweighted(self.tilesets[self.end_room.biome].boss_room_templates)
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
                if i ~= self.end_room.roomid and self.rooms[i].biome == biome then
                    for _, prefab in pairs(candidates) do
                        local compatible = prefab:CheckCompatibleNeighbors(i,
                            self.mst_graph:adj(i), self.rooms[i].pos, self.rooms)

                        if compatible and not prefab.substituted then
                            prefab.substituted = true
                            if not self.rooms[i]:ReplaceWith(prefab) then
                                print("Attempted to replace room with too-large prefab.")
                                return false
                            end

                            for _, conn in pairs(self.rooms[i].connector:
                                GetInteriorConnections()) do
                                    table.insert(self.nodes, conn[1])
                                    table.insert(self.nodes, conn[2])
                                    self.final_graph:addEdge(#self.nodes, #self.nodes - 1)
                            end
                        end
                    end
                end
            end
        end
    end

    return true
end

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

function Dungeon:TransitionBiomes()
    for _, corr in pairs(self.corridors) do
        local room1 = corr.room1
        local room2 = corr.room2
        local line1 = corr.connections[1]
        local line2 = corr.connections[2]

        local diag_line = delaunay.Edge(line1.p1, line2.p2)
        local center = diag_line:getMidPoint():round()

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
        local p1 = self.nodes[branch:from()]
        local p2 = self.nodes[branch:to()]
        local room1 = self.rooms[p1.roomid]
        local room2 = self.rooms[p2.roomid]
        -- TODO: Replace with something more useful like biome-dependent sizes
        local width = math.random(self.corridor_size[1], self.corridor_size[2])
        
        if not room1:ConnectTo(room2, width) then
            return false
        end
    end

    return true
end

-- Creates a new, blank graph. It adds a node on that graph correlating with the global X, Y position
-- of the closest points of each 2 connected rooms. This pair of coordinates is added to the new graph
-- and will be used to determine where to remove walls on the 2 rooms to build the corridors.
function Dungeon:ProcessCorridors()
    for _, branch in pairs(self.mst_graph:edges():enumerate()) do
        local p1 = self.nodes[branch:from()]
        local p2 = self.nodes[branch:to()]
        local room1 = self.rooms[p1.roomid]
        local room2 = self.rooms[p2.roomid]
        -- TODO: Replace with something more useful like biome-dependent sizes
        local width = math.random(self.corridor_size[1], self.corridor_size[2])
        local conn1 = room1:GetConnectionPoints(room2, width)
        local conn2 = room2:GetConnectionPoints(room1, width)
        
        if conn1 == nil or conn2 == nil then
            return false
        end

        -- Pick the pair of walls that don't intersect
        local edge1_1 = delaunay.Edge(conn1[1], conn2[1])
        local edge1_2 = delaunay.Edge(conn1[1], conn2[2])
        local edge2_1 = delaunay.Edge(conn1[2], conn2[1])
        local edge2_2 = delaunay.Edge(conn1[2], conn2[2])
        local chosen_edge1
        local chosen_edge2
        local intersects = 0

        if edge1_1:intersects(edge1_2) then
            intersects = intersects + 1
        end

        if edge1_1:intersects(edge2_1) then
            intersects = intersects + 1
        end

        if edge1_1:intersects(edge2_2) then
            intersects = intersects + 1
        end

        if intersects == 0 then
            chosen_edge1 = edge1_1
        else
            chosen_edge1 = edge1_2
        end

        intersects = 0

        if edge2_1:intersects(edge1_2) then
            intersects = intersects + 1
        end

        if edge2_1:intersects(edge1_1) then
            intersects = intersects + 1
        end

        if edge2_1:intersects(edge2_2) then
            intersects = intersects + 1
        end

        if intersects == 0 then
            chosen_edge2 = edge2_1
        else
            chosen_edge2 = edge2_2
        end

        local corr = Corridor:Create(self.grid, {chosen_edge1, chosen_edge2})
        corr.room1 = room1
        corr.room2 = room2
        room1:AddCorridor(corr)
        room2:AddCorridor(corr)
        table.insert(self.corridors, corr)

        self.final_graph:addEdge(branch:from(), branch:to())
    end

    return true
end

function Dungeon:OpenCorridors()
    for _, room in pairs(self.rooms) do
        room:OpenCorridors()
    end
end

-- Further populates the graph generated in the processing step, then fills in the corridors
-- with walls and floors
function Dungeon:GenerateCorridors()
    for _, room in pairs(self.rooms) do
        for _, corr in pairs(room.corridors) do
            if not corr:AddWalls(corr.grid, room.biome) then
                return false
            end
        end
    end

    return true
end

function Dungeon:AddMobClusters()

end

-- Checks each tile in the dungeon, and if it is an empty floor, either fills it with a mob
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

    local function as_cost(from)
        return function(to)
            if to.prefab then
                return 1
            elseif to.wall or not to.floor then
                return 999999
            elseif to.decor then
                return 15
            else
                return 1
            end
        end
    end

    local dest_node

    local as_heuristic = function(n)
        return math.abs(dest_node.x - n.x) + math.abs(dest_node.y - n.y)
    end

    local as_goal = function(n)
        return n == dest_node
    end

    for _, branch in pairs(self.final_graph:edges():enumerate()) do
        dest_node = self.grid:GetTile(self.nodes[branch:to()].x, self.nodes[branch:to()].y)
        local src_node = self.grid:GetTile(self.nodes[branch:from()].x, self.nodes[branch:from()].y)
        local path = astar(as_expand)(as_cost)(as_heuristic)(as_goal)(src_node)

        if path == nil then
            return false
        end

        for _, node in pairs(path) do
            if node.decor then
                node.decor = nil
            elseif not node.prefab and (node.wall or not node.floor) then
                return false
            end
        end
    end

    return true
end

-- Finds a tile near the center of a non-prefab boss room and flags it as the location the boss will spawn.
function Dungeon:AddBoss()
    for _, room in ipairs(self.rooms) do
        if room.end_node == true then
            local center = room:GetCenter()
            local boss = false
            for x = -2, 2 do
                for y = -2, 2 do
                    if not boss and self.grid:GetTile(center.x + x, center.y + y):EmptyFloor() or
                        self.grid:GetTile(center.x + x, center.y + y).prefab then
                            self.grid:GetTile(center.x + x, center.y + y).boss = true
                            boss = true -- only create the boss once
                    end
                end
            end
        end
    end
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
        local grids = {}

        for _, room in pairs(self.rooms) do
            if room.biome == biome then
                table.insert(grids, room.grid)
            end
        end

        for _, corridor in pairs(self.corridors) do
            -- For now, limit features to single-biome corridors
            if corridor.room1.biome == biome and corridor.room2.biome == biome then
                table.insert(grids, corridor.grid)
            end
        end

        for _, feature in pairs(self.features[biome]) do
            if math.random() <= feature.odds then
                local placed = false
                local attempts = 0

                while not placed do
                    local room = self.rooms[math.random(1, #self.rooms)]
                    if not room.prefab then
                        for i = 1, 50 do
                            local x = math.random(room.width - feature.grid.width)
                            local y = math.random(room.height - feature.grid.height)
                            local success = feature:AttemptPlacement(room, room.pos.x, room.pos.y, x, y)

                            if success then
                                placed = true
                                break
                            end
                        end
                    end

                    attempts = attempts + 1
                    if not placed and attempts >= 20 then
                        if feature.odds < 1 then
                            break
                        else
                            print("Failed to place feature: " ..
                                feature.file_path)
                            return false
                        end
                    end
                end
            end
        end
    end
end