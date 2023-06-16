local imgui = require("cimgui")
local ffi = require("ffi")

Template = {}
Template.__index = Template
Template.handlers = {}
Template.setups = {}
Template.loaders = {}
Template.savers = {}

setmetatable(Template,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function Template.new(definition)
    assert(definition ~= nil, "Template definition file cannot be nil")

    local self = setmetatable({}, Template)
    self.__index = self
    self._definition = require(definition)
    require("serializer.basetypes")(Template)
    require("defs.daimonin.gameobject")(Template)

    return self
end

function Template:Draw()
    self.handlers["object"](self, self._definition)
end

function Template:Save(descriptor)
    local savestring = descriptor .. " = \n    "
    local tabcount = 1

    savestring = savestring .. "{\n"
    savestring = self.savers["object"](savestring, self, self._definition)
    savestring = savestring .. "    },\n"
    
    return savestring
end

function Template:Load(data)
    assert(data and type(data) == "table", "Invalid format for template data")

    self.loaders["object"](self, data, self._definition)
end

function Template:Clear()
    for k in pairs(self) do
        if string.sub(k, 1, 1) ~= "_" then
            self[k] = nil
        end
    end
end