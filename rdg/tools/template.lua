require("tools.data_store")

Template = {}
Template.__index = Template
Template.handlers = {}
Template.setups = {}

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
    self.definition = require(definition)
    require("serializer.basetypes")(Template)
    require("defs.daimonin.gameobject")(Template)

    return self
end

function Template:Draw()
    
    self.handlers["object"](self, self.definition)
end

function Template:Save()
    local ds = DataStore(ffi.string(self.name), nil, "saves")
    ds:Set("template", self)
    DataStore.Save(ffi.string(self.name), true)
end