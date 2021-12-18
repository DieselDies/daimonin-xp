require("room")
require("grid")
require("conf")
require("corridor")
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

    dungeon = require("defs." .. template)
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
    
    print("SEED DUNGEON: " .. dungeon.seed)
    math.randomseed(dungeon.seed)

    Dungeon.__index = Dungeon
    setmetatable(dungeon, self)
    return dungeon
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
    local collision = true

    for n = 1, 500 do
        for _, room in ipairs(self.rooms) do
            room:Separate(self.rooms, self.separation_magnitude_x, self.separation_magnitude_y)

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
    end
end

function Dungeon:PopulateNodes()
    for n, room in ipairs(self.rooms) do
        table.insert(self.nodes, Room.GetCenter(room))
        self.nodes[#self.nodes].roomid = n
    end
end

-- Establishes walls and floors in each room, and shrinks the room boundaries to
-- match how far out the walls go
function Dungeon:FillAndCompact()
    for n, room in ipairs(self.rooms) do
        room:Generate(self.tilesets[room.biome].template)
        room:Compact()
    end
end

-- Currently unused, and may be replaced by a drunken walk algorithm.
-- Essentially adds "fake rooms" which cause corridors to be generated
-- in a non-linear fashion.
function Dungeon:GenerateExtraNodes()
    local addfake
    for i = 1, self.extra_nodes do
        addfake = true
        x = math.floor(math.random(self.width))
        y = math.floor(math.random(self.height))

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

    local longest_path = nil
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
    local num_transitions = table.getn(self.tilesets) - 1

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

    for k, v in ipairs(self.prefab_room_templates) do
        local room = table.getweighted(v)

        if room ~= nil then
            table.insert(rooms, room)
        end
    end

    require("imports." .. import .. ".room")

    local loaded = {}
    for i = 1, #rooms do
        table.insert(loaded, Room:CreatePrefab("prefab/" .. rooms[i]))
    end

    local bossroom = table.getweighted(self.boss_room_templates)
    if bossroom ~= nil then
        loaded["boss"] = Room:CreatePrefab("prefab/" .. bossroom)
    end

    return loaded
end

-- Searches for a room that meets criteria:
-- (a) has the same number of connections (so a room connected to 3 nodes is substituted with a prefab with 3 exits)
-- (b) each of those connections between the original and prefab rooms share all angles, within a tolerance
-- These criteria ensure a reasonable substitution is made, so the north end of one room is not connected to 
-- the north end of the room to its south.
function Dungeon:SubstitutePrefabRooms(rooms)
    self.final_graph = require("luagraphs.data.graph").create(0)

    local function match_connections(sr, roomid)
        local num_conn = 0
        local connections = {}
        local taken = {}

        if sr.prefab.connections.nrof ~= self.mst_graph:adj(roomid):size() then
            return false
        end

        for sr_theta in pairs(sr.prefab.connections) do
            if type(sr_theta) == "number" and connections[sr_theta] == nil then
                local matched = false

                for _, conn in pairs(self.mst_graph:adj(roomid):enumerate()) do
                    if not matched and taken[conn] == nil then
                        local node, other, theta, dest

                        if conn:from() == roomid then
                            node = self.nodes[conn:from()]
                            dest = conn:to()
                            other = self.nodes[dest]
                        else
                            node = self.nodes[conn:to()]
                            dest = conn:from()
                            other = self.nodes[dest]
                        end

                        theta = math.atan2(node.y - other.y, other.x - node.x) + math.pi

                        if math.abs(theta - sr_theta) <= math.pi / 4 then
                            connections[sr_theta] = dest
                            matched = true
                            num_conn = num_conn + 1
                            taken[conn] = true
                        end
                    end
                end
            end
        end

        if num_conn == sr.prefab.connections.nrof then
            local sr_nodes = {}

            for nr, conn in pairs(sr.prefab.connections) do
                if type(nr) == "number" then
                    table.insert(self.nodes, conn)
                    self.nodes[#self.nodes].prefab = true
                    table.insert(sr_nodes, #self.nodes)
                    conn.x = conn.x + self.rooms[roomid].pos.x
                    conn.y = conn.y + self.rooms[roomid].pos.y
                    self.final_graph:addEdge(#self.nodes, connections[nr])
                end
            end

            -- Connect all nodes in this SR to each other
            if #sr_nodes >= 3 then
                for i = 2, #sr_nodes do
                    self.final_graph:addEdge(sr_nodes[i - 1], sr_nodes[i])
                end

                self.final_graph:addEdge(sr_nodes[#sr_nodes], sr_nodes[1])
            end

            self.nodes[roomid] = nil
            return true
        end

        return false
    end

    for nr, prefab in pairs(rooms) do
        local placed = false
        for i = 1, #self.rooms do
            if nr ~= "boss" or (nr == "boss" and self.rooms[i].end_node) then
                if not placed and prefab.width <= self.rooms[i].width and prefab.height <= self.rooms[i].height then
                    if match_connections(prefab, i) then
                        self.rooms[i]:ReplaceWith(prefab)
                        placed = true
                    end
                end
            end
        end

        if not placed then
            return false
        end
    end

    return true
end

-- Creates a new, blank graph. It adds a node on that graph correlating with the global X, Y position
-- of the closest points of each 2 connected rooms. This pair of coordinates is added to the new graph
-- and will be used to determine where to remove walls on the 2 rooms to build the corridors.
function Dungeon:ProcessCorridors()
    local edge_list = self.mst_graph:edges()

    for _, branch in pairs(edge_list:enumerate()) do
        local p1 = self.nodes[branch:from()]
        local p2 = self.nodes[branch:to()]

        if p1 ~= nil and p2 ~= nil then
            local edge = delaunay.Edge(p1, p2)
            local room1 = nil
            local room2 = nil

            for _, room in ipairs(self.rooms) do
                if room.prefab == false then
                    if room:ContainsPoint(p1.x, p1.y) then
                        edge.p1 = room:GetConnectionPoint(p1.x, p1.y, p2.x, p2.y)

                        if room1 == nil then
                            room1 = room
                        else
                            room2 = room
                        end
                    end
                    if room:ContainsPoint(p2.x, p2.y) then
                        edge.p2 = room:GetConnectionPoint(p1.x, p1.y, p2.x, p2.y)

                        if room1 == nil then
                            room1 = room
                        else
                            room2 = room
                        end
                    end
                end
            end

            if edge:length() < self.max_corridor then
                local template = table.getrandom(self.corridortemplates)
                self.final_graph:addEdge(branch:from(), branch:to())
            end
        end
    end
end

-- Further populates the graph generated in the processing step, then fills in the corridors
-- with walls and floors
function Dungeon:GenerateCorridors()
    for _, branch in pairs(self.final_graph:edges():enumerate()) do
        local from_node = self.nodes[branch:from()]
        local to_node = self.nodes[branch:to()]
        local from_room = self.rooms[from_node.roomid]
        local to_room = self.rooms[to_node.roomid]
        local from_biome = from_room and from_room.biome or 1
        local to_biome = to_room.biome and to_room.biome or 1

        -- prefab rooms should not have interior nodes connected
        if from_node.prefab ~= true or to_node.prefab ~= true then
            local edge = delaunay.Edge(from_node, to_node)
            local corr = Corridor:Create(self.grid, edge, table.getrandom(self.corridortemplates))
            corr:Fill(from_biome, to_biome)
        end
    end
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
        return  math.abs(dest_node.x - n.x) + math.abs(dest_node.y - n.y)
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
            local center = Room.GetCenter(room)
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