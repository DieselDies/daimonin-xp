require("tools.delaunay")
local vary = require("tools.vary")

local Layout = {}
Layout.__index = Layout
setmetatable(Layout, 
{
    __call = function(l, ...)
        return l.new(...)
    end,
})

local function create_room(grid, parent, biome, angle)
    local x = 0
    local y = 0
    local width = table.getrange(biome.room_width)
    local height = table.getrange(biome.room_height)
    -- arbitrary value, higher means more directional granularity (dist^2)
    -- but too high means rooms may be generated further apart than their max separation magnitude
    local dist = 5

    if parent then
        local parent_center = parent:GetCenter()
        x = math.floor(parent_center.x + dist * math.cos(angle) - width / 2)
        y = math.floor(parent_center.y + dist * math.sin(angle) - height / 2)
    end

    local room = Room:Create(grid, x, y, width, height)
    room.biome = biome

    return room
end

function Layout.new(data)
    local self = setmetatable(data, Layout)

    self.__index = self
    return self
end

function Layout:NextRoom(grid, rooms, parent, biome)
    local angle = vary(self.travel_direction, math.pi / 4)
    local new_room = create_room(grid, rooms[parent], biome, angle)
    new_room.roomid = #rooms + 1

    if rooms[parent] then
        local collision = true
        local attempts = 0

        while collision and attempts <= 200 do
            collision = false
            attempts = attempts + 1

            if attempts == 200 then
                return nil
            end

            if biome.corridor_style.corridor_style == "monoaxial" then
                new_room:Separate(rooms[parent], angle, true)
            else
                new_room:Separate(rooms[parent], angle, false)
            end

            for i = 1, #rooms do
                if new_room:Intersects(rooms[i],
                        table.getrange(biome.separation_magnitude_x),
                        table.getrange(biome.separation_magnitude_y)) then
                    collision = true
                    break
                end

                -- Check if this generation would cause corridors to intersect.
                -- This will give occasional false negatives, but those will be rejected when
                -- corridors are filled in and this corridor already has tiles filled in.
                if not collision and i < #rooms then
                    local e1 = Edge(rooms[parent]:GetCenter(), new_room:GetCenter())
                    local e2 = Edge(rooms[i]:GetCenter(), rooms[i + 1]:GetCenter())

                    if e1:intersects(e2) then
                        return nil
                    end
                end
            end
        end
    end

    -- only thing that distinguishes a spiral from a line
    self.travel_direction = self.travel_direction + math.pi / 4

    return new_room
end

return Layout