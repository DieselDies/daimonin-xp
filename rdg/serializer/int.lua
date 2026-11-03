local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local Int = Class({})

function Int.new(data)
    local value = ffi.new("int[1]")
    value[0] = data and data.default or 0
    return value
end

function Int:Setup(base, name, data)
    if base[name] == nil then
        base[name] = Int(data)
    end
end

function Int:Process(ref, name, data)
    local min = ffi.new("int[1]", data.min)
    local max = ffi.new("int[1]", data.max)
    local inc = data.increment or 1

    imgui.SliderScalar(name, imgui.ImGuiDataType_S32, ref, min, max, "%d")
    tooltip(data)

    ref[0] = math.floor(ref[0] / inc + 0.5) * inc
end

function Int:Load(base, obj, def)
    base[0] = obj
end

function Int:Save(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. tostring(key) .. "\"] = " .. tostring(obj[0]) .. ",\n"
    return str
end

return Int
