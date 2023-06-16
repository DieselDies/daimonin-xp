-- Read the input file and return the contents as a string.
local function read_archetypes(filepath)
    local f = io.open(filepath, "r")
    local s = f:read("*all")
    f:close()
    return s
end

-- Parse the file at filepath and return a table of archetypes.
-- TODO: Properly handle msg/endmsg
function parse_archetypes(filepath)
    local archetypes = {}
    local file = read_archetypes(filepath)

    for archetype, data in string.gmatch(file, "Object ([%w_-]+)\n(.-)\nend\n") do
        archetypes[archetype] = {}
        for key, value in string.gmatch(data, "([%w_-]+) (.-)\n") do
            archetypes[archetype][key] = tonumber(value) or value
        end
    end

    return archetypes
end
