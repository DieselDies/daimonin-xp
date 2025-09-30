-- Read the input file and return the contents as a string.
local function read_archetypes(filepath)
    local f = io.open(filepath, "r")

    if f == nil then
        return
    end

    local s = f:read("*all")
    f:close()
    return s
end

-- Parse the file at filepath and return a table of archetypes.
-- TODO: Properly handle msg/endmsg
function parse_archetypes(filepath)
    local archetypes = {}
    local file = read_archetypes(filepath)

    for archetype, data in string.gmatch(file, "Object (%S+)\n(.-)\nend\n") do
        archetypes[archetype] = {arch = archetype}
        for key, value in string.gmatch(data, "([%w_-]+) (.-)\n") do
            archetypes[archetype][key] = tonumber(value) or value
        end
    end

    return archetypes
end

function LoadImageData()
    local images = {}
    local input = io.open("facetree", "r")

    if input == nil then
        return
    end

    local lines = input:lines()

    for line in lines do
        local id = string.match(line, ".+/(.+)")

        -- TODO: Make file path configurable
        if love.filesystem.getInfo("arch" .. line .. ".png") == nil then
            print("File not found: " .. "arch" .. line .. ".png")
        else
            images[id] = love.graphics.newImage("arch" .. line .. ".png")
        end
    end

    return images
end

Autojoin = {}
AutojoinArches = {}

function LoadAutojoin(filepath)
    local input = io.open(filepath, "r")

    if input == nil then
        return
    end

    local lines = input:lines()

    for line in lines do
        if line == "start" then
            table.insert(Autojoin, {})
        elseif string.sub(line, 1, 1) == "#" then
            -- do nothing
        elseif string.match(line, "%S+") then
            table.insert(Autojoin[#Autojoin], line)
            AutojoinArches[line] = #Autojoin
        end
    end
end