require("room")
require("grid")
require("conf")
require("feature")
require("54compat")
require("tools.delaunay")
local astar = require("tools.astar")
local Stack = require("luagraphs.data.stack")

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

    if room.width < feature.grid.width then
        return false
    end

    if room.height < feature.grid.height then
        return false
    end

    if not room.prefab then
        for _ = 1, 50 do
            local x, y, success

            if room.width == feature.grid.width then
                x = 0
            else
                x = math.random(room.width - feature.grid.width)
            end

            if room.height == feature.grid.height then
                y = 0
            else
                y = math.random(room.height - feature.grid.height)
            end

            success = feature:CheckPlacement(room, room.pos.x, room.pos.y, x, y)

            if success and feature.child and next(feature.child) ~= nil then
                success = place_feature_in_biome(feature.child, rooms, room)
            end

            if success then
                feature:ExecutePlacement(room, room.pos.x, room.pos.y, x, y)
                return true
            end

            if x == 0 and y == 0 and not success then
                return false
            end
        end
    end

    return false
end

local function try_create_room(grid, graph, rooms, parent, biome, layout, prefabs)
    local attempts = 0
    local room = nil

    while not room and attempts < 50 do
        room = layout:NextRoom(grid, rooms, parent, biome, prefabs)
        attempts = attempts + 1
        if room == false then
            return false
        end

        -- Check if this would cause an intersection between graph node connections.
        -- TODO: Might also need to add a biome.allow_wall_intersection for outdoor maps with buildings
        -- since corridors (paths) can safely intersect, but if they intersect with a building
        -- during actual corridor connection they would ruin the building
        if parent and room and not biome.allow_corridor_intersection then
            local conn = Edge(room:GetCenter(), parent:GetCenter())

            for _, branch in pairs(graph:edges():enumerate()) do
                if conn:intersects(Edge(rooms[branch:from()]:GetCenter(), rooms[branch:to()]:GetCenter())) then
                    room = nil
                    break
                end
            end
        end
    end

    return room
end

local function assign_room_to_area(room)
    local area = room.layout and room.layout.data and room.layout.data.area
    if area then
        table.insert(area.roomids, room.roomid)
    end
end

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Dungeon.Create(input_seed, template, template_name)
    local seed = input_seed or math.random(1, 1000000000)
    local dungeon = Dungeon(template, seed)
    dungeon.template_name = template_name

    local step_definitions = require("generation_steps")
    local definitions_by_name = {}
    for _, step in ipairs(step_definitions) do
        definitions_by_name[step.name] = step
    end

    local steps = dungeon.generation_steps
    if steps == nil then
        steps = {}
        for _, step in ipairs(step_definitions) do
            table.insert(steps, {name = step.name, enabled = true})
        end
    end

    for _, step in ipairs(steps) do
        local definition = definitions_by_name[step.name]
        if not definition then
            print("Dungeon generation failed: Unknown generation step '" .. tostring(step.name) .. "'.")
            return dungeon
        end

        if step.enabled then
            if definition.run(dungeon, step) == false then
                print("Dungeon generation failed: " .. definition.failure)
                return dungeon
            end
        end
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
    self.grid = Grid:Create(self.width, self.height)
    self.seed = seed
    self.prefab_rooms = {}
    self.boss_prefabs = {}
    self.required_prefabs = {}
    self.areas = {}
    self.graph = require("luagraphs.data.graph").create(1)
    self.start_room = nil
    self.end_room = nil
    self.features = {}
    self.prefabs = {}
    self.path = {}
    self.completed = false
    self.rooms_placed = false
    self.debug_points = {}
    self.debug_lines = {}

    print("SEED DUNGEON: " .. self.seed)
    math.randomseed(self.seed)

    self.__index = self
    return self
end

function Dungeon:LoadFeatures()
    for _, biome in pairs(self.biomes) do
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
                    if not self.features[biome] then
                        self.features[biome] = {}
                    end

                    table.insert(self.features[biome], feature)
                end
            end
        end

        -- Enforce a deterministic order for feature placement. This is required
        -- because they do not have a defined order in the template.
        if self.features[biome] then
            table.sort(self.features[biome], function(a, b)
                return a.file_path < b.file_path end)
        end
    end
end

function Dungeon:LoadPrefabRooms()
    for _, biome in ipairs(self.biomes) do
        self.prefabs[biome] = {}
        self.boss_prefabs[biome] = {}

        for path, layout in pairs(biome.layout.path_groups) do
            self.prefabs[biome][path] = {}
            self.boss_prefabs[biome][path] = {}

            for _, prefab in pairs(layout.prefabs) do
                local room = Room:CreatePrefab("prefab/" .. prefab.filename, biome)

                if room then
                    if prefab.boss_room then
                        self.boss_prefabs[biome][path][room] = 1
                    else
                        self.prefabs[biome][path][room] = prefab.generation_chance
                    end

                    if prefab.required then
                        self.required_prefabs[room] = true
                    end
                elseif prefab.required then
                    print("Could not load required prefab: " .. prefab.filename)
                    return false
                end
            end
        end
    end

    return true
end

function Dungeon:BiomeSplit()
    local biome_split = require("biome_splits." .. self.biome_split.biome_split)(self)
    return biome_split:Process()
end

function Dungeon:GenerateAreas(params)
    local areas = {}

    for _, settings in ipairs(params and params.areas or {}) do
        local name = settings.name

        if not name or name == "" then
            print("Area generation failed: Every area needs a name.")
            return false
        end

        if areas[name] then
            print("Area generation failed: Duplicate area name '" .. name .. "'.")
            return false
        end

        local width = table.getrange(settings.width)
        local height = table.getrange(settings.height)
        local max_x = self.width - width - 1
        local max_y = self.height - height - 1

        if max_x < 1 or max_y < 1 then
            print("Area generation failed: Area '" .. name .. "' does not fit in the dungeon.")
            return false
        end

        local pos = Point(math.random(1, max_x), math.random(1, max_y))
        areas[name] =
        {
            name = name,
            pos = pos,
            center = Point(pos.x + width / 2, pos.y + height / 2),
            width = width,
            height = height,
            roomids = {},
        }
    end

    self.areas = areas
    return true
end

function Dungeon:ApplyShaders(step)
    if not step.shader or step.shader == "" then
        return true
    end

    local shader = require("shaders." .. step.shader)(self, step)
    return shader:Process() ~= false
end

function Dungeon:GenerateMainPath()
    local length = self.length
    local biome_boundaries = self.biome_boundaries
    local bid = 1
    local biome = self.biomes[bid]
    local layout = require("layouts." .. biome.layout.layout)(
        biome.layout.path_groups, nil, nil, self.areas)
    local parent = nil
    local room = nil

    for depth = 1, length do
        if bid <= #biome_boundaries and depth == biome_boundaries[bid] + 1 then
            bid = bid + 1
            biome = self.biomes[bid]
            layout = require("layouts." .. biome.layout.layout)(
                biome.layout.path_groups, nil, nil, self.areas)
        end

        local boss_pool = self.boss_prefabs[biome] and self.boss_prefabs[biome].main_path
        if depth == length and boss_pool and next(boss_pool) then
            room = try_create_room(self.grid, self.graph, self.rooms, parent, biome, layout:Inherit(), { main_path = boss_pool })

            if room == false then
                return false
            end

            if not room then
                local required = false
                for boss in pairs(boss_pool) do
                    if self.required_prefabs[boss] then
                        required = true
                    end
                end

                if not required then
                    room = try_create_room(self.grid, self.graph, self.rooms, parent, biome, layout:Inherit(), { main_path = {} })
                end
            end
        else
            room = try_create_room(self.grid, self.graph, self.rooms, parent, biome, layout:Inherit(), self.prefabs[biome])
        end

        if room == false then
            return false
        end

        if not room then
            print("Could not generate main path room number: " .. tostring(depth))
            return false
        end

        table.insert(self.rooms, room)

        if room.prefab and self.prefabs[biome] then
            self.prefabs[biome][room.layout.path][room] = nil
        end

        assign_room_to_area(room)

        if depth > 1 then
            self.graph:addEdge(depth - 1, room.roomid)
        end

        layout:Update()
        parent = room

        if depth == 1 then
            room.start_node = true
            self.start_room = room
        elseif depth == length then
            room.end_node = true
            self.end_room = room
        end
    end

    return true
end

function Dungeon:GenerateBranches()
    local stack = Stack.create()
    local max_depth = #self.rooms - 1

    local function follow_branch(parent, layout, depth)
        local room = try_create_room(self.grid, self.graph, self.rooms, parent, parent.biome, layout, self.prefabs[parent.biome])
        if room == false then
            return false
        end

        if room and depth <= max_depth then
            table.insert(self.rooms, room)
            assign_room_to_area(room)
            self.graph:addEdge(parent.roomid, room.roomid)
            stack:push({room, depth})

            if room.prefab then
                self.prefabs[parent.biome][layout.path][room] = nil
            end
        end

        return true
    end

    for i = 2, max_depth do
        stack:push({self.rooms[i], i})
    end

    while not stack:isEmpty() do
        local base = stack:pop()
        local layout = base[1].layout
        local depth = base[2]

        for i = 1, layout:CalcBranches() do
            if base[1].roomid <= max_depth or i == 1 then
                layout = layout:Branch("branches")
            else
                layout = layout:Branch("sub_branches")
            end

            if not follow_branch(base[1], layout, depth + 1) then
                return false
            end
        end
    end

    local placed = {}
    for _, room in ipairs(self.rooms) do
        placed[room] = true
    end

    -- Boss rooms are only placed by GenerateMainPath, and only one per dungeon,
    -- so they are validated there rather than here.
    local boss_rooms = {}
    for _, paths in pairs(self.boss_prefabs) do
        for _, pool in pairs(paths) do
            for boss in pairs(pool) do
                boss_rooms[boss] = true
            end
        end
    end

    for prefab in pairs(self.required_prefabs) do
        if not placed[prefab] and not boss_rooms[prefab] then
            print("Failed to place required prefab: " .. tostring(prefab.file))
            return false
        end
    end

    return true
end

function Dungeon:AlignToOrigin()
    local lowest_x = 999999
    local lowest_y = 999999
    local highest_x = 1
    local highest_y = 1

    for _, room in ipairs(self.rooms) do
        if room.pos.x < lowest_x then
            lowest_x = room.pos.x
        end
        if room.pos.y < lowest_y then
            lowest_y = room.pos.y
        end
        if room.pos.x + room.width > highest_x then
            highest_x = room.pos.x + room.width
        end
        if room.pos.y + room.height > highest_y then
            highest_y = room.pos.y + room.height
        end
    end

    for _, area in pairs(self.areas) do
        if area.pos.x < lowest_x then
            lowest_x = area.pos.x
        end
        if area.pos.y < lowest_y then
            lowest_y = area.pos.y
        end
        if area.pos.x + area.width > highest_x then
            highest_x = area.pos.x + area.width
        end
        if area.pos.y + area.height > highest_y then
            highest_y = area.pos.y + area.height
        end
    end

    local shift_x = -lowest_x + 1
    local shift_y = -lowest_y + 1

    for _, room in ipairs(self.rooms) do
        room:Shift(shift_x, shift_y)
    end

    for _, room in ipairs(self.rooms) do
        if room.pos.x + room.width >= self.width then
            return false
        elseif room.pos.y + room.height >= self.height then
            return false
        end
    end

    self.width = highest_x - lowest_x + 1
    self.height = highest_y - lowest_y + 1

    for _, area in pairs(self.areas) do
        area.pos.x = area.pos.x + shift_x
        area.pos.y = area.pos.y + shift_y
        area.center.x = area.center.x + shift_x
        area.center.y = area.center.y + shift_y
    end

    if self.rooms_placed then
        self.grid:Compress(lowest_x, lowest_y, highest_x, highest_y, true)
    else
        self.grid = Grid:Create(self.width, self.height)
    end

    return true
end

-- Performs a breadth-first search twice:
-- The first time is from an arbitrary node to find the furthest node from it.
-- The second finds the furthest node from the return of the first search.
-- This calculates the 2 nodes furthest from each other (connection-wise, not tile-wise).
-- These 2 nodes are the start and end nodes for this dungeon.
function Dungeon:SelectEndpoints()
    local edges = self.graph:edges()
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
            longest_size = path:size()
            furthest_node = i
        end
    end

    self.rooms[furthest_node].end_node = true
    self.end_room = self.rooms[furthest_node]
end

local function get_biome_index(biomes, biome)
    for i, b in ipairs(biomes) do
        if b == biome then
            return i
        end
    end
end

-- Determines which room controls the connection
function Dungeon:SelectConnectionSettings(room1, room2)
    local idx1 = get_biome_index(self.biomes, room1.biome)
    local idx2 = get_biome_index(self.biomes, room2.biome)

    if not idx1 or not idx2 or idx1 == idx2 then
        return false
    end

    local boundaries = self.biome_split.boundaries
    local boundary = boundaries and boundaries[math.min(idx1, idx2)]
    local source = boundary and boundary.connection_source
    source = source and source.connection_source

    local use_later_biome = source == "next_biome"
    return use_later_biome == (idx1 < idx2)
end

function Dungeon:ConnectRooms()
    for _, branch in pairs(self.graph:edges():enumerate()) do
        local room1 = self.rooms[branch:from()]
        local room2 = self.rooms[branch:to()]
        local walls_removed = room1:ConnectTo(room2, self:SelectConnectionSettings(room1, room2))

        if not walls_removed then
            return false
        end

        if walls_removed ~= true then
            if #walls_removed.self > 0 and #walls_removed.self < 3 then
                for _, tile in ipairs(walls_removed.self) do
                    tile.door = true
                end
            end

            if #walls_removed.other > 0 and #walls_removed.other < 3 then
                for _, tile in ipairs(walls_removed.other) do
                    tile.door = true
                end
            end
        end
    end

    return true
end

-- Checks each tile in the dungeon, and if it is an empty floor, rolls each of
-- its biome's floordecor groups and places a decoration from the first one that succeeds.
function Dungeon:Decorate()
    for x = 1, self.grid.width do
        for y = 1, self.grid.height do
            local tile = self.grid:GetTile(x, y)

            if tile.floor and not tile.wall and tile.biome and tile.biome.floordecor then
                for _, group in ipairs(tile.biome.floordecor) do
                    local chance = group.probability and table.getrange(group.probability) or 0

                    if group.decorations and math.random() * 100 < chance then
                        local decor = table.getweighted(group.decorations)

                        if decor then
                            tile.decor = decor
                            break
                        end
                    end
                end
            end
        end
    end
end

function Dungeon:PopulateMobs()
    for x = 1, self.grid.width do
        for y = 1, self.grid.height do
            local tile = self.grid:GetTile(x, y)

            if tile.floor and not tile.wall and not tile.decor then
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

        for ix = -1, 1 do
            for iy = -1, 1 do
                if ix ~= 0 or iy ~= 0 then
                    local tile = self.grid:GetTile(n.x + ix, n.y + iy)

                    if tile then
                        table.insert(adj, tile)
                    end
                end
            end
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
        -- TODO: When a settings file is added to specify generation settings, allow these heuristics
        -- to be specified. Commented-out is Chebyshev, in-use is Manhattan. 
        -- Manhattan heuristics prefer not using diagonal movement.
        -- return math.max(math.abs(dest_node.x - n.x), math.abs(dest_node.y - n.y))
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
        if as_cost()(node) >= 777777 then
            return false
        end

        table.insert(self.path, Point(node.x, node.y))

        if node.decor then
            node.decor = nil
        elseif not node.prefab and (node.wall or not node.floor) then
            return false
        end
    end

    return true
end

function Dungeon:FillFloors()
    local room

    local function boundary(x, y)
        if self.grid:GetTile(x, y).wall or self.grid:GetTile(x, y).prefab then
            return true
        end

        return false
    end

    local function callback(x, y)
        local tile = self.grid:GetTile(x, y)
        tile.floor = true
        tile.biome = room.biome
        tile:AssignRoom(room.roomid)
    end

    local function node_visited(x, y)
        return self.grid:GetTile(x, y).floor
    end

    for _, r in ipairs(self.rooms) do
        if not r.prefab and r.ready_for_fill then
            local center = r:GetCenter()

            room = r
            require("tools.floodfill")(self.width, self.height, center.x, center.y,
                                        boundary, callback, true, true, node_visited)
            r.ready_for_fill = false
        end
    end
end

function Dungeon:AddFeatures()
    for biome in pairs(self.features) do
        local rooms = {}

        for _, room in pairs(self.rooms) do
            if room.biome == biome and self.start_room ~= room.roomid and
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
                            print("Failed to place required feature: " .. feature.file_path)
                            return false
                        end
                    end
                end
            end
        end
    end

    return true
end

function Dungeon:CompactRooms()
    for _, room in ipairs(self.rooms) do
        room:Compact()
    end
end

function Dungeon:PlaceRooms()

    for _, room in ipairs(self.rooms) do
        if not room:PlaceOnGrid(self.grid) then
            print("Unable to place room " .. tostring(room.roomid) .. " at position: " .. tostring(room.pos))
            return false
        end
    end

    self.rooms_placed = true
    return true
end
