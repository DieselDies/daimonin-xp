local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Float = require("serializer.float")
local String = require("serializer.string")
local Class = require("serializer.class")
local GameObject = Class({})

function GameObject.new()
    return {_temp = ffi.new("char[4096]")}
end

function GameObject:Setup(base, name)
    if base[name] == nil then
        base[name] = GameObject()
    end
end

local function pairs_by_keys(t, f)
    local keys = {}
    for key in pairs(t) do
        table.insert(keys, key)
    end
    table.sort(keys, f)

    local i = 0
    return function()
        i = i + 1
        if keys[i] ~= nil then
            return keys[i], t[keys[i]]
        end
    end
end

function GameObject:Process(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        local objects = {}
        for arch, object in pairs(Game.objects) do
            if tonumber(object.type) == tonumber(data.objtype) then
                objects[arch] = object
            end
        end

        if imgui.BeginCombo(name, ref._temp) then
            if objects ~= {} then
                for arch, obj in pairs_by_keys(objects) do
                    local selected = false
                    if ffi.string(ref._temp) == obj then
                        selected = true
                    end

                    if imgui.Selectable_Bool(arch, selected) then
                        ffi.copy(ref._temp, arch)
                    end
                end
            end
            imgui.EndCombo()
        end

        imgui.SameLine()
        if imgui.Button("Add") and ref._temp[0] ~= 0 then
            local key = {arch = ffi.string(ref._temp)}
            for k, v in pairs(Game.objects[ffi.string(ref._temp)]) do
                if data.attributes[k] ~= nil then
                    local attr = data.attributes[k]
                    attr.default = v
                    if Template.setups[attr.type] ~= nil then
                        Template.setups[attr.type](key, k, attr)
                    end
                end
            end

            ref[key] = ffi.new("float[1]")
            ref[key][0] = 0.0
            ref._temp[0] = 0
        end

        tooltip(data)
        local total = 0
        local num_elements = 0
        local remove = nil
        for k, v in pairs(ref) do
            if k ~= "_temp" then
                if imgui.Button("Remove##" .. tostring(k)) then
                    remove = k
                else
                    imgui.SameLine()
                    if imgui.TreeNodeEx_Str(k.arch) then
                        Float:Process(ref[k], "generation chance", data)
                        Template.handlers["object"](k, data.attributes)
                    end

                    if ref[k][0] < 0 then
                        ref[k][0] = 0
                    else
                        num_elements = num_elements + 1
                    end
                    total = total + ref[k][0]
                end
            end
        end

        if remove ~= nil then
            ref[remove] = nil
        end

        if total > 1 then
            local excess = (total - 1) / num_elements
            for k, v in pairs(ref) do
                if ref[k][0] > 0 then
                    ref[k][0] = ref[k][0] - excess
                end
            end
        end

        imgui.TreePop()
    end
end

function GameObject:Load(base, obj, def)
    for object, odds in pairs(obj) do
        local temp_table = {}
        for attr, val in pairs(object) do
            if attr == "arch" then
                String:Setup(temp_table, attr)
                String:Load(temp_table.arch, val, def.attributes)
                break
            elseif def.attributes[attr] ~= nil then
                local attribute = def.attributes[attr]
                if Template.setups[attribute.type] ~= nil then
                    Template.setups[attribute.type](temp_table, attr, attribute)
                end
                Template.loaders[attribute.type](temp_table[attr], val, attribute)
            end
        end

        base[temp_table] = ffi.new("float[1]")
        base[temp_table][0] = odds
    end
end

function GameObject:Save(str, obj, key, def)
    str = tab(str) .. "[\"" .. key .. "\"] = \n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1

    for k, v in pairs(obj) do
        if type(k) == "table" then
            str = tab(str) .. "[{\n"
            tabcount = tabcount + 1
            str = tab(str) .. "[\"arch\"] = \"" .. ffi.string(k.arch) .. "\",\n"
            tabcount = tabcount - 1
            str = Template.savers["object"](str, k, def.attributes)
            str = tab(str) .. "}] = " .. tostring(v[0]) .. ",\n"
        end
    end

    tabcount = tabcount - 1
    str = tab(str) .. "},\n"
    return str
end

return GameObject
