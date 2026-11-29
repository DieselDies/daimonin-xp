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
        local key_definition = data.template and data.template[data.key]
        local key_is_string = key_definition == nil or key_definition.type == "string"

        if key_is_string then
            imgui.InputText(name, ref._temp, 128)
            imgui.SameLine()
        end

        local key_value = key_is_string and ffi.string(ref._temp) or nil
        local key_is_valid = not key_is_string or (key_value and key_value:match("%S") ~= nil)
        if imgui.Button("Add") and key_is_valid then
            table.insert(ref, {})
            local item = ref[#ref]

            for _, field_name in ipairs(data.template.order or {}) do
                local field = data.template[field_name]
                if field.type and Template.setups[field.type] then
                    Template.setups[field.type](item, field_name, field)
                end
            end

            if key_is_string then
                item[data.key] = ffi.new("char[128]")
                ffi.copy(item[data.key], key_value)
            end
        end

        tooltip(data)
        local remove = nil
        local move_from = nil
        local move_to = nil

        for i = 1, #ref do
            local set_name = tostring(i)
            if ref[i] ~= nil then
                if key_is_string and ref[i][data.key] ~= nil and ref[i][data.key][0] ~= nil then
                    set_name = "<" .. set_name .. "> " .. ffi.string(ref[i][data.key]) .. "##" .. set_name
                else
                    set_name = "<" .. set_name .. "> Item##" .. set_name
                end

                imgui.BeginDisabled(i == 1)
                if imgui.ArrowButton("##SetUp" .. tostring(i), imgui.ImGuiDir_Up) then
                    move_from = i
                    move_to = i - 1
                end
                imgui.EndDisabled()
                imgui.SameLine()

                imgui.BeginDisabled(i == #ref)
                if imgui.ArrowButton("##SetDown" .. tostring(i), imgui.ImGuiDir_Down) then
                    move_from = i
                    move_to = i + 1
                end
                imgui.EndDisabled()
                imgui.SameLine()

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
        elseif move_from ~= nil then
            if move_to >= 1 and move_to <= #ref then
                ref[move_from], ref[move_to] = ref[move_to], ref[move_from]
            end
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
