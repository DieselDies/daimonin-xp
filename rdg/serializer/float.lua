local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local Float = Class({})

function Float.new(data)
    local value = ffi.new("float[1]")
    value[0] = data and data.default or 0.0
    return value
end

function Float:Setup(base, name, data)
    if base[name] == nil then
        base[name] = Float(data)
    end
end

function Float:Process(ref, name, data)
    local min = ffi.new("float[1]")
    local max = ffi.new("float[1]")
    min[0] = data.min
    max[0] = data.max

    imgui.SliderScalar(name, imgui.ImGuiDataType_Float, ref, min, max, "%.3f")
    tooltip(data)
end

function Float:Load(base, obj, def)
    base[0] = obj
end

function Float:Save(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] = " .. tostring(obj[0]) .. ",\n"
    return str
end

return Float
