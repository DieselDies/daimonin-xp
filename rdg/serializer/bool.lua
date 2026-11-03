local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local Bool = Class({})

function Bool.new(data)
    local value = ffi.new("bool[1]")
    value[0] = data and data.default or false
    return value
end

function Bool:Setup(base, name, data)
    if base[name] == nil then
        base[name] = Bool(data)
    end
end

function Bool:Process(ref, name, data)
    imgui.Checkbox(name, ref)
    tooltip(data)
end

function Bool:Load(base, obj, def)
    base[0] = obj
end

function Bool:Save(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] = " .. tostring(obj[0]) .. ",\n"
    return str
end

return Bool
