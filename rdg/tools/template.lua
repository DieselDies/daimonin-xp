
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

    if type(definition) == "table" then
        self._definition = definition
    else
        self._definition = require(definition)
    end

    require("serializer.basetypes")(self)
    require("defs.daimonin.gameobject")(self)

    return self
end

function Template:GetName()
    local name = self.name and ffi.string(self.name) or ""

    if not name or name == "" then
        name = "<unnamed template>"
    end

    return name
end

function Template:Draw()
    self.handlers["object"](self, self._definition)
end

function Template:Save()
    return self.savers["object"]("", self, self._definition)
end

function Template:Load(data)
    assert(data and type(data) == "table",
        "Invalid format for template data: " .. tostring(data))

    self.loaders["object"](self, data, self._definition)
end

function Template:Clear()
    for k in pairs(self) do
        if string.sub(k, 1, 1) ~= "_" then
            self[k] = nil
        end
    end
end

function Template:ToDungeon()
    local text = self:Save()

    if text == "" then
        return nil
    end

    return loadstring("return {" .. text .. "}")()
end