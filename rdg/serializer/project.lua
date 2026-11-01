require("tools.template")

Project = {}
Project.__index = Project

setmetatable(Project,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function Project.new()
    local self = setmetatable({}, Project)
    self.__index = self

    self.generation = Template("defs.dungeon")
    self.filename = nil

    return self
end

function Project:Load(filename)
    if not filename or not love.filesystem.getInfo(filename) then
        print("File " .. tostring(filename) .. " does not exist!")
        return
    end

    local data = assert(loadfile(filename))()
    self.generation = Template("defs.dungeon")
    self.generation:Load(data)
    self.filename = filename
end

function Project:New()
    self.generation:Clear()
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
    io.write(self.generation:Save())
    io.write("}\n")
    io.close(file)

    self.filename = filename
end

function Project:Convert()
    local generation = self.generation:Save()

    if generation == "" then
        return nil
    end

    return loadstring("return {" .. generation .. "}")()
end