local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local IntRange = Class({})

function IntRange.new(data)
    local default = data and data.default or 0
    return {
        min = ffi.new("int[1]", default),
        max = ffi.new("int[1]", default),
    }
end

function IntRange:Setup(base, name, data)
    if base[name] == nil then
        base[name] = IntRange(data)
    end
end

function IntRange:Process(ref, name, data)
    imgui.DragIntRange2(name, ref.min, ref.max, 0.05, data.min, data.max, "Min: %d", "Max: %d")
    tooltip(data)
end

function IntRange:Load(base, obj, def)
    if base.min ~= nil then
        base.min[0] = obj[1]
    end
    if base.max ~= nil then
        base.max[0] = obj[2]
    end
end

function IntRange:Save(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] = {" .. tostring(obj.min[0]) ..
        ", " .. tostring(obj.max[0]) .. "},\n"
    return str
end

return IntRange
