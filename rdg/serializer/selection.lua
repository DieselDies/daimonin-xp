local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local Selection = Class({})

local function get_selected_definition(data, selected)
    if data.definition then
        return require(data.definition .. "." .. selected)
    end
    if data.extras then
        return data.extras[selected]
    end
end

local function setup_definition(ref, definition)
    if definition and definition.order then
        for _, name in ipairs(definition.order) do
            local field = definition[name]
            if field.type and Template.setups[field.type] ~= nil then
                Template.setups[field.type](ref, name, field)
            end
        end
    end
end

function Selection.new(name, data)
    local value = {[name] = ffi.new("char[128]")}
    ffi.copy(value[name], data.default)
    return value
end

function Selection:Setup(base, name, data)
    if base[name] == nil then
        base[name] = Selection(name, data)
    end

    if data.extras then
        for k, v in pairs(data.extras) do
            if Template.setups[v.type] ~= nil then
                Template.setups[v.type](base[name], k, data.extras[k])
            end
        end
    end

    if data.definition then
        setup_definition(base[name], get_selected_definition(data, ffi.string(base[name][name])))
    end
end

function Selection:Process(ref, name, data)
    local options = data.options
    if type(options) == "string" then
        options = require(options)
        if options.options then
            options = options.options
        end
    end

    if imgui.BeginCombo(name, ref[name]) then
        for _, v in pairs(options) do
            local selected = ffi.string(ref[name]) == v
            if imgui.Selectable_Bool(v, selected) then
                ffi.copy(ref[name], v)
            end
        end
        imgui.EndCombo()
    end

    tooltip(data)
    if data.extras then
        if data.extras.order and #data.extras.order > 0 then
            imgui.Indent()
            Template.handlers["object"](ref, data.extras)
            imgui.Unindent()
        end
        if data.extras[ffi.string(ref[name])] then
            imgui.Indent()
            Template.handlers["object"](ref, data.extras[ffi.string(ref[name])])
            imgui.Unindent()
        end
    end

    if data.definition then
        local definition = get_selected_definition(data, ffi.string(ref[name]))
        setup_definition(ref, definition)
        imgui.Indent()
        Template.handlers["object"](ref, definition)
        imgui.Unindent()
    end
end

function Selection:Load(base, obj, def)
    local name = def.name

    for k, v in pairs(obj) do
        if k == name then
            require("serializer.string"):Setup(base, k)
            require("serializer.string"):Load(base[name], v, def)
            break
        end
    end

    if def.definition then
        local selected_definition = get_selected_definition(def, ffi.string(base[name]))
        setup_definition(base, selected_definition)
        if selected_definition then
            for k, v in pairs(obj) do
                local field = selected_definition[k]
                if k ~= name and field then
                    if Template.setups[field.type] ~= nil then
                        Template.setups[field.type](base, k, field)
                    end
                    Template.loaders[field.type](base[k], v, field)
                end
            end
        end
    end

    for k, v in pairs(obj) do
        if k ~= def.name and def.extras then
            if def.extras.order then
                for _, extra_name in ipairs(def.extras.order) do
                    local extra = def.extras[extra_name]
                    if extra ~= nil and k == extra_name then
                        if Template.setups[extra.type] ~= nil then
                            Template.setups[extra.type](base, k, extra)
                        end
                        Template.loaders[extra.type](base[k], v, extra)
                    end
                end
            end

            local selected_extras = def.extras[ffi.string(base[name])]
            if selected_extras then
                for extra_name, extra in pairs(selected_extras) do
                    if extra.type ~= nil and extra_name == k then
                        if Template.setups[extra.type] ~= nil then
                            Template.setups[extra.type](base, k, extra)
                        end
                        Template.loaders[extra.type](base[k], v, extra)
                    end
                end
            end
        end
    end
end

function Selection:Save(str, obj, key, def)
    str = tab(str) .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1
    str = tab(str) .. "[\"" .. def.name .. "\"] = \"" .. ffi.string(obj[key]) .. "\",\n"

    if def.definition then
        local selected_definition = get_selected_definition(def, ffi.string(obj[key]))
        str = Template.savers["object"](str, obj, selected_definition)
    end

    if def.extras then
        local selected_extras = def.extras[ffi.string(obj[key])]
        if selected_extras then
            for k, v in pairs(selected_extras) do
                if obj[k] ~= nil then
                    str = Template.savers[v.type](str, obj[k], k, def[k])
                end
            end
        end
        if def.extras.order then
            for _, extra_name in ipairs(def.extras.order) do
                if obj[extra_name] ~= nil then
                    str = Template.savers[def.extras[extra_name].type](
                        str, obj[extra_name], extra_name, def.extras[extra_name])
                end
            end
        end
    end

    tabcount = tabcount - 1
    str = tab(str) .. "},\n"
    return str
end

return Selection
