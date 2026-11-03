local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local Set = Class({})

function Set.new()
    return {_temp = ffi.new("char[128]")}
end

function Set:Setup(base, name)
    if base[name] == nil then
        base[name] = Set()
    end
end

function Set:Process(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        imgui.InputText(name, ref._temp, 128)
        imgui.SameLine()

        if imgui.Button("Add") and ref._temp and ref._temp[0] ~= 0 then
            table.insert(ref, {})
            ref[#ref][data.key] = ffi.new("char[128]")
            ffi.copy(ref[#ref][data.key], ref._temp, 128)
        end

        tooltip(data)
        local remove = nil

        for i = 1, #ref do
            local set_name = tostring(i)
            if ref[i] ~= nil then
                if ref[i][data.key] ~= nil and ref[i][data.key][0] ~= nil then
                    set_name = "<" .. set_name .. "> " .. ffi.string(ref[i][data.key]) .. "##" .. set_name
                end

                if imgui.Button("Remove##" .. tostring(i)) then
                    remove = i
                end
                imgui.SameLine()

                if imgui.TreeNodeEx_Str(set_name) then
                    Template.handlers["object"](ref[i], data.template)
                    imgui.TreePop()
                end
            end
        end

        if remove ~= nil then
            table.remove(ref, remove)
        end

        imgui.TreePop()
    end
end

function Set:Load(base, obj, def)
    for i = 1, #obj do
        base[i] = {}
        Template.loaders["object"](base[i], obj[i], def.template)
    end
end

function Set:Save(str, obj, key, def)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"

    for i = 1, #obj do
        tabcount = tabcount + 1
        str = tab(str) .. "[" .. tostring(i) .. "] =\n"
        str = tab(str) .. "{\n"
        str = Template.savers["object"](str, obj[i], def.template)
        str = tab(str) .. "},\n"
        tabcount = tabcount - 1
    end

    str = tab(str) .. "},\n"
    return str
end

return Set
