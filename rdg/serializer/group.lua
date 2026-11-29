local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local Group = Class({})

function Group.new(data)
    local value = {}
    for _, member in ipairs(data.members) do
        value[member.name] = {}
        if data.extras and data.extras.order then
            for _, name in ipairs(data.extras.order) do
                local extra = data.extras[name]
                if Template.setups[extra.type] then
                    Template.setups[extra.type](value[member.name], name, extra)
                end
            end
        end
    end
    return value
end

function Group:Setup(base, name, data)
    if base[name] == nil then
        base[name] = Group(data)
    end
end

function Group:Process(ref, name, data)
    for i = 1, #data.members do
        if imgui.TreeNodeEx_Str(data.members[i].name) then
            tooltip(data.members[i])
            Template.handlers["object"](ref[data.members[i].name], data.extras)
            imgui.TreePop()
        else
            tooltip(data.members[i])
        end
    end
end

function Group:Load(base, obj, def)
    for _, member in ipairs(def.members) do
        local name = member.name
        if obj[name] ~= nil then
            Template.loaders["object"](base[name], obj[name], def.extras)
        end
    end
end

function Group:Save(str, obj, key, def)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"

    for _, member in ipairs(def.members) do
        tabcount = tabcount + 1
        str = tab(str) .. "[\"" .. member.name .. "\"] =\n"
        str = tab(str) .. "{\n"
        str = Template.savers["object"](str, obj[member.name], def.extras)
        str = tab(str) .. "},\n"
        tabcount = tabcount - 1
    end

    str = tab(str) .. "},\n"
    return str
end

return Group
