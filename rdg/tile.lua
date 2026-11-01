require("conf")
require("tools.delaunay")

--------------------------------------------------
-- Class declaration
--------------------------------------------------
Tile = {}

setmetatable(Tile,
{
    __call = function(t, ...)
        return t:new(...)
    end,

    __index = Point,
})

--------------------------------------------------
-- Public functions
--------------------------------------------------

function Tile:new(x, y)
    local tile = {}

    setmetatable(tile, self)
    self.__index = self

    for k, v in pairs(Point) do
        if not rawget(self, k) and k:match("^__") then
            self[k] = v
        end
    end

    tile.rooms = {}
    tile.x = x
    tile.y = y

    return tile
end

function Tile:Clear()
    self = Tile(self.x, self.y)
end

function Tile:SetBiome(biome)
    self.biome = biome
end

function Tile:AddPrefab(prefab)
    if self.prefab == nil then
        self.prefab = {}
    end

    for attr, val in pairs(prefab) do
        if self[attr] ~= nil or attr == "blocked" then
            self[attr] = val
        end
    end

    table.insert(self.prefab, prefab)
end

function Tile:MatchFeature(other)
    if other.prefab then
        for _, obj in ipairs(other.prefab) do
            if obj.wall ~= self.wall then
                return false
            end

            if obj.door ~= self.door then
                return false
            end
        end
    else
        if self.wall or self.door or self.prefab then
            return false
        end
    end

    if self.wall ~= other.wall then
        return false
    end

    if self.door ~= other.door then
        return false
    end

    -- If a tile has a floormask but not a floor, allow the generation
    -- to pick the floor tile.
    if other.floor and not self.floor then
        return false
    end

    return true
end

function Tile:AssignRoom(roomid)
    for i = 1, #self.rooms do
        if self.rooms[i] == roomid then
            return
        end
    end

    table.insert(self.rooms, roomid)
end

function Tile:CheckRooms(exclude)
    local rooms = {}

    for _, roomid in ipairs(self.rooms) do
        local excluded = false

        for _, ex in ipairs(exclude) do
            if ex == roomid then
                excluded = true
                break
            end
        end

        if not excluded then
            table.insert(rooms, roomid)
        end
    end

    return rooms
end

function Tile:CopyTo(other)
    for k, v in pairs(self) do
        if type(k) ~= "function" and k ~= "x" and k ~= "y" then
            other[k] = v
        end
    end
end
