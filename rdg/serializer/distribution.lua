local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Float = require("serializer.float")
local Class = require("serializer.class")
local Distribution = Class({})

local UNIFORM_KEY = "_uniform_distribution"

function Distribution.new()
    return {_temp = ffi.new("char[128]"), [UNIFORM_KEY] = ffi.new("bool[1]")}
end

function Distribution:Setup(base, name)
    if base[name] == nil then
        base[name] = Distribution()
    end
end

function Distribution:Process(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        imgui.InputText(name, ref._temp, 128)
        imgui.SameLine()

        if imgui.Button("Add") and ref._temp[0] ~= 0 then
            ref[ffi.string(ref._temp)] = ffi.new("float[1]")
            ref[ffi.string(ref._temp)][0] = 0.0
            ref._temp[0] = 0
        end

        tooltip(data)

        if ref[UNIFORM_KEY] == nil then
            ref[UNIFORM_KEY] = ffi.new("bool[1]")
        end
        imgui.Checkbox("uniform_distribution##" .. name, ref[UNIFORM_KEY])

        local uniform = ref[UNIFORM_KEY][0]
        local remove = nil
        local total = 0
        local num_elements = 0
        for k, v in pairs(ref) do
            if string.sub(k, 1, 1) ~= "_" then
                if uniform then
                    imgui.Text(k)
                else
                    Float:Process(ref[k], k, {min = data.min, max = data.max})
                    if ref[k][0] < 0 then
                        ref[k][0] = 0
                    else
                        num_elements = num_elements + 1
                    end
                    total = total + ref[k][0]
                end

                imgui.SameLine()
                if imgui.Button("Remove##" .. k) then
                    remove = k
                end
            end
        end

        if remove ~= nil then
            ref[remove] = nil
        end

        if total > 1 then
            local excess = (total - 1) / num_elements
            for k, v in pairs(ref) do
                if string.sub(k, 1, 1) ~= "_" and ref[k][0] > 0 then
                    ref[k][0] = ref[k][0] - excess
                end
            end
        end
        imgui.TreePop()
    end
end

function Distribution:Load(base, obj)
    for k, v in pairs(obj) do
        if k == UNIFORM_KEY then
            base[k] = ffi.new("bool[1]", v)
        else
            base[k] = ffi.new("float[1]", v)
        end
    end
end

function Distribution:Save(str, obj, key)
    str = tab(str) .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1

    if obj[UNIFORM_KEY] and obj[UNIFORM_KEY][0] then
        str = tab(str) .. "[\"" .. UNIFORM_KEY .. "\"] = true,\n"
    end

    for k, v in pairs(obj) do
        if type(k) == "string" and string.sub(k, 1, 1) ~= "_" then
            str = tab(str) .. "[\"" .. k .. "\"] = " .. tostring(v[0]) .. ",\n"
        end
    end

    tabcount = tabcount - 1
    str = tab(str) .. "},\n"
    return str
end

return Distribution
