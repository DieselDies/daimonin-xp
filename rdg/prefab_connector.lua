require("tools.delaunay")

PrefabConnector = {}
PrefabConnector.__index = PrefabConnector

--------------------------------------------------
-- Public functions
--------------------------------------------------

function PrefabConnector:Create()
    local conn = {}
    conn.walls = {}
    conn.nodes = {}
    conn.num_connections = 0

    setmetatable(conn, self)
    return conn
end

function PrefabConnector:AddNode(id, pt)
    self.nodes[id] = pt
    self.num_connections = self.num_connections + 1
end

function PrefabConnector:AddWallConnection(id, pt)
    if not self.walls[id] then
        self.walls[id] = {pt}
    else
        self.walls[id][2] = pt
    end
end

function PrefabConnector:GetInteriorConnections()
    local first = nil
    local prev = nil
    local connections = {}

    for _, node in pairs(self.nodes) do
        if first == nil then
            first = node
        else
            table.insert(connections, {prev, node})
        end

        prev = node
    end

    table.insert(connections, {prev, first})

    return connections
end

function PrefabConnector:IterateConnections()
    return pairs(self.nodes) --{["walls"] = walls, ["nodes"] = nodes}
end

function PrefabConnector:Compensate(pos)
    for id, _ in pairs(self.walls) do
        self.walls[id][1].x = self.walls[id][1].x + pos.x
        self.walls[id][1].y = self.walls[id][1].y + pos.y
        self.walls[id][2].x = self.walls[id][2].x + pos.x
        self.walls[id][2].y = self.walls[id][2].y + pos.y
    end

    for id, _ in pairs(self.nodes) do
        self.nodes[id].x = self.nodes[id].x + pos.x
        self.nodes[id].y = self.nodes[id].y + pos.y
    end
end