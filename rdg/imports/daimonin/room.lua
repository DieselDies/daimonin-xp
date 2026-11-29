require("grid")

local function parse_connection(file)
    local x = 1
    local y = 1
    local tmp_x, tmp_y

    for line in file:lines() do
        _, _, tmp_x = string.find(line, "^x (%d+)$")
        _, _, tmp_y = string.find(line, "^y (%d+)$")

        if tmp_x ~= nil then
            x = tonumber(tmp_x) + 1
        end

        if tmp_y ~= nil then
            y = tonumber(tmp_y) + 1
        end

        if line == "end" then
            break
        end
    end

    return x, y
end

local function parse_map_data(file)
    local width = nil
    local height = nil

    for map_line in file:lines() do
        if map_line == "end" then
            break
        end

        local tmp_width, tmp_height

        _, _, tmp_width = string.find(map_line, "^width (%d+)$")
        _, _, tmp_height = string.find(map_line, "^height (%d+)$")

        if tmp_width ~= nil then
            width = tonumber(tmp_width) - 1
        end

        if tmp_height ~= nil then
            height = tonumber(tmp_height) - 1
        end
    end

    return width, height
end

local function parse_object(file, arch)
    local arch_tmp = string.sub(arch, 6)
    local object = {def = arch .. "\n", children = {}}

    if Game.objects[arch_tmp] then
        object.type = Game.objects[arch_tmp].type
    end

    for line in file:lines() do
        if line == "msg" then
            object.def = object.def .. line .. "\n"

            for msg_text in file:lines() do
                object.def = object.def .. msg_text .. "\n"

                if string.sub(msg_text, 1) == "endmsg" then
                    break
                end
            end
        elseif string.sub(line, 1, 5) == "arch " then
            table.insert(object.children, parse_object(file, line))
        elseif line == "end" then
            if not object.type and Game.objects[arch_tmp] then
                object.type = Game.objects[arch_tmp].type
            end

            if object.type == 81 then
                object.mob = true
            elseif object.type == 71 then
                object.floor = true

                if object.terrain_type == nil then
                    if Game.objects[arch_tmp].terrain_type ~= 1 then
                        object.blocked = true
                    end
                elseif object.terrain_type ~= 1 then
                    object.blocked = true
                end
            elseif object.type == 77 then
                object.wall = true
            elseif object.type == 20 then
                object.door = true
            elseif object.type == 28 then
                object.decor = true
            end

            return object
        elseif string.find(line, "^x %d+$") ~= nil then
            local tmp_x
            _, _, tmp_x = string.find(line, "^x (%d+)$")
            object.x = tonumber(tmp_x) + 1
        elseif string.find(line, "^y %d+$") ~= nil then
            local tmp_y
            _, _, tmp_y = string.find(line, "^y (%d+)$")
            object.y = tonumber(tmp_y) + 1
        else
            local objtype
            _, _, objtype = string.find(line, "^type (%d+)$")
            object.type = tonumber(objtype)
            object.def = object.def .. line .. "\n"
        end
    end

    print("Reached EOF while parsing object: " .. arch)
    return nil
end

function Room.LoadRoomData(filename, biome)
    local file = io.open(filename, "r")
    local grid

    if not file then
        print("Error opening file: " .. filename)
        return nil
    end

    if not Game:LoadObjects() then
        print("Cannot import room without object data.")
        return nil
    end

    for line in file:lines() do
        local tile = nil

        if line == "arch map" then
            local width, height = parse_map_data(file)
            grid = Grid:Create(width, height)
        -- Connectable objects represent a tile which can have a corridor connected to it.
        -- Corridor generation will end once all points on a corridor intersect a connectable tile.
        elseif line == "arch procedural_connectable" then
            tile = grid:GetTile(parse_connection(file))
            tile.connector = "connectable"
        -- A connectable wall is the same as above, except all of this tile's prefab data will be overwritten
        -- by the corridor's tile data.
        elseif line == "arch procedural_connectable_wall" then
            tile = grid:GetTile(parse_connection(file))
            tile.connector = "connectable_wall"
        -- If any point on the corridor collides with a noconnect tile, the connection will fail.
        elseif line == "arch procedural_noconnect" then
            tile = grid:GetTile(parse_connection(file))
            tile.connector = "noconnect"
        elseif string.sub(line, 1, 5) == "arch " then
            local object = parse_object(file, line)

            if object == nil then
                print("Error parsing object: " .. line .. " in file: " .. filename)
                return nil
            end

            if not object.x then
                object.x = 1
            end

            if not object.y then
                object.y = 1
            end

            tile = grid:GetTile(object.x, object.y)
            tile:AddPrefab(object)
        end

        if tile then
            tile:SetBiome(biome)
        end
    end

    file:close()
    return grid
end