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

    local bossroom = table.getweighted(self.tilesets[self.end_room.biome].boss_room_templates)
    if bossroom ~= nil then
        loaded["boss"] = Room:CreatePrefab("prefab/" .. bossroom)
    end

    return loaded
end

function Dungeon:SubstitutePrefabRooms(rooms)
    self.final_graph = require("luagraphs.data.graph").create(0)

    for rid, room in pairs(rooms) do
        local target = nil
        if rid == "boss" then
            target = self.end_room.roomid
        end

        if self.rooms[target].width < room.width or
            self.rooms[target].height < room.height then
                return false
        end


        local valid_connections = 0
        local conn = room.prefab.connector
        conn:Compensate(self.rooms[target].pos)

        for cid, node in conn:IterateConnections() do
            local corr = Corridor:Create(self.grid, nil, {})
            local output_walls = {}
            local wall1 = conn.walls[cid][1]
            local wall2 = conn.walls[cid][2]          

            -- Loop through neighbors, attempting to match each one to the current
            -- connection point
            for _, adj in pairs(self.mst_graph:adj(target):enumerate()) do
                -- Get center of neighbor
                local adj_center
                if adj:to() == target then
                    adj_center = self.nodes[adj:from()]
                    corr.node1 = self.nodes[adj:to()]
                    corr.node2 = self.nodes[adj:from()]
                else
                    adj_center = self.nodes[adj:to()]
                    corr.node1 = self.nodes[adj:from()]
                    corr.node2 = self.nodes[adj:to()]
                end

                local link = delaunay.Edge(adj_center, node)
                -- Get 2 points perpendicular to the line created between rooms
                local par1 = link:parallelTranslate(node.width / 2)
                local par2 = link:parallelTranslate(-node.width / 2)
                par1:round()
                par2:round()

                -- Pick the pair of walls that don't intersect
                local edge1_1 = delaunay.Edge(par1.p1, wall1)
                local edge1_2 = delaunay.Edge(par1.p1, wall2)
                local edge2_1 = delaunay.Edge(par2.p1, wall1)
                local edge2_2 = delaunay.Edge(par2.p1, wall2)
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

                local theta1 = math.atan2(chosen_edge1.p2.y - chosen_edge1.p1.y, chosen_edge1.p2.x - chosen_edge1.p1.x)
                local theta2 = math.atan2(chosen_edge2.p2.y - chosen_edge2.p1.y, chosen_edge2.p2.x - chosen_edge2.p1.x)
                theta1 = theta1 + math.pi
                theta2 = theta2 + math.pi
                local angle = node.angle

                -- Verify the angles of the 2 lines are close enough to the target angle
                if theta1 < angle + 0.1 * math.pi * 2 and theta1 > angle - 0.1 * math.pi * 2 then
                    -- We've found one of our walls!
                    table.insert(output_walls, chosen_edge1)
                end

                if theta2 < angle + 0.1 * math.pi * 2 and theta2 > angle - 0.1 * math.pi * 2 then
                    table.insert(output_walls, chosen_edge2)
                end
            end

            if table.getn(output_walls) == 2 then
                self.rooms[target]:Clear()
                room.prefab.grid:CopyTo(self.grid, self.rooms[target].pos.x, self.rooms[target].pos.y)
                self.nodes[target].prefab = true
                corr.line1, corr.line2 = Corridor.AddWalls(self.grid, output_walls[1], output_walls[2])
                corr.prefab = true
                valid_connections = valid_connections + 1

                table.insert(self.corridors, corr)
            end
        end

        -- After all that hard work, there are either too many or too few connections
        -- for this room to be able to be placed here.
        if valid_connections ~= conn.num_connections then
            return false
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
        local room1 = self.rooms[corr.node1.roomid]
        local room2 = self.rooms[corr.node2.roomid]

        local diag_line = delaunay.Edge(corr.line1.p1, corr.line2.p2)
        local cx, cy = diag_line:getMidPoint()
        local center = delaunay.Point(cx, cy)
        center:round()

        local min_x = math.min(corr.line1.p1.x, corr.line1.p2.x, corr.line2.p1.x, corr.line2.p2.x)
        local min_y = math.min(corr.line1.p1.y, corr.line1.p2.y, corr.line2.p1.y, corr.line2.p2.y)
        local max_x = math.max(corr.line1.p1.x, corr.line1.p2.x, corr.line2.p1.x, corr.line2.p2.x)
        local max_y = math.max(corr.line1.p1.y, corr.line1.p2.y, corr.line2.p1.y, corr.line2.p2.y)
    
        for x = min_x, max_x do
            for y = min_y, max_y do
                local sum = angle_from_points(corr.line1.p1, corr.line1.p2, x, y)
                sum = sum + angle_from_points(corr.line1.p2, corr.line2.p2, x, y)
                sum = sum + angle_from_points(corr.line2.p2, corr.line2.p1, x, y)
                sum = sum + angle_from_points(corr.line2.p1, corr.line1.p1, x, y)
    
                if math.abs(sum) >= math.pi then
                    local tile = self.grid:GetTile(x, y)
                    local pt = delaunay.Point(x, y)
                    local dist1 = delaunay.Edge(corr.line1.p1, pt)
                    local dist2 = delaunay.Edge(corr.line2.p1, pt)
                    local dist_avg = (dist1:length() + dist2:length()) / 2
                    local corr_len = (corr.line1:length() + corr.line2:length()) / 2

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

-- Generate a rect to make up our boundaries
-- local edges = {corr.line1, delaunay.Edge(corr.line1.p2, corr.line2.p2),
-- corr.line2, delaunay.Edge(corr.line2.p2, corr.line1.p1)}

-- local function ff_boundary(x, y)
-- for _, e in ipairs(edges) do
-- local crossproduct = (y - e.p1.y) * (e.p2.x - e.p1.x) - (x - e.p1.x) * (e.p2.y - e.p1.y)
-- if crossproduct < -0.001 or crossproduct > 0.001 then
-- return false
-- end

-- local dotproduct = (x - e.p1.x) * (e.p2.x - e.p1.x) + (y - e.p1.y) * (e.p2.y - e.p1.y)
-- if dotproduct < 0 then
-- return false
-- end

-- if dotproduct > (e.p2.x - e.p1.x) ^ 2 + (e.p2.y - e.p1.y) ^ 2 then
-- return false
-- end
-- end

-- return true
-- end

-- local visited = {}
-- local function ff_callback(x, y)
-- if visited[x] == nil then
-- visited[x] = {}
-- end

-- visited[x][y] = true

-- local tile = self.grid:GetTile(x, y)
-- local pt = delaunay.Point(x, y)
-- local dist1 = delaunay.Edge(corr.line1.p1, pt)
-- local dist2 = delaunay.Edge(corr.line2.p1, pt)
-- local dist_avg = (dist1:length() + dist2:length()) / 2
-- local corr_len = (corr.line1:length() + corr.line2:length()) / 2

-- if dist_avg >= 0.5 * corr_len then
-- tile:SetBiome(room2.biome)
-- else
-- tile:SetBiome(room1.biome)
-- end

-- end

-- local function ff_visited(x, y)
-- return visited[x] and visited[x][y]
-- end

-- require("tools.floodfill")(self.width, self.height, center.x, center.y,
-- ff_boundary, ff_callback, true, false, ff_visited)


-- local function match_connections(sr, roomid)
--     local num_conn = 0
--     local connections = {}
--     local taken = {}

--     if sr.prefab.connections.nrof ~= self.mst_graph:adj(roomid):size() then
--         return false
--     end

--     for sr_theta in pairs(sr.prefab.connections) do
--         if type(sr_theta) == "number" and connections[sr_theta] == nil then
--             local matched = false

--             for _, conn in pairs(self.mst_graph:adj(roomid):enumerate()) do
--                 if not matched and taken[conn] == nil then
--                     local node, other, theta, dest

--                     if conn:from() == roomid then
--                         node = self.nodes[conn:from()]
--                         dest = conn:to()
--                         other = self.nodes[dest]
--                     else
--                         node = self.nodes[conn:to()]
--                         dest = conn:from()
--                         other = self.nodes[dest]
--                     end

--                     theta = math.atan2(node.y - other.y, other.x - node.x) + math.pi

--                     if math.abs(theta - sr_theta) <= math.pi / 4 then
--                         connections[sr_theta] = dest
--                         matched = true
--                         num_conn = num_conn + 1
--                         taken[conn] = true
--                     end
--                 end
--             end
--         end
--     end

--     if num_conn == sr.prefab.connections.nrof then
--         local sr_nodes = {}

--         for nr, conn in pairs(sr.prefab.connections) do
--             if type(nr) == "number" then
--                 table.insert(self.nodes, conn)
--                 self.nodes[#self.nodes].prefab = true
--                 table.insert(sr_nodes, #self.nodes)
--                 conn.x = conn.x + self.rooms[roomid].pos.x
--                 conn.y = conn.y + self.rooms[roomid].pos.y
--                 self.final_graph:addEdge(#self.nodes, connections[nr])
--             end
--         end

--         -- Connect all nodes in this SR to each other
--         if #sr_nodes >= 3 then
--             for i = 2, #sr_nodes do
--                 self.final_graph:addEdge(sr_nodes[i - 1], sr_nodes[i])
--             end

--             self.final_graph:addEdge(sr_nodes[#sr_nodes], sr_nodes[1])
--         end

--         self.nodes[roomid] = nil
--         return true
--     end

--     return false
-- end

-- for nr, prefab in pairs(rooms) do
--     local placed = false
--     for i = 1, #self.rooms do
--         if nr ~= "boss" or (nr == "boss" and self.rooms[i].end_node) then
--             if not placed and prefab.width <= self.rooms[i].width and prefab.height <= self.rooms[i].height then
--                 if match_connections(prefab, i) then
--                     self.rooms[i]:ReplaceWith(prefab)
--                     placed = true
--                 end
--             end
--         end
--     end

--     if not placed then
--         return false
--     end
-- end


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

        if not from_node.prefab and not to_node.prefab then
            local edge = delaunay.Edge(from_node, to_node)
            local corr = Corridor:Create(self.grid, edge, table.getrandom(self.corridortemplates))
            corr.node1 = from_node
            corr.node2 = to_node
            corr.line1, corr.line2 = corr:Fill()

            table.insert(self.corridors, corr)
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

function Dungeon:FillFloors()
    local start_point = Room.GetCenter(self.start_room)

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

    require("tools.floodfill")(self.width, self.height, start_point.x, start_point.y,
        boundary, callback, true, true, node_visited)

end

function Dungeon:ConnectPrefabInteriors()
end