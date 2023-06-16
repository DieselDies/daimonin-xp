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

    self.generation = Template("defs.default")
    self.filename = nil

    return self
end

function Project:Load(filename)
    if not filename or not love.filesystem.exists(filename) then
        print("File " .. tostring(filename) .. " does not exist!")
        return
    end

    local data = assert(loadfile(filename))()
    self.generation:Load(data.generation)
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
    io.write(self.generation:Save("generation"))
    io.write("}\n")
    io.close(file)

    self.filename = filename
end

function Project:Convert(project)
    require("imports." .. project .. ".dungeon")(self.generation, self.monsters)
end