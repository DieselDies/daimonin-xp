require("dungeon")
require("grid")
local delaunay = require("tools.delaunay")

local function parse_connection(width, height, file, connections)
    local x = 0
    local y = 0
    local tmp_x
    local tmp_y
    local tmp_w
    local corridor_width = nil

    for line in file:lines() do
        _, _, tmp_x = string.find(line, "^x (%d+)$")
        _, _, tmp_y = string.find(line, "^y (%d+)$")
        _, _, tmp_w = string.find(line, "^nrof (%d+)$")

        if tmp_x ~= nil then
            x = tonumber(tmp_x)
        end

        if tmp_y ~= nil then
            y = tonumber(tmp_y)
        end

        if tmp_w ~= nil then
            corridor_width = tmp_w
        end

        if line == "end" then
            break
        end
    end

    local theta = math.atan2(height / 2 - y, x - width / 2) + math.pi
    local point = delaunay.Point(x, y)
    point.width = corridor_width
    connections[theta] = point
    connections.nrof = connections.nrof + 1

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

function Room.LoadRoomData(filename)
    local file = io.open(filename, "r")
    local tile = ""
    local arch_recursion = 0
    local x = 0
    local y = 0
    local width = nil
    local height = nil
    local grid
    local connections = {nrof = 0}

    for line in file:lines() do
        if line == "arch map" then
            width, height = parse_map_data(file)
            grid = Grid:Create(width, height)
        elseif line == "arch arch_misc" and arch_recursion == 0 then
            parse_connection(width, height, file, connections)
        elseif string.sub(line, 1, 5) == "arch " then
            tile = tile .. line .. "\n"
            arch_recursion = arch_recursion + 1
        elseif string.sub(line, 1) == "end" then
            tile = tile .. line .. "\n"
            arch_recursion = arch_recursion - 1

            if arch_recursion == 0 then
                if grid[x] == nil then
                    grid[x] = {}
                end
                if grid[x][y] == nil then
                    grid[x][y] = {}
                end

                grid:GetTile(x, y):AddPrefabArch(tile)

                x = 0
                y = 0
                tile = ""
            end
        elseif string.sub(line, 1) == "msg" then
            tile = tile .. line .. "\n"
            
            for msg_text in file:lines() do
                tile = tile .. msg_text .. "\n"

                if string.sub(msg_text, 1) == "endmsg" then
                    break
                end
            end
        elseif string.find(line, "x %d+") ~= nil then
            local tmp_x
            _, _, tmp_x = string.find(line, "^x (%d+)$")
            x = tonumber(tmp_x)
        elseif string.find(line, "y %d+") ~= nil then
            local tmp_y
            _, _, tmp_y = string.find(line, "^y (%d+)$")
            y = tonumber(tmp_y)
        else
            tile = tile .. line .. "\n"
        end
    end

    file:flush()

    return grid, connections, width, height
end