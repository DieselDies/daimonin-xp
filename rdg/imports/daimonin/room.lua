require("grid")
require("prefab_connector")
local delaunay = require("tools.delaunay")

local function parse_connection(width, height, file, connector)
    local x = 1
    local y = 1
    local name = nil
    local angle = nil
    local tmp_x, tmp_y, tmp_w, tmp_angle, tmp_name
    local corridor_width = nil

    for line in file:lines() do
        -- Name should be a string which is unique to each connection on a prefab.
        -- Weight should share a name with the "connection" meta-object, and is later used
        --   to cast rays in the <weight> direction to determine if this room is capable of
        --   colliding with its neighbor
        -- X and Y are the midpoint of this entrance/exit on the room
        -- W is the width of the corridor.
        _, _, tmp_name = string.find(line, "^name (.+)$")
        _, _, tmp_angle = string.find(line, "^weight (%d+)$")
        _, _, tmp_x = string.find(line, "^x (%d+)$")
        _, _, tmp_y = string.find(line, "^y (%d+)$")
        _, _, tmp_w = string.find(line, "^nrof (%d+)$")

        if tmp_name ~= nil then
            name = tmp_name
        end

        if tmp_angle ~= nil then
            angle = math.rad(tonumber(tmp_angle))
        end

        if tmp_x ~= nil then
            x = tonumber(tmp_x) + 1
        end

        if tmp_y ~= nil then
            y = tonumber(tmp_y) + 1
        end

        if tmp_w ~= nil then
            corridor_width = tmp_w
        end

        if line == "end" then
            break
        end
    end

    if name ~= nil then
        local point = delaunay.Point(x, y)

        if corridor_width == nil then
            connector:AddWallConnection(name, point)
        else
            point.width = corridor_width
            point.angle = angle
            connector:AddNode(name, point)
        end
    end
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
            width = tonumber(tmp_width)
        end

        if tmp_height ~= nil then
            height = tonumber(tmp_height)
        end
    end

    return width, height
end

local function parse_object(file, arch)
    local arch_tmp = string.sub(arch, 6)

    if not Archetypes[arch_tmp] then
        while true do
            local line = file:read("*line")

            if line == "end" then
                break
            end
        end

        print("Unknown archetype: " .. arch)
        return nil
    end

    local object = {def = arch .. "\n", children = {},
        type = Archetypes[arch_tmp].type}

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
            if not object.type and Archetypes[arch_tmp] then
                object.type = Archetypes[arch_tmp].type
            end

            if object.type == 81 then
                object.mob = true
            elseif object.type == 71 then
                object.floor = true

                if object.terrain_type == nil then
                    if Archetypes[arch_tmp].terrain_type ~= 1 then
                        object.blocked = true
                    end
                elseif object.terrain_type ~= 1 then
                    object.blocked = true
                end
            elseif object.type == 77 then
                object.wall = true
            elseif object.type == 28 then
                object.decor = true
            end

            return object
        elseif string.find(line, "x %d+") ~= nil then
            local tmp_x
            _, _, tmp_x = string.find(line, "^x (%d+)$")
            object.x = tonumber(tmp_x) + 1
        elseif string.find(line, "y %d+") ~= nil then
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

function Room.LoadRoomData(filename)
    local file = io.open(filename, "r")
    local grid
    local connector = PrefabConnector:Create()

    if not file then
        print("Error opening file: " .. filename)
        return nil
    end

    for line in file:lines() do
        if line == "arch map" then
            local width, height = parse_map_data(file)
            grid = Grid:Create(width, height)
        elseif line == "arch arch_misc" then
            parse_connection(grid.width, grid.height, file, connector)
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

            grid:GetTile(object.x, object.y):AddPrefab(object)
        end
    end

    file:close()
    return grid, connector
end