require("tools.template")

Project = {}
Project.__index = Project

setmetatable(Project,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function Project.new(filename)
    local self = setmetatable({}, Project)
    self.__index = self
    self.template = Template("defs.dungeon")

    if filename then
        self:Load(filename)
    end

    return self
end

function Project:Load(filename)
    if not filename or not love.filesystem.getInfo(filename) then
        print("File " .. tostring(filename) .. " does not exist!")
        return
    end

    local data = assert(loadfile(filename))()
    if data.biome_split then
        if data.biome_split.length == nil and data.length ~= nil then
            data.biome_split.length = data.length
        end
        if type(data.biome_split.length) == "number" then
            data.biome_split.length = {data.biome_split.length, data.biome_split.length}
        end
        data.length = nil
    end

    self.template = Template("defs.dungeon")
    self.template:Load(data)
    self.filename = filename
end

function Project:New()
    self.template:Clear()
    self.filename = nil
end

function Project:Save(filename)
    if not filename then
        filename = self.filename
    end

    if not filename then
        print("No filename specified!")
        return
    end

    local file = io.open(filename, "wb")
    io.output(file)
    io.write("return\n{\n    ")
    io.write(self.template:Save())
    io.write("}\n")
    io.close(file)

    self.filename = filename
end

function Project:Convert()
    local generation = self.template:Save()

    if generation == "" then
        return nil
    end

    return loadstring("return {" .. generation .. "}")()
end