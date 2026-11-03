local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local Gaussian = Class({})

function Gaussian.new(data)
    local defaults = data.default or {}
    return {
        skew = ffi.new("float[1]", defaults.skew or 0.5),
        weight = ffi.new("float[1]", defaults.weight or 1),
        min = ffi.new("float[1]", defaults.min or 0),
        max = ffi.new("float[1]", defaults.max or 1),
    }
end

function Gaussian:Setup(base, name, data)
    if base[name] == nil then
        base[name] = Gaussian(data)
    end
end

function Gaussian:Process(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        tooltip(data)
        imgui.SliderFloat("skew", ref.skew, 0, 1, "%.3f")
        tooltip(data, nil, "skew")
        imgui.SliderFloat("weight", ref.weight, 0, 1, "%.3f")
        tooltip(data, nil, "weight")
        imgui.SliderFloat("min", ref.min, 0, 1, "%.3f")
        tooltip(data, nil, "min")
        imgui.SliderFloat("max", ref.max, 0, 1, "%.3f")
        tooltip(data, nil, "max")
        imgui.TreePop()
    else
        tooltip(data)
    end
end

function Gaussian:Load(base, obj)
    base.skew[0] = obj.skew
    base.weight[0] = obj.weight
    base.min[0] = obj.min
    base.max[0] = obj.max
end

function Gaussian:Save(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1
    str = tab(str) .. "[\"skew\"] = " .. tostring(obj.skew[0]) .. ",\n"
    str = tab(str) .. "[\"weight\"] = " .. tostring(obj.weight[0]) .. ",\n"
    str = tab(str) .. "[\"min\"] = " .. tostring(obj.min[0]) .. ",\n"
    str = tab(str) .. "[\"max\"] = " .. tostring(obj.max[0]) .. ",\n"
    tabcount = tabcount - 1
    str = tab(str) .. "},\n"
    return str
end

return Gaussian
