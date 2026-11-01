
GameData = {}
GameData.__index = GameData

setmetatable(GameData,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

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

function GameData.new(object_path, image_path, image_data_path, autojoin_path)
    local self = setmetatable({}, GameData)
    self.__index = self

    self.object_path = tostring(object_path)
    self.image_path = tostring(image_path)
    self.image_data_path = tostring(image_data_path)
    self.autojoin_path = tostring(autojoin_path)

    return self
end

-- TODO: Implement these in project-specific files
-- TODO: Properly handle msg/endmsg
function GameData:LoadObjects()
    if self.objects ~= nil then
        return true
    end

    print("Loading game objects...")
    local file = read_archetypes(self.object_path)
    self.objects = {}

    if not file then
        print("Could not load game objects from path: " .. self.object_path)
        return false
    end

    for object, data in string.gmatch(file, "Object (%S+)\n(.-)\nend\n") do
        self.objects[object] = {arch = object}
        for key, value in string.gmatch(data, "([%w_-]+) (.-)\n") do
            self.objects[object][key] = tonumber(value) or value
        end
    end

    return true
end

function GameData:LoadImages()
    if self.images ~= nil then
        return true
    end

    print("Loading image data...")
    local file = io.open("facetree", "r")
    self.images = {}

    if file == nil then
        print("Could not load image data from path: " .. self.image_path)
        return false
    end

    local lines = file:lines()

    for line in lines do
        local id = string.match(line, ".+/(.+)")
        local path = self.image_path .. line .. ".png"

        -- TODO: Make file path configurable
        if love.filesystem.getInfo(path) == nil then
            print("File not found: " .. path)
        else
            self.images[id] = love.graphics.newImage(path)
        end
    end

    return true
end

function GameData:LoadAutojoin()
    if self.autojoin ~= nil then
        return true
    end

    print("Loading AutoJoin definitions...")
    local input = io.open(self.autojoin_path, "r")
    self.autojoin = {}
    self.autojoin_objects = {}

    if input == nil then
        print("Could not load autojoin data from path: " .. self.autojoin_path)
        return false
    end

    local lines = input:lines()

    for line in lines do
        if line == "start" then
            table.insert(self.autojoin, {})
        elseif string.sub(line, 1, 1) == "#" then
            -- do nothing
        elseif string.match(line, "%S+") then
            table.insert(self.autojoin[#self.autojoin], line)
            self.autojoin_objects[line] = #self.autojoin
        end
    end

    return true
end