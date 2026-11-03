local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Float = require("serializer.float")
local Class = require("serializer.class")
local FeatureDistribution = Class({})

function FeatureDistribution.new()
    return {_temp = ffi.new("char[128]")}
end

function FeatureDistribution:Setup(base, name)
    if base[name] == nil then
        base[name] = FeatureDistribution()
    end
end

function FeatureDistribution:Process(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        imgui.InputText(name, ref._temp, 128)
        imgui.SameLine()

        if imgui.Button("Add") and ref._temp[0] ~= 0 then
            local key = {file_path = ffi.new("char[128]")}
            ffi.copy(key.file_path, ref._temp, 128)

            for k, v in pairs(data.parameters) do
                if data.parameters[k].type ~= nil and
                    Template.setups[data.parameters[k].type] ~= nil then
                    Template.setups[data.parameters[k].type](key, k, v)
                end
            end

            ref[key] = ffi.new("float[1]")
            ref[key][0] = 0.0
            ref._temp[0] = 0
        end

        tooltip(data)
        local remove = nil
        local num_features = 0
        for k, v in pairs(ref) do
            if k ~= "_temp" then
                num_features = num_features + 1
                data.min = 0
                data.max = 1
                Float:Process(ref[k], ffi.string(k.file_path) .. " <" ..
                    tostring(num_features) .. ">", data)
                imgui.SameLine()
                if imgui.Button("Remove##" .. tostring(k)) then
                    remove = k
                else
                    if imgui.TreeNodeEx_Str("<" .. tostring(num_features) .. ">") then
                        Template.handlers["object"](k, data.parameters)
                    end
                end
            end
        end

        if remove ~= nil then
            ref[remove] = nil
        end

        imgui.TreePop()
    end
end

function FeatureDistribution:Load(base, obj, def)
    for feature, odds in pairs(obj) do
        local temp_table = {}
        for k, v in pairs(feature) do
            if def.parameters[k] ~= nil then
                if Template.setups[def.parameters[k].type] ~= nil then
                    Template.setups[def.parameters[k].type](temp_table, k, def.parameters[k])
                end
                Template.loaders[def.parameters[k].type](temp_table[k], v, def.parameters[k])
            end
        end
        base[temp_table] = ffi.new("float[1]")
        base[temp_table][0] = odds
    end
end

function FeatureDistribution:Save(str, obj, key, def)
    str = tab(str) .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1

    for k, v in pairs(obj) do
        if type(k) == "table" then
            str = tab(str) .. "[{\n"
            tabcount = tabcount + 1
            str = Template.savers["object"](str, k, def.parameters)
            tabcount = tabcount - 1
            str = tab(str) .. "}] = " .. tostring(v[0]) .. ",\n"
        end
    end

    tabcount = tabcount - 1
    str = tab(str) .. "},\n"
    return str
end

return FeatureDistribution
