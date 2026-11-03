local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local String = Class({})

function String.new(data)
    local value = ffi.new("char[128]")
    if data and data.default ~= nil then
        ffi.copy(value, data.default)
    end
    return value
end

function String:Setup(base, name, data)
    if base[name] == nil then
        base[name] = String(data)
    end
end

function String:Process(ref, name, data)
    imgui.InputText(name, ref, 128)
    tooltip(data)
end

function String:Load(base, obj, def)
    ffi.copy(base, obj)
end

function String:Save(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] = \"" .. ffi.string(obj) .. "\",\n"
    return str
end

return String
