local bresenham = require("tools.bresenham")
local Edge = require("tools.delaunay").Edge
require("tools.table_ext")

local function get_connection_length(path)
    local length = 0

    for i = 1, #path - 1 do
        length = length + math.abs(path[i + 1].x - path[i].x) +
            math.abs(path[i + 1].y - path[i].y)
    end

    return length
end

return function(src_room, dest_room, conn_pts, width)
    if not conn_pts or #conn_pts < 1 then
        print("Insufficient connection points between rooms:", src_room.roomid, dest_room.roomid)
        return nil
    end

    local even = (width % 2 == 0) and true or false
    local tiles = {}
    local fail = false
    local walls_removed = {self = {}, other = {}}

    local function fill_tile(src, dest, x, y, clear_wall)
        if x < 1 or y < 1 or x >= src_room.grid.width or y >= src_room.grid.height then
            fail = true
            return 0
        end

        local tile = src_room.grid:GetTile(x, y)

        if tiles[x] == nil then
            tiles[x] = {}
        end

        if tiles[x][y] == nil then
            tiles[x][y] = {wall = tile.wall, floor = tile.floor, corridor = tile.corridor, prefab = tile.prefab}
        end

        if tile.prefab then
            if tile.connector == "noconnect" then
                print("Attempted to connect to prefab room at incompatible location.")
                fail = true
                return 0
            else
                if clear_wall and tile.connector == "connectable_wall" then
                    tile.prefab = nil
                end
            end
        end

        if tile.floor then
            if tile.corridor then
                if not tile.corridor[src_room.roomid] and not src_room.biome.allow_corridor_intersection then
                    print("Attempted to generate corridor between rooms " .. tostring(src_room.roomid) .. " and " ..
                        tostring(dest_room.roomid) ..
                        " which intersected another corridor, which isn't allowed in this biome.")
                    fail = true
                    return 0
                end
            elseif not (tile.wall and not clear_wall and tiles[tile.x][tile.y].wall) then
                local collisions = tile:CheckRooms({src_room.roomid, dest_room.roomid})

                if #collisions > 0 then
                    print("Attempted to generate corridor between rooms " .. tostring(src_room.roomid) .. " and " ..
                        tostring(dest_room.roomid) .. " which intersected another room: " .. table.unpack(collisions))

                    fail = true
                    return 0
                end
            end
        end

        tile.floor = true
        tile.corridor = {[src_room.roomid] = true, [dest_room.roomid] = true}

        if tile.wall and clear_wall then
            tile.wall = false

            if src_room:ContainsPoint(tile) then
                table.insert(walls_removed.self, tile)
            elseif dest_room:ContainsPoint(tile) then
                table.insert(walls_removed.other, tile)
            end
        end

        if not tile.biome then
            if tile:dist2(src) < tile:dist2(dest) then
                tile.biome = src_room.biome
            else
                tile.biome = dest_room.biome
            end
        end

        return 0
    end

    local function undo_changes()
        for x, tx in pairs(tiles) do
            for y, o_tile in pairs(tx) do
                local tile = src_room.grid:GetTile(x, y)

                tile.wall = o_tile.wall
                tile.floor = o_tile.floor
                tile.corridor = o_tile.corridor
                tile.prefab = o_tile.prefab
            end
        end

        walls_removed = {self = {}, other = {}}
        tiles = {}
        fail = false
    end

    local function fill_corridor(x, y, _, src, dest, double_dir)
        local radius = math.floor((width - 0.5) / 2)
        local clear_wall = true
        local x2, y2
        local double = false

        if even then
            if math.abs(src.x - dest.x) > math.abs(src.y - dest.y) then
                y2 = y + double_dir
                x2 = x
                double = true
            elseif math.abs(src.x - dest.x) < math.abs(src.y - dest.y) then
                x2 = x + double_dir
                y2 = y
                double = true
            end
        end

        fill_tile(src, dest, x, y, clear_wall)
        if fail then
            return false
        end

        if double then
            fill_tile(src, dest, x2, y2, clear_wall)
            if fail then
                return false
            end
        end

        for i = 1, radius do
            if i == radius then
                clear_wall = false
            end

            for ix = -1, 1 do
                for iy = -1, 1 do
                    if ix ~= 0 or iy ~= 0 then
                        fill_tile(src, dest, x + i * ix, y + i * iy, clear_wall)

                        if double then
                            fill_tile(src, dest, x2 + i * ix, y2 + i * iy, clear_wall)
                        end

                        if fail then
                            return false
                        end
                    end
                end
            end
        end

        return true
    end

    local successes = 0
    local success = false
    local src, dest

    if src_room.biome.corridor_style.minimize_corridor_length then
        table.sort(conn_pts, function(a, b)
            if #a ~= #b then
                return #a < #b
            end

            return get_connection_length(a) < get_connection_length(b)
        end)
    else
        table.sort(conn_pts, function(a, b) return #a < #b end)
    end

    for i = 1, #conn_pts do
        for j = 1, #conn_pts[i] - 1 do
            local dir = (math.random() < 0.5) and -1 or 1
            src = conn_pts[i][j]
            dest = conn_pts[i][j + 1]

            if j == #conn_pts[i] - 1 then
                dir = -1
            elseif j == 1 then
                dir = 1
                local delta_x = math.abs(src.x - dest.x)
                local delta_y = math.abs(src.y - dest.y)

                if (delta_x > delta_y and dest.x < src.x) or
                    delta_y > delta_x then
                    dir = -1
                end
            end

            table.insert(src_room.corridors, Edge(src, dest))

            if bresenham.line(src.x, src.y, dest.x, dest.y, fill_corridor, src, dest, dir) then
                successes = successes + 1
            end
        end

        if successes == #conn_pts[i] - 1 then
            success = true
            break
        else
            undo_changes()
            successes = 0
        end
    end

    if fail or not success then
        print("Unable to connect rooms " .. src_room.roomid .. " and " .. dest_room.roomid .. ".")
        return nil
    end

    for x, v in pairs(tiles) do
        for y in pairs(v) do
            local neighbors = src_room.grid:CheckNeighbors(x, y, {"floor", "prefab"})

            if #neighbors < 8 then
                src_room.grid:GetTile(x, y).wall = true
            end
        end
    end

    return walls_removed
end
