local ffi = require("ffi")
local imgui = require("cimgui")
local tooltip = require("visual.ui.tooltip")
local Class = require("serializer.class")
local GenerationSteps = Class({})
local tab = _G.tab

local function get_step_definitions(steps)
    local definitions = {}
    for _, step in ipairs(steps or {}) do
        definitions[step.name] = step
    end
    return definitions
end

local function get_params_definition(step, shader_name, definitions, shaders)
    if step.name == "shader" then
        return shaders and shader_name and shader_name ~= "" and shaders[shader_name]
    end

    local definition = definitions and definitions[step.name]
    return definition and definition.params
end

local function make_params(definition)
    local params = {}
    if type(definition) == "table" and definition.order then
        for _, key in ipairs(definition.order) do
            local attribute = definition[key]
            if attribute and Template.setups[attribute.type] then
                Template.setups[attribute.type](params, key, attribute)
            end
        end
    end
    return params
end

local function make_step(step, enabled, shader, shaders, definitions)
    local value = ffi.new("bool[1]")
    value[0] = enabled

    local shader_name = shader or step.shader or ""
    local shader_value = ffi.new("char[256]")
    ffi.copy(shader_value, shader_name)

    local result =
    {
        name = step.name,
        enabled = value,
        shader = shader_value,
    }

    local params_definition = get_params_definition(
        step, ffi.string(shader_value), definitions, shaders)
    if params_definition then
        result.params = make_params(params_definition)
    end

    return result
end

function GenerationSteps.new(data)
    local steps = {}
    local definitions = get_step_definitions(data.steps)

    for _, step in ipairs(data.steps) do
        table.insert(steps, make_step(step, step.enabled ~= false, nil, data.shaders, definitions))
    end

    return steps
end

function GenerationSteps.Setup(_, base, name, data)
    if base[name] == nil then
        base[name] = GenerationSteps(data)
    end

    base[name]._shaders = data.shaders or {}
    base[name]._step_definitions = get_step_definitions(data.steps)
end

local function clear(list)
    for index = #list, 1, -1 do
        list[index] = nil
    end
end

function GenerationSteps.Process(_, ref, name, data)
    imgui.Text(data.label or name)
    imgui.SameLine()
    local reset = imgui.Button("Defaults##generation_steps")
    tooltip(data)

    local definitions = ref._step_definitions or get_step_definitions(data.steps)

    if reset then
        clear(ref)
        for _, step in ipairs(data.steps) do
            table.insert(ref, make_step(step, step.enabled ~= false, nil, ref._shaders, definitions))
        end
    end

    local selected = ref._selected
    if not selected or not definitions[selected] then
        selected = data.steps[1].name
        ref._selected = selected
    end

    local selected_shader = ref._selected_shader or "none"

    imgui.SetNextItemWidth(imgui.GetFontSize() * 14)
    if imgui.BeginCombo("##generation_step_add", definitions[selected].label) then
        for _, step in ipairs(data.steps) do
            if imgui.Selectable_Bool(step.label .. "##add_" .. step.name, step.name == selected) then
                ref._selected = step.name
            end
        end
        imgui.EndCombo()
    end

    imgui.SameLine()

    local step_def = definitions[selected]
    if step_def and step_def.supports_shader then
        local shaders = ref._shaders or {}
        local shader_options = {}
        if shaders.options then
            shader_options = shaders.options
        end

        imgui.SetNextItemWidth(imgui.GetFontSize() * 12)
        if imgui.BeginCombo("##generation_step_shader", selected_shader) then
            for _, shader_name in ipairs(shader_options) do
                if imgui.Selectable_Bool(shader_name .. "##shader_" .. shader_name, shader_name == selected_shader) then
                    ref._selected_shader = shader_name
                    selected_shader = shader_name
                end
            end
            imgui.EndCombo()
        end

        imgui.SameLine()
    end

    if imgui.Button("Add##generation_step") then
        local selected_definition = definitions[selected]
        local shader = selected_definition.supports_shader and selected_shader or nil
        local new_step = make_step(selected_definition, true, shader, ref._shaders, definitions)
        table.insert(ref, new_step)
    end

    local remove
    local move_from
    local move_to

    for index, step in ipairs(ref) do
        local definition = definitions[step.name]
        local label = definition and definition.label or step.name
        local id = "##generation_step_" .. tostring(index)

        imgui.Checkbox(label .. id, step.enabled)
        imgui.SameLine()

        imgui.BeginDisabled(index == 1)
        if imgui.ArrowButton(id .. "_up", imgui.ImGuiDir_Up) then
            move_from = index
            move_to = index - 1
        end
        imgui.EndDisabled()

        imgui.SameLine()
        imgui.BeginDisabled(index == #ref)
        if imgui.ArrowButton(id .. "_down", imgui.ImGuiDir_Down) then
            move_from = index
            move_to = index + 1
        end
        imgui.EndDisabled()

        imgui.SameLine()
        if imgui.Button("Remove" .. id) then
            remove = index
        end

        local current_shader = ffi.string(step.shader)
        if definition and definition.supports_shader then
            imgui.SameLine()
            imgui.Text(current_shader ~= "" and current_shader or "none")
        end

        local params_definition = get_params_definition(step, current_shader, definitions, ref._shaders)
        if step.params and type(params_definition) == "table" and
            params_definition.order and #params_definition.order > 0 then
            imgui.Indent()
            if imgui.TreeNodeEx_Str("Parameters" .. id .. "_params") then
                Template.handlers["object"](step.params, params_definition)
                imgui.TreePop()
            end
            imgui.Unindent()
        end
    end

    if remove then
        table.remove(ref, remove)
    elseif move_from then
        ref[move_from], ref[move_to] = ref[move_to], ref[move_from]
    end
end

function GenerationSteps.Load(_, base, obj, def)
    clear(base)
    local shaders = def and def.shaders
    local definitions = get_step_definitions(def and def.steps)

    for _, step in ipairs(obj) do
        local shader_name = step.shader or ""
        local new_step = make_step(step, step.enabled ~= false, shader_name, shaders, definitions)
        local params_definition = get_params_definition(step, shader_name, definitions, shaders)
        if step.params and type(params_definition) == "table" and params_definition.order then
            Template.loaders["object"](new_step.params, step.params, params_definition)
        end
        table.insert(base, new_step)
    end
end

function GenerationSteps.Save(_, str, obj, key, def)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"

    _G.tabcount = _G.tabcount + 1
    local definitions = get_step_definitions(def and def.steps)
    for _, step in ipairs(obj) do
        local shader = ffi.string(step.shader)
        str = tab(str) .. "{name = " .. string.format("%q", step.name) ..
            ", enabled = " .. tostring(step.enabled[0])
        if shader ~= "" then
            str = str .. ", shader = " .. string.format("%q", shader)
        end
        local params_definition = get_params_definition(step, shader, definitions, def and def.shaders)
        if step.params and type(params_definition) == "table" and
            params_definition.order and #params_definition.order > 0 then
            str = str .. ", params =\n"
            str = tab(str) .. "{\n"
            _G.tabcount = _G.tabcount + 1
            str = Template.savers["object"](str, step.params, params_definition)
            _G.tabcount = _G.tabcount - 1
            str = tab(str) .. "}},\n"
        else
            str = str .. "},\n"
        end
    end
    _G.tabcount = _G.tabcount - 1

    str = tab(str) .. "},\n"
    return str
end

return GenerationSteps
