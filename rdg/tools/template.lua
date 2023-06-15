local imgui = require("cimgui")
local ffi = require("ffi")

Template = {}
Template.__index = Template
Template.handlers = {}
Template.setups = {}
Template.loaders = {}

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

    local function dump(object)
        -- Don't change indentation if there's nothing in this table.
        local empty = true
        for k in pairs(object) do
            if string.sub(k, 1, 1) ~= "_" then
                empty = false
                break
            end
        end

        if not empty then
            savestring = savestring .. "{\n"
            tabcount = tabcount + 1
        else
            savestring = savestring .. "{},\n"
        end
        
        for k, v in pairs(object) do
            if string.sub(k, 1, 1) ~= "_" then
                for i = 1, tabcount do
                    savestring = savestring .. "    "
                end

                if type(k) ~= 'number' then k = '"'..k..'"' end
    
                if type(v) == "cdata" then
                    if string.find(tostring(v), "<char %[%d*%]>") ~= nil then
                        savestring = savestring .. '[' .. k .. '] = "' .. ffi.string(v) .. '",\n'
                    else
                        savestring = savestring .. '[' .. k .. '] = ' .. v[0] .. ',\n'
                    end
                else
                    savestring = savestring .. '['..k..'] = '
                    dump(v)
                end
            end
        end

        if not empty then
            tabcount = tabcount - 1
            for i = 1, tabcount do
                savestring = savestring .. "    "
            end
            savestring = savestring .. "},\n"
        end
    end

    dump(self)
    savestring = savestring:sub(1, -3)
    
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